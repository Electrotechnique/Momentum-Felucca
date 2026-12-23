/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: the core's API for main.cpp (extern "C"; felucca_api.h). */
#include "../felucca_api.h"
#ifdef FELUCCA_HOST
#include <stdio.h>
#endif

void fel_boot(void)
{
    static const uint8_t erased[512] = {0};
    uint32_t i;
    for (i = 0; i < 3u; i++)
        port_user_slot[i] = erased;                 /* (no magic: an empty slot) */
    flash_ok = (uint8_t)port_nor_ok();
    persist_boot();
    settings_init();
    felucca_init();
    master_boot();
    autosave_boot(1);
}
uint32_t fel_fs(void) { return FS; }
void fel_ms_set(uint32_t ms) { fm1_ms = ms; }
/* the host test: a factory phrase on each melodic track, a beat on the DRUM track, then PLAY */
void fel_test_play(void)
{
    static const uint8_t PH[NTRK] = {1, 5, 9, 0};
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        if (drum_track(t)) {
            uint32_t k;
            for (k = 0; k < 16u; k++) {
                step_t *s = &t->step[k];
                s->hit = (uint8_t)((k % 4u == 0u ? 1u : 0u) | (k % 8u == 4u ? 2u : 0u) | 8u);
                s->time = ST_NOTE;
                s->vel = 100;
            }
        } else if (PH[i])
            load_pat16(t, PATTERNS[PH[i] - 1u].note, PATTERNS[PH[i] - 1u].flags);
        t->seq_active = 1;
    }
    transport_req = 1;
}

/* n frames (a multiple of CTL) of the master output, stereo interleaved, 24-bit in int32. budget: the cycles the
 * render may take (the period of n frames): over 85 % of it twice in a row and a voice fades (audio.c shed_voice) */
void fel_render(int32_t *out, uint32_t n, uint32_t budget)
{
    static uint8_t over;
    uint32_t b, t0 = port_cycles(), dt, us;
    if (shed_req) {
        shed_req = 0;
        shed_voice();
    }
    for (b = 0; b < n; b += CTL)
        audio_block(out + 2u * b, CTL);
    dt = port_cycles() - t0;
    if (budget) {
        over = (uint8_t)(over << 1 | (dt > budget / 100u * 85u));
        if ((over & 3u) == 3u)
            shed_req = 1;
        us = dt / FM1_TICKS_PER_US;
        if (us > audio_max_us)
            audio_max_us = us;
        song.cpu_q8 = (song.cpu_q8 * 15u + (uint32_t)((uint64_t)dt * 256u / budget)) / 16u;
    }
    audio_halves++;
}

/* ------------------------------------------------------------ the UI --- */
#include "../ui/mui.c"

void fel_ui_init(void) { mu_init(); }
/* each pass of the main loop: the buttons (bit 0..7 B1..B8, 8 VOL UP, 9 VOL DOWN), then Felucca's polls */
void fel_ui_poll(uint32_t buttons)
{
    uint32_t k;
    if (!mu.started)
        return;
    mu_buttons(buttons);
    perform_poll();
    midi_take();
    midi_pc_poll();
    fm6_poll();
    for (k = 0; k < NTRK; k++)
        if (trk[k].eng_req == ENGI_DIGITAL)
            fm4_track(&trk[k]);
    perf_latch_on = fx_latch & 1u;
    fx_map_sync();
    fx_usb_fixed = (ui_prefs & PREF_USB_FIXED) != 0u;
    scope_mix = (ui_prefs2 & (PREF_SCOPE_MIX >> 16)) != 0u;
    rp_apply();
    settings_later_poll();
    follow_poll();
    (void)midi_follow();
    master_poll();
    settings_poll();
    autosave_poll();
}
void fel_ui_enc(uint32_t e, int32_t delta) { if (mu.started && e < 4u) mu_turn(e, delta); }
void fel_ui_push(uint32_t e, uint32_t held) { if (mu.started && e < 4u) mu_push(e, (int)held); }
void fel_ui_frame(uint16_t *fb) { if (mu.started) mu_frame(fb); }
void fel_ui_leds(uint8_t *r, uint8_t *g) { if (mu.started) mu_leds(r, g); else *r = *g = 0; }

/* ----------------------------------------------------------- MIDI --- */
/* a USB-MIDI packet (CIN | status << 8 | d1 << 16 | d2 << 24) from USB (source 1: the device port and the host port)
 * or the TRS input (2) */
void fel_midi_in(uint32_t pkt, uint32_t source)
{
    uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = (pkt >> 24) & 0x7Fu;
    if (mu.started && (st & 0xE0u) == 0x80u && midi_entry_on()) {
        if (midi_track(st & 15u) == TSEL)          /* (a channel the selected track hears; SEL: any) */
            midi_entry(n, (st & 0xF0u) == 0x90u && v);
    }
    midi_enqueue(pkt, source);
}
/* the next packet for MIDI OUT (all three outputs), 0 = none */
uint32_t fel_midi_out(void)
{
    uint32_t p;
    if (mo_r == mo_w)
        return 0;
    p = midi_out_q[mo_r % MQ];
    mo_r++;
    return p;
}
uint32_t fel_cpu_pct(void) { return song.cpu_q8 * 100u / 256u; }

#ifdef FELUCCA_HOST
void fel_dbg(void)
{
    uint32_t i, k, act = 0;
    for (i = 0; i < NTRK; i++)
        for (k = 0; k < NVOICE; k++)
            act += trk[i].v[k].active;
    printf("playing %u master_q12 %u tick %u sel %u voices %u\n", song.playing, song.master_q12, song.tick, song.sel, act);
    for (i = 0; i < NTRK; i++)
        printf(" t%u eng %u/%u preset %u lvl %d mute %d seq_active %u len %d step0 n%u time%u note%u\n", i, trk[i].engine, trk[i].eng_req, trk[i].preset,
               trk[i].p[P_LEVEL], trk[i].p[P_MUTE], trk[i].seq_active, trk[i].p[P_SLEN], trk[i].step[0].n, trk[i].step[0].time, trk[i].step[0].note[0]);
}
#endif
