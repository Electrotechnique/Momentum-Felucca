/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: the MIDI rings Felucca's sequencer drains (seq.c events_block) and fills (MIDI out), as the FM-1's
 * USB layer (felucca-bsp usb.c) kept them. On Momentum the main loop puts every MIDI input in (USB device, USB host,
 * TRS) as 4-byte USB-MIDI event packets and takes MIDI out from the out ring to every MIDI output.
 *   in:  producer the main loop (port_api.c fel_midi_in*), consumer the audio update (seq.c events_block)
 *   out: producer the audio update (seq.c: notes of the keys, clock), consumer the main loop (fel_midi_out_take) */
#ifndef PORT_MIDI_H
#define PORT_MIDI_H

#define MQ 256u                                         /* a power of two: the indices wrap with % */
static uint32_t midi_in_q[MQ], midi_out_q[MQ];
static uint32_t midi_in_ms[MQ];
static uint8_t midi_in_source[MQ];                      /* 1 USB (device or host), 2 TRS */
static volatile uint32_t mi_w, mi_r, mo_w, mo_r;
static volatile uint8_t midi_usb_lost;
static volatile uint8_t midi_in_overflow;               /* the audio update discards a broken stream and releases notes */
static volatile uint32_t midi_links = 1;                /* (usb.c: counts up at each new connection) */
static volatile uint8_t midi_out_on = 1;                /* MIDI out wanted at all (the main loop sends what it takes) */

static int midi_enqueue(uint32_t pkt, uint32_t source)
{
    uint32_t at = mi_w % MQ;
    if (midi_in_overflow)
        return 0;
    if (mi_w - mi_r >= MQ) {
        midi_in_overflow = 1;
        return 0;
    }
    midi_in_q[at] = pkt;
    midi_in_ms[at] = fm1_ms;
    midi_in_source[at] = (uint8_t)source;
    RING_PUBLISH();
    mi_w++;
    return 1;
}

static int usb_midi_out_ready(void) { return midi_out_on; }
static int midi_out_try(uint32_t pkt)                   /* from the audio update */
{
    if (!usb_midi_out_ready() || mo_w - mo_r >= MQ)
        return 0;
    midi_out_q[mo_w % MQ] = pkt;
    RING_PUBLISH();
    mo_w++;
    return 1;
}
static void midi_out_event(uint32_t pkt) { (void)midi_out_try(pkt); }
static uint32_t midi_out_link(void) { return midi_links; }
static uint32_t midi_out_room(void) { return usb_midi_out_ready() ? MQ - (mo_w - mo_r) : 0u; }


/* usb.c's state as the UI reads it (MENU > SYSTEM INFO, the header's USB mark): Momentum's USB is the Teensy core's */
static struct {
    uint8_t up, config;
    uint32_t setups, sof_seen;
    volatile uint8_t suspended, uboot_req, ota_req;
} usb = {1, 1, 0, 0, 0, 0, 0};

#endif
