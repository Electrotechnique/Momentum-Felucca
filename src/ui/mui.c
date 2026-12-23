/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: Momentum's UI for Felucca. Included at the end of the unity build (port/port_api.c), so it calls
 * Felucca's UI logic (ui.c, ui_input.c, ...) directly: editing, actions, dialogs and the panel graphics are Felucca's;
 * the navigation, the controls, the corners, the header and the MAIN page are Momentum's.
 *
 * Controls (README.md has the full table):
 *   B1 tap SOUND pages (EDIT 1/2 and the engine's own)      hold HOME  (MAIN, MIXER, CLOCK, SONG)
 *   B2 tap LFO (LFO, LFO 2, LFO DEST, MOD)                  hold ARP   (ARP, ARP 2)
 *   B3 tap ENV (ENV, ENV DEST)                              hold SEQ   (STEP, DETAIL, PATTERN, AUTOMATION, TOOLS, PHRASES)
 *   B4 tap SCALE (SCL, CHORD)                               hold MIDI  settings
 *   B5 tap VOICE (VOICE 1-3)                                hold SETTINGS
 *   B6 tap FX (FX, INSERT, SLICER, DLY, REVERB, CHORUS)     hold PERFORM (B1-B5, B7, B8 play the effects)
 *   B7 tap SAVE (SOUNDS, USER, PROJECT)                     hold UNDO
 *   B8 tap PLAY / STOP                                      hold REC (arm the track)
 *   B2 + B3: STOP and all notes off.  VOL▲ / VOL▼: tap the track, hold the volume.  VOL▲ + VOL▼: the keyboard
 * A tap of a group's button again: its next page; a hold in a group: MAIN. Corner encoders: turn = the value, push =
 * the default (value pages) or the action (action pages). */
#include "ui_gfx.c"

/* ------------------------------------------------------------- buttons --- */
enum { MB_B1, MB_B2, MB_B3, MB_B4, MB_B5, MB_B6, MB_B7, MB_B8, MB_UP, MB_DN, MB_N };
enum { EV_TAP, EV_HOLD, EV_REPEAT };
#define MB_HOLD_MS 500u
#define MB_REPEAT_MS 110u
#define MB_COMBO_MS 250u
enum { E_TL, E_TR, E_BL, E_BR };
static const uint16_t ENC_COLOUR[4] = {ENC_TL_COLOUR, ENC_TR_COLOUR, ENC_BL_COLOUR, ENC_BR_COLOUR};

/* ------------------------------------------------------------- pages --- */
enum { MK_FEL, MK_MAIN, MK_PATTERN, MK_LIST, MK_PERFORM };
typedef struct {
    uint8_t kind;
    const char *title;           /* MK_FEL: Felucca's page (PAGES[].title); else the page's own title */
} mpage_t;
enum { G_HOME, G_SOUND, G_LFO, G_ARP, G_ENVG, G_SEQ, G_SCALE, G_MIDIG, G_VOICE, G_SETUP, G_FX, G_PERF, G_SAVEG, NGRP };
typedef struct {
    const char *name;
    uint8_t n;
    mpage_t pg[14];
} mgroup_t;
static const mgroup_t MGROUPS[NGRP] = {
    [G_HOME] = {"HOME", 4, {{MK_MAIN, "MAIN"}, {MK_FEL, "MIXER"}, {MK_FEL, "CLOCK"}, {MK_FEL, "SONG"}}},
    [G_SOUND] = {"SOUND", 14, {{MK_FEL, "EDIT 1"}, {MK_FEL, "EDIT 2"}, {MK_FEL, "FILTER"}, {MK_FEL, "LANES"},
                               {MK_FEL, "LANES 2"}, {MK_FEL, "SLICES"}, {MK_FEL, "OPERATOR"}, {MK_FEL, "OP ENV"},
                               {MK_FEL, "OPERATOR 2"}, {MK_FEL, "OP1 ENV"}, {MK_FEL, "OP2 ENV"}, {MK_FEL, "OP3 ENV"},
                               {MK_FEL, "OP4 ENV"}, {MK_FEL, "OP LEVEL"}}},
    [G_LFO] = {"LFO", 4, {{MK_FEL, "LFO"}, {MK_FEL, "LFO 2"}, {MK_FEL, "LFO DEST"}, {MK_FEL, "MOD"}}},
    [G_ARP] = {"ARP", 2, {{MK_FEL, "ARP"}, {MK_FEL, "ARP 2"}}},
    [G_ENVG] = {"ENV", 2, {{MK_FEL, "ENV"}, {MK_FEL, "ENV DEST"}}},
    [G_SEQ] = {"SEQ", 6, {{MK_FEL, "STEP"}, {MK_FEL, "DETAIL"}, {MK_PATTERN, "PATTERN"}, {MK_FEL, "AUTOMATION"},
                          {MK_FEL, "TOOLS"}, {MK_FEL, "PHRASES"}}},
    [G_SCALE] = {"SCALE", 2, {{MK_FEL, "SCL"}, {MK_FEL, "CHORD"}}},
    [G_MIDIG] = {"MIDI", 1, {{MK_LIST, "MIDI"}}},
    [G_VOICE] = {"VOICE", 3, {{MK_FEL, "VOICE"}, {MK_FEL, "VOICE 2"}, {MK_FEL, "VOICE 3"}}},
    [G_SETUP] = {"SETTINGS", 1, {{MK_LIST, "SETTINGS"}}},
    [G_FX] = {"FX", 7, {{MK_FEL, "FX"}, {MK_FEL, "INSERT"}, {MK_FEL, "INSERT 2"}, {MK_FEL, "SLICER"}, {MK_FEL, "DLY"},
                        {MK_FEL, "REVERB"}, {MK_FEL, "CHORUS"}}},
    [G_PERF] = {"PERFORM", 1, {{MK_PERFORM, "PERFORM"}}},
    [G_SAVEG] = {"SAVE", 3, {{MK_FEL, "PRESETS"}, {MK_FEL, "USER"}, {MK_FEL, "PROJECT"}}},
};
/* the button that opens a group: tap / hold */
static const uint8_t GRP_TAP[8] = {G_SOUND, G_LFO, G_ENVG, G_SCALE, G_VOICE, G_FX, G_SAVEG, 0xFF};
static const uint8_t GRP_HOLD[8] = {G_HOME, G_ARP, G_SEQ, G_MIDIG, G_SETUP, G_PERF, 0xFF, 0xFF};
static const char *const PAGE_NAME_OVERRIDE[][2] = {{"PRESETS", "SOUNDS"}, {"SCL", "SCALE"}, {"DLY", "DELAY"}};

/* SEQ > PATTERN: the track's pattern settings (on the FM-1 they sit in the SEQ layer) */
static const page_t MPG_PATTERN = {"PATTERN", FAM_SEQ, SC_TRACK, GR_NONE, {P_SLEN, P_SDIV, P_SSWING, P_SGATE}};

/* MIDI and SETTINGS: lists of Felucca's MENU rows (menu_items.c) and global parameters */
enum { LI_MENU, LI_GLOBAL, LI_OUT };
typedef struct { uint8_t kind, id; const char *label; } mrow_t;
static const mrow_t MIDI_ROWS[] = {
    {LI_GLOBAL, G_CLOCK, "CLOCK SOURCE"}, {LI_MENU, MI_MIDIIN, "MIDI IN"}, {LI_MENU, MI_TCH1, "T1 CHANNEL"},
    {LI_MENU, MI_TCH2, "T2 CHANNEL"},     {LI_MENU, MI_TCH3, "T3 CHANNEL"}, {LI_MENU, MI_TCH4, "T4 CHANNEL"},
    {LI_MENU, MI_MFOLLOW, "AUTO SELECT"}, {LI_OUT, 0, "MIDI OUT"},          {LI_MENU, MI_LCLEAR, "LEARN CLEAR"},
};
static const mrow_t SETUP_ROWS[] = {
    {LI_MENU, MI_LATCH, "FX LATCH"},     {LI_MENU, MI_PREVIEW, "STEP PREVIEW"}, {LI_MENU, MI_CHADD, "CHORD ENTRY"},
    {LI_MENU, MI_CLICK, "CLICK"},        {LI_MENU, MI_CLKLVL, "CLICK LEVEL"},   {LI_MENU, MI_COUNTIN, "COUNT-IN"},
    {LI_MENU, MI_TUNE, "TUNE"},          {LI_MENU, MI_USB, "USB LEVEL"},        {LI_MENU, MI_RESTORE, "RESTORE LAST"},
    {LI_MENU, MI_CLRALL, "CLEAR ALL"},
};

/* the PERFORM page: B1-B5, B7, B8 hold the effects of FX layer key places 0..13 (perform.c perf_map: REPEAT 1/8,
 * 1/16, 1/32, REVERSE, LPF, HPF, TAPE STOP | FREEZE, OCT UP, OCT DN, FLANGER, PHASER, REV THROW, ECHO THROW), seven a
 * bank (VOL▲ / VOL▼); the encoders are the macros (perf_k: FILTER, CRUSH, THROW, DEPTH); B6 leaves */
static const uint8_t PERF_BTN[8] = {0, 1, 2, 3, 4, 0xFF, 5, 6};   /* button -> place in the bank */
static const uint8_t WHITE_KEY[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};   /* place -> key */
static const uint8_t KBD_KEY[8] = {7, 9, 11, 12, 14, 16, 18, 19};    /* B1..B8 in KEYBOARD: C4 D4 E4 F4 G4 A4 B4 C5 */

typedef struct {
    char label[16], val[16], unit[8];
    int16_t ratio;               /* 0..1000, -1 none */
    uint8_t valid, dim, act;     /* act: 1 an action, 2 picked */
    uint8_t bar, steps, index;   /* BAR_* */
} mcorner_t;
enum { BAR_NONE, BAR_CONT, BAR_BIPOLAR, BAR_STEPS };

static struct {
    uint8_t grp, idx[NGRP];
    uint8_t started;
    uint32_t down, t0[MB_N], held, used, last_rep[MB_N];
    uint8_t kbd, perf, perf_bank;
    uint32_t kbd_notes;          /* the keys B1..B8 hold in KEYBOARD / PERFORM */
    int8_t enc_cnt[4];
    uint8_t list_row[2];
    uint8_t panel_clear;         /* the panel is cleared (and Felucca's graphics drawn anew) next frame */
    uint8_t last_view;           /* what was shown last frame (page, group, track, overlays): a change clears */
    uint32_t view_sig;
    char toast[28];
    uint32_t toast_until;
    uint32_t vol_shown;
    uint8_t step_lock;           /* STEP: the cursor step held for locks */
    uint8_t midi_entry_n;        /* MIDI step entry: notes held */
    uint8_t midi_entry_open;
    uint8_t meter[NTRK];
    uint32_t frame;
} mu;
static mcorner_t mcap[4];

/* ------------------------------------------------------------ helpers --- */
static const mpage_t *mu_page(void) { return &MGROUPS[mu.grp].pg[mu.idx[mu.grp] % MGROUPS[mu.grp].n]; }
static uint32_t page_find(const char *title)
{
    uint32_t i;
    for (i = 0; i < NPAGES; i++)
        if (str_eq(PAGES[i].title, title))
            return i;
    return NPAGES;
}
static int mpage_ok(const mpage_t *p)
{
    uint32_t i;
    if (p->kind != MK_FEL)
        return 1;
    i = page_find(p->title);
    return i < NPAGES && page_visible(i);
}
static const char *mpage_title(const mpage_t *p)
{
    uint32_t i;
    for (i = 0; i < NELEM(PAGE_NAME_OVERRIDE); i++)
        if (str_eq(p->title, PAGE_NAME_OVERRIDE[i][0]))
            return PAGE_NAME_OVERRIDE[i][1];
    if (p->kind == MK_FEL && str_eq(p->title, "EDIT 1"))
        return ENGINES[TSEL->eng_req % NENGINES]->page_title[0];
    if (p->kind == MK_FEL && str_eq(p->title, "EDIT 2"))
        return ENGINES[TSEL->eng_req % NENGINES]->page_title[1];
    return p->title;
}
static void mu_say(const char *s)
{
    str_cpy(mu.toast, s, sizeof mu.toast);
    mu.toast_until = fm1_ms + 1200u;
}

/* Felucca's state for the page shown: ui.page / page_over / ui.home, as if its own buttons had opened it */
static void mu_enter(void)
{
    const mpage_t *p = mu_page();
    page_over = 0;
    ui.home = 0;
    mui_lock_mask = 0;
    mu.step_lock = 0;
    if (p->kind == MK_FEL) {
        uint32_t i = page_find(p->title);
        ui.page = (uint8_t)(i < NPAGES ? i : 0u);
    } else if (p->kind == MK_PATTERN) {
        ui.page = (uint8_t)page_find("STEP");
        page_over = &MPG_PATTERN;
    } else {
        ui.home = 1;
    }
    page_entered();
    if (p->kind != MK_FEL && p->kind != MK_PATTERN)
        go_home();                               /* (MAIN, the lists, PERFORM: Felucca's HOME underneath) */
    mu.enc_cnt[0] = mu.enc_cnt[1] = mu.enc_cnt[2] = mu.enc_cnt[3] = 0;
    mu.panel_clear = 1;
}

/* the group's page i, or the next one on that shows for the track's engine */
static void mu_open(uint32_t g, uint32_t i)
{
    const mgroup_t *gr = &MGROUPS[g];
    uint32_t n;
    for (n = 0; n < gr->n && !mpage_ok(&gr->pg[(i + n) % gr->n]); n++)
        ;
    mu.grp = (uint8_t)g;
    mu.idx[g] = (uint8_t)((i + n) % gr->n);
    mu_enter();
}
static void mu_main(void) { mu_open(G_HOME, 0); }

static void perform_close(void);
/* a group's button: the group (its last page), or its next page when it shows already */
static void mu_group(uint32_t g)
{
    if (g >= NGRP)
        return;
    if (mu.perf && g != G_PERF)
        perform_close();
    if (mu.grp == g && !ui.confirm)
        mu_open(g, mu.idx[g] + 1u);
    else
        mu_open(g, mu.idx[g]);
}

/* ----------------------------------------------------------- the corners --- */
static void mui_cap_column(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc, int32_t ratio,
                           uint32_t act)
{
    mcorner_t *m;
    if (c >= 4u)
        return;
    m = &mcap[c];
    str_cpy(m->label, label ? label : "", sizeof m->label);
    str_cpy(m->val, val ? val : "", sizeof m->val);
    str_cpy(m->unit, unit ? unit : "", sizeof m->unit);
    m->ratio = (int16_t)(ratio < 0 ? -1 : ratio > 1000 ? 1000 : ratio);
    m->dim = vc == T_DIM;
    m->act = (uint8_t)act;
    m->valid = m->label[0] != 0;
    m->bar = ratio >= 0 ? BAR_CONT : BAR_NONE;
    m->steps = m->index = 0;
}

/* the bar's kind from the parameter (Momentum's cornerBarSpec): a short list in steps, a signed one from the centre */
static void corner_bar_of(mcorner_t *m, const param_desc_t *d, int32_t v)
{
    int32_t range = d->max - d->min;
    if (d->fmt == F_ENUM || d->fmt == F_ONOFF || (range > 0 && range <= 11 && d->fmt != F_BIPCT && d->fmt != F_SEMI)) {
        if (range > 0 && range <= 15) {
            m->bar = BAR_STEPS;
            m->steps = (uint8_t)(range + 1);
            m->index = (uint8_t)(enum_rank(d, v) - d->min);
            return;
        }
    }
    if (d->min < 0 && d->max > 0) {
        m->bar = BAR_BIPOLAR;
        m->ratio = (int16_t)(v >= 0 ? v * 1000 / d->max : -(v * 1000 / d->min));
        return;
    }
    if (range > 0) {
        m->bar = BAR_CONT;
        m->ratio = (int16_t)((enum_rank(d, v) - d->min) * 1000 / range);
    }
}

static void corner_set(uint32_t c, const char *label, const char *val, const char *unit)
{
    mui_cap_column(c, label, val, unit, 0, -1, 0);
}

/* the corners of a Felucca page: its draw_columns (ui_draw.c) into mcap, then the bars by the parameters */
static void corners_felucca(void)
{
    uint32_t c;
    const page_t *pg = cur_page();
    for (c = 0; c < 4u; c++)
        mcap[c].valid = 0;
    mui_cap_on = 1;
    draw_columns();
    mui_cap_on = 0;
    if (lock_held() || pg->scope == SC_STEP || pg->scope == SC_TRK)
        return;
    for (c = 0; c < 4u; c++) {
        int16_t *vp;
        const param_desc_t *d;
        if (!mcap[c].valid || mcap[c].act)
            continue;
        d = page_desc(pg, c, &vp);
        if (d && vp && pg->graph != GR_MOD)
            corner_bar_of(&mcap[c], d, *vp);
    }
}

static void draw_corner_bar(const mcorner_t *m, int32_t x0, int32_t y, uint16_t colour)
{
    switch (m->bar) {
    case BAR_CONT: {
        int32_t w = (CORNER_BAR_W * m->ratio + 500) / 1000;
        gfx_rect(x0, y, CORNER_BAR_W, CORNER_BAR_H, UI_TRACK);
        if (w > 0)
            gfx_rect(x0, y, w, CORNER_BAR_H, colour);
        break;
    }
    case BAR_BIPOLAR: {
        int32_t mid = x0 + CORNER_BAR_W / 2, w = (CORNER_BAR_W / 2 * (m->ratio < 0 ? -m->ratio : m->ratio) + 500) / 1000;
        gfx_rect(x0, y, CORNER_BAR_W, CORNER_BAR_H, UI_TRACK);
        if (w > 0)
            gfx_rect(m->ratio >= 0 ? mid : mid - w, y, w, CORNER_BAR_H, colour);
        gfx_rect(mid - 1, y - 2, 2, 7, UI_DIM);
        break;
    }
    case BAR_STEPS: {
        const int32_t gap = 2, span = CORNER_BAR_W + gap;
        uint32_t i;
        for (i = 0; i < m->steps; i++) {
            int32_t sx = x0 + (int32_t)(i * span) / m->steps, ex = x0 + (int32_t)((i + 1) * span) / m->steps - gap;
            gfx_rect(sx, y, ex - sx > 1 ? ex - sx : 1, CORNER_BAR_H, i == m->index ? colour : UI_TRACK);
        }
        break;
    }
    default:
        break;
    }
}

static const ILI9341_t3_font_t *const LABEL_FONTS[3] = {&Arial_13_Bold, &Arial_12_Bold, &Arial_11_Bold};
static const ILI9341_t3_font_t *corner_label_font(uint32_t l, uint32_t r)
{
    const int32_t space = 306 - 14 - 10;
    uint32_t i;
    for (i = 0; i < 2u; i++) {
        int32_t w = (mcap[l].valid ? gfx_text_w(mcap[l].label, LABEL_FONTS[i]) : 0) +
                    (mcap[r].valid ? gfx_text_w(mcap[r].label, LABEL_FONTS[i]) : 0);
        if (w <= space)
            return LABEL_FONTS[i];
    }
    return LABEL_FONTS[2];
}

static void draw_corner(uint32_t e, const ILI9341_t3_font_t *lf)
{
    const mcorner_t *m = &mcap[e];
    const int top = e == E_TL || e == E_TR, left = e == E_TL || e == E_BL;
    const uint16_t colour = m->dim ? UI_DIM : ENC_COLOUR[e];
    int32_t ly = top ? 2 : 223, vy = top ? 20 : 199, by = top ? 40 : 194, vx = left ? 4 : 316;
    char v[24];
    static const ILI9341_t3_font_t *const VF[3] = {&Arial_14, &Arial_12, &Arial_10};
    const ILI9341_t3_font_t *vf;
    int32_t uw = 0;
    if (!m->valid)
        return;
    gfx_corner_tri(left ? 0 : SCR_W - 1, top ? 0 : SCR_H - 1, left ? 1 : -1, top ? 1 : -1, 12, ENC_COLOUR[e]);
    gfx_text(m->label, left ? 14 : 306, ly, lf, colour, left ? AL_LEFT : AL_RIGHT);
    if (m->act) {                                   /* an action: push the encoder */
        const char *s = m->act == 2u ? (str_eq(m->val, "GO") ? "PUSH" : "--") : "PUSH";
        gfx_text(s, vx, vy + 2, &Arial_10_Bold, m->dim ? UI_DIM : UI_TITLE, left ? AL_LEFT : AL_RIGHT);
        return;
    }
    str_cpy(v, m->val, sizeof v);
    if (m->unit[0])
        uw = gfx_text_w(m->unit, &Arial_9) + 3;
    vf = gfx_fit(v, 150 - uw, VF, 3);
    if (left) {
        int32_t x = gfx_draw_text(v, vx, vy + (vf == &Arial_14 ? 0 : 2), vf, m->dim ? UI_DIM : UI_VALUE);
        if (m->unit[0])
            gfx_draw_text(m->unit, x + 3, vy + 4, &Arial_9, UI_DIM);
    } else {
        int32_t x = vx;
        if (m->unit[0]) {
            x -= gfx_text_w(m->unit, &Arial_9);
            gfx_draw_text(m->unit, x, vy + 4, &Arial_9, UI_DIM);
            x -= 3;
        }
        gfx_text(v, x, vy + (vf == &Arial_14 ? 0 : 2), vf, m->dim ? UI_DIM : UI_VALUE, AL_RIGHT);
    }
    draw_corner_bar(m, left ? 4 : 196, by, colour);
}

static void draw_corners(void)
{
    const ILI9341_t3_font_t *tf = corner_label_font(E_TL, E_TR), *bf = corner_label_font(E_BL, E_BR);
    draw_corner(E_TL, tf);
    draw_corner(E_TR, tf);
    draw_corner(E_BL, bf);
    draw_corner(E_BR, bf);
}

/* ------------------------------------------------------------ the header --- */
static void draw_header(const char *title, uint32_t pages, uint32_t current)
{
    int32_t x = 4, tw, pw, tx, i;
    const track_t *t = TSEL;
    char b[8];
    if (song.playing)
        x += gfx_chip(x, 50, chain.running ? "SONG" : "PLAY", UI_BLACK, UI_VOICE_ON) + 3;
    else if (seq_counting())
        x += gfx_chip(x, 50, "COUNT", UI_BLACK, UI_VOICE_ON) + 3;
    if ((song.rec >> song.sel) & 1u)
        x += gfx_chip(x, 50, (step_record_mask >> song.sel) & 1u ? "STEP" : "REC", UI_WHITE, UI_SEQ_RED) + 3;
    if (mu.kbd) {
        str_cpy(b, "KEY", sizeof b);
        if (song.octave) {
            b[3] = song.octave > 0 ? '+' : '-';
            b[4] = (char)('0' + (song.octave > 0 ? song.octave : -song.octave));
            b[5] = 0;
        }
        x += gfx_chip(x, 50, b, UI_BLACK, UI_PIP_ON) + 3;
    }
    if (mu.step_lock)
        x += gfx_chip(x, 50, "LOCK", UI_BLACK, ENC_BR_COLOUR) + 3;
    if (song.g[G_CLOCK])
        x += gfx_chip(x, 50, song.g[G_CLOCK] == 1 ? "USB" : "TRS", UI_BLACK, UI_LIGHTBLUE) + 3;
    (void)x;
    if (mu.toast_until && (int32_t)(mu.toast_until - fm1_ms) > 0) {
        gfx_spaced(mu.toast, 160, 51, &Arial_8_Bold, UI_VALUE, 1, AL_CENTRE);
    } else if (ui.msg_t && ui.msg[0] && ui.msg[0] != '\x01') {
        gfx_spaced(ui.msg, 160, 51, &Arial_8_Bold, UI_VALUE, 1, AL_CENTRE);
    } else {
        tw = gfx_spaced_w(title, &Arial_8_Bold, 1);
        pw = pages > 1u ? 7 + (int32_t)pages * 10 - 3 : 0;
        tx = 160 - (tw + pw) / 2;
        gfx_spaced(title, tx, 51, &Arial_8_Bold, UI_TITLE, 1, AL_LEFT);
        for (i = 0; pages > 1u && i < (int32_t)pages; i++)
            gfx_rect(tx + tw + 7 + i * 10, 53, 7, 4, (uint32_t)i == current ? UI_PIP_ON : UI_TRACK);
    }
    for (i = 0; i < NVOICE; i++)                  /* the selected track's voices, in its colour */
        gfx_rect(270 + i * 6, 53, 4, 4, t->v[i].active ? TRK_COLOUR[song.sel] : UI_TRACK);
    /* the track badge at the right of the header */
    b[0] = 'T';
    b[1] = (char)('1' + song.sel);
    b[2] = 0;
    gfx_chip(246, 50, b, UI_BLACK, TRK_COLOUR[song.sel]);
}

/* ------------------------------------------------- Felucca's graphics --- */
/* Felucca's panel strip (240 x 122 at its y 76) is placed in the middle of Momentum's panel */
#define FEL_GX 40
#define FEL_GY 66
static void mui_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    uint32_t r, i;
    if (y < Y_GRAPH || x + w > 240u)
        return;
    for (r = 0; r < h; r++) {
        int32_t sy = (int32_t)(y + r) - Y_GRAPH + FEL_GY;
        uint16_t *d;
        if (sy < MUI_PY + 1 || sy >= MUI_PY + MUI_PH - 1)
            continue;
        d = g_fb + sy * SCR_W + FEL_GX + x;
        for (i = 0; i < w; i++)
            d[i] = swap16(p[r * w + i]);
    }
}
static void mui_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    int32_t sy = (int32_t)y - Y_GRAPH + FEL_GY, ey = sy + (int32_t)h;
    if (y < Y_GRAPH || x + w > 240u)
        return;
    if (sy < MUI_PY + 1)
        sy = MUI_PY + 1;
    if (ey > MUI_PY + MUI_PH - 1)
        ey = MUI_PY + MUI_PH - 1;
    if (ey > sy)
        gfx_rect(FEL_GX + (int32_t)x, sy, (int32_t)w, ey - sy, c);
}

/* Felucca's colours as Momentum's: the panel's fill, the selected track's colour for the curves */
static uint32_t mu_pal_sel = 0xFF;
static void mu_palette(void)
{
    uint16_t tc = TRK_COLOUR[song.sel];
    if (mu_pal_sel == song.sel)
        return;
    mu_pal_sel = song.sel;
    ux.bg = UI_PANEL;
    ux.surf = UI_PANEL;
    ux.text = UI_VALUE;
    ux.theme = tc;
    ux.accent = UI_WHITE;
    ux.rec = UI_SEQ_RED;
    ux.mid = UI_DIM;
    ux.dim = UI_TRACK;
    ux.line = UI_EDGE;
    ux.sel = gfx_mix(UI_PANEL, tc, 110);
    ux.tint = TRK_TINT[song.sel];
    ux.ink = UI_BLACK;
    ux.raise = UI_GRID;
    ux.key = UI_TRACK;
    ux.lane = gfx_mix(UI_PANEL, tc, 26);
    ux.grid = UI_GRID;
    ux.light = 0;
    ux.mono = 0;
    ux.style = ST_FLAT;
    ux.ok = UI_VOICE_ON;
    ux.gen++;
    ui.force = 1;
    mu.panel_clear = 1;
}

static void draw_felucca_graph(void)
{
    if (mu.panel_clear) {
        ui.force = 1;
        ui.graph_sig = 0;
    }
    mui_gfx_on = 1;
    if (cur_page()->graph == GR_TRK) {
        if (ui.force) {
            uint32_t c;
            for (c = 0; c < NTRK; c++)
                ts.meter[c] = 0;
        }
        draw_tracks();
    } else {
        draw_graph();
    }
    mui_gfx_on = 0;
    ui.force = 0;
}

/* ------------------------------------------------------------ MAIN --- */
static void corners_main(void)
{
    const track_t *t = TSEL;
    char b[16], v[16];
    b[0] = 'T';
    b[1] = (char)('1' + song.sel);
    b[2] = 0;
    corner_set(E_TL, t->p[P_MUTE] ? "TRACK (MUTED)" : "TRACK", b, "");
    mcap[E_TL].bar = BAR_STEPS;
    mcap[E_TL].steps = NTRK;
    mcap[E_TL].index = song.sel;
    fmt_int(v, song.g[G_BPM]);
    corner_set(E_TR, song.g[G_CLOCK] ? "TEMPO (EXT)" : "TEMPO", v, "BPM");
    mcap[E_TR].bar = BAR_CONT;
    mcap[E_TR].ratio = (int16_t)((song.g[G_BPM] - GP[G_BPM].min) * 1000 / (GP[G_BPM].max - GP[G_BPM].min));
    corner_set(E_BL, "ENGINE", ENGINES[t->eng_req % NENGINES]->name, "");
    mcap[E_BL].bar = BAR_CONT;
    mcap[E_BL].ratio = (int16_t)(eng_rank(t->eng_req % NENGINES) * 1000 / (NENG_SHOWN - 1));
    sound_name(t, b);
    corner_set(E_BR, "SOUND", b[0] ? b : "INIT", "");
    {
        uint32_t total, cur = preset_pos(&total);
        mcap[E_BR].bar = total > 1u && cur < total ? BAR_CONT : BAR_NONE;
        mcap[E_BR].ratio = (int16_t)(total > 1u ? cur * 1000u / (total - 1u) : 0);
    }
}

static int32_t mu_meter(uint32_t c, int32_t h)
{
    track_t *t = &trk[c];
    int32_t pk = t->peak, lg = 0, v, m;
    t->peak = 0;
    if (pk < 64)
        m = 0;
    else {
        while ((pk >> lg) > 1)
            lg++;
        v = lg * 8 + (((pk << 3) >> lg) & 7);
        m = clamp((v - 48) * h / 80, 0, h);
    }
    if (t->p[P_MUTE])
        m = 0;
    if (m < (int32_t)mu.meter[c] - 1)
        m = (int32_t)mu.meter[c] - 1;
    mu.meter[c] = (uint8_t)m;
    return m;
}

static void draw_main_panel(void)
{
    uint32_t c, i;
    const int32_t rh = 30, x0 = MUI_PX + 4;
    gfx_panel(MUI_PX, MUI_PY, MUI_PW, MUI_PH);
    for (c = 0; c < NTRK; c++) {
        const track_t *t = &trk[c];
        int32_t y = MUI_PY + 3 + (int32_t)c * rh, sel = c == song.sel, mute = t->p[P_MUTE] != 0;
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), play = song.playing ? t->seq_idx % len : 0xFFFFu;
        uint32_t bank = song.playing ? play / 16u : (sel ? ui.cursor / 16u : 0u);
        uint16_t tc = mute ? UI_TRACK : TRK_COLOUR[c];
        char b[16];
        int32_t m;
        if (sel)
            gfx_rrect(x0, y, MUI_PW - 8, rh - 2, 3, UI_EDGE);
        gfx_rect(x0 + 2, y + 3, 3, rh - 8, tc);
        b[0] = (char)('1' + c);
        b[1] = 0;
        gfx_draw_text(b, x0 + 10, y + 7, &Arial_14, sel ? UI_VALUE : UI_TITLE);
        gfx_draw_text(ENGINES[t->eng_req % NENGINES]->name, x0 + 28, y + 4, &Arial_8_Bold, tc);
        sound_name(t, b);
        gfx_draw_text(b[0] ? b : "INIT", x0 + 28, y + 15, &Arial_10, mute ? UI_DIM : UI_VALUE);
        if ((song.rec >> c) & 1u)
            gfx_rrect(x0 + 120, y + 9, 8, 8, 4, UI_SEQ_RED);
        if (mute)
            gfx_chip(x0 + 112 - 22, y + 8, "M", UI_BLACK, UI_DIM);
        if (midi_lit(c))
            gfx_rect(x0 + 132, y + 11, 4, 4, UI_LIGHTBLUE);
        /* the pattern: the 16 steps of the bank playing (or the cursor's), the playhead */
        for (i = 0; i < 16u; i++) {
            uint32_t s = bank * 16u + i;
            int32_t sx = x0 + 142 + (int32_t)i * 8;
            uint16_t col;
            if (s >= len)
                col = UI_PANEL;
            else if (s == play)
                col = UI_WHITE;
            else if (step_on(&t->step[s]))
                col = tc;
            else
                col = (i & 3u) ? UI_GRID : 0x2965;
            if (s < len || i == 0u)
                gfx_rect(sx, y + 9, 6, 9, col);
        }
        /* the level */
        m = mu_meter(c, 22);
        gfx_rect(x0 + 276, y + 3, 4, 22, UI_GRID);
        if (m > 0)
            gfx_rect(x0 + 276, y + 3 + 22 - m, 4, m, m > 19 ? UI_SEQ_RED : tc);
        m = (t->p[P_LEVEL] * 22) / 127;
        gfx_rect(x0 + 284, y + 3 + 22 - m, 3, m, mute ? UI_TRACK : UI_DIM);
        (void)i;
    }
}

/* ------------------------------------------------------------ lists --- */
static const mrow_t *list_rows(uint32_t *n, uint32_t *which)
{
    if (mu.grp == G_MIDIG) {
        *n = NELEM(MIDI_ROWS);
        *which = 0;
        return MIDI_ROWS;
    }
    *n = NELEM(SETUP_ROWS);
    *which = 1;
    return SETUP_ROWS;
}
static int row_valued(const mrow_t *r) { return r->kind != LI_MENU || menu_valued(r->id); }
static void row_value(const mrow_t *r, char *b)
{
    const char *u;
    b[0] = 0;
    if (r->kind == LI_GLOBAL) {
        param_format(&GP[r->id], song.g[r->id], b, &u);
        if (u[0]) {
            str_cpy(b + str_len(b), " ", 2);
            str_cpy(b + str_len(b), u, 8);
        }
    } else if (r->kind == LI_OUT) {
        str_cpy(b, midi_out_on ? "ON" : "OFF", 8);
    } else if (menu_valued(r->id)) {
        str_cpy(b, menu_vname(r->id, menu_get(r->id)), 16);
    } else {
        str_cpy(b, "PUSH", 8);
    }
}
static void row_step(const mrow_t *r, int32_t s)
{
    if (r->kind == LI_GLOBAL) {
        song.g[r->id] = (int16_t)param_turn(&GP[r->id], song.g[r->id], s);
    } else if (r->kind == LI_OUT) {
        midi_out_on = s > 0;
    } else if (menu_valued(r->id)) {
        menu_put(r->id, menu_step(r->id, s));
        settings_later();
    }
}
static void row_push(const mrow_t *r)
{
    if (r->kind != LI_MENU || menu_valued(r->id))
        return;
    if (r->id == MI_LCLEAR) {
        if (ml_count())
            confirm_open(CF_LEARN_CLEAR, 0);
        else
            ui_message("NOTHING LEARNED");
    } else if (r->id == MI_CLRALL) {
        confirm_open(CF_CLEAR_ALL, 0);
    }
}
static void corners_list(void)
{
    uint32_t n, w;
    const mrow_t *rows = list_rows(&n, &w), *r = &rows[mu.list_row[w] % n];
    char b[20];
    corner_set(E_TL, "SETTING", r->label, "");
    mcap[E_TL].bar = BAR_CONT;
    mcap[E_TL].ratio = (int16_t)(n > 1u ? mu.list_row[w] * 1000u / (n - 1u) : 0);
    row_value(r, b);
    if (row_valued(r))
        corner_set(E_TR, "VALUE", b, "");
    else {
        corner_set(E_TR, "DO IT", "", "");
        mcap[E_TR].act = 1;
    }
    mcap[E_BL].valid = mcap[E_BR].valid = 0;
}
static void draw_list_panel(void)
{
    uint32_t n, w, i, first;
    const mrow_t *rows = list_rows(&n, &w);
    uint32_t sel = mu.list_row[w] % n;
    gfx_panel(MUI_PX, MUI_PY, MUI_PW, MUI_PH);
    first = sel > 3u ? sel - 3u : 0u;
    if (n > 7u && first > n - 7u)
        first = n - 7u;
    for (i = 0; i < 7u && first + i < n; i++) {
        const mrow_t *r = &rows[first + i];
        int32_t y = MUI_PY + 4 + (int32_t)i * 17;
        char b[20];
        if (first + i == sel)
            gfx_rrect(MUI_PX + 4, y, MUI_PW - 8, 16, 3, UI_EDGE);
        gfx_draw_text(r->label, MUI_PX + 12, y + 4, &Arial_9_Bold, first + i == sel ? ENC_TL_COLOUR : UI_TITLE);
        row_value(r, b);
        gfx_text(b, MUI_PX + MUI_PW - 12, y + 4, &Arial_9_Bold, first + i == sel ? ENC_TR_COLOUR : UI_DIM, AL_RIGHT);
    }
}

/* ------------------------------------------------------------ PERFORM --- */
static const char *const PF_LABEL[PF_NFX] = {"REPEAT 1/8", "REPEAT 1/16", "REPEAT 1/32", "REVERSE", "LPF", "HPF",
                                             "TAPE STOP", "FREEZE", "OCT UP", "OCT DOWN", "FLANGER", "PHASER",
                                             "REV THROW", "ECHO THROW"};
static void perform_keys(void)
{
    fm1_in.notes = mu.kbd_notes;
}
static void perform_open(void)
{
    mu.perf = 1;
    mu.kbd = 0;
    mu.kbd_notes = 0;
    kb_mask = perf_mask = 1u;                    /* (seq.c keyboard_block: the keys are the FX layer's) */
    fm1_in.buttons = 1u;
    perform_keys();
}
static void perform_close(void)
{
    mu.perf = 0;
    mu.kbd_notes = 0;
    perform_keys();                              /* (the keys let go: their effects end, seq.c) */
    perf_latched = 0;
    perf_k[0] = perf_k[1] = perf_k[2] = perf_k[3] = 0;
}
static void perform_poll(void)                   /* after keyboard_block saw the releases: the layer off */
{
    if (!mu.perf && fm1_in.buttons && !kb_layer) {
        fm1_in.buttons = 0;
        kb_mask = perf_mask = 0;
    }
}
static uint32_t perf_effect(uint32_t b)
{
    uint32_t p = PERF_BTN[b];
    if (p == 0xFFu)
        return PF_N;
    p += mu.perf_bank * 7u;
    return p < PF_KEYS ? perf_map[p] : PF_N;
}
static void corners_perform(void)
{
    static const char *const ML[4] = {"FILTER", "CRUSH", "THROW", "DEPTH"};
    uint32_t c;
    char b[8];
    for (c = 0; c < 4u; c++) {
        fmt_int(b, perf_k[c]);
        corner_set(c, ML[c], perf_k[c] ? b : "--", perf_k[c] ? "%" : "");
        mcap[c].bar = c ? BAR_CONT : BAR_BIPOLAR;
        mcap[c].ratio = (int16_t)(perf_k[c] * 10);
    }
}
static void draw_perform_panel(void)
{
    static const uint8_t ORDER[7] = {0, 1, 2, 3, 4, 6, 7};    /* the buttons with an effect */
    static const char *const BN[8] = {"1", "2", "3", "4", "5", "6", "7", "8"};
    uint32_t i, held = perf_held | perf_latched;
    char b[20];
    gfx_panel(MUI_PX, MUI_PY, MUI_PW, MUI_PH);
    for (i = 0; i < 7u; i++) {
        uint32_t bt = ORDER[i], e = perf_effect(bt);
        int32_t col = (int32_t)(i % 4u), row = (int32_t)(i / 4u);
        int32_t x = MUI_PX + 6 + col * 76, y = MUI_PY + 8 + row * 56, on = e < PF_N && ((held >> e) & 1u);
        gfx_rrect(x, y, 72, 50, 4, on ? UI_PINK : UI_CELL);
        gfx_rframe(x, y, 72, 50, 4, on ? UI_PINK : UI_CELL_EDGE);
        gfx_draw_text(BN[bt], x + 6, y + 5, &Arial_10_Bold, on ? UI_BLACK : UI_DIM);
        gfx_text(e < PF_NFX ? PF_LABEL[e] : "--", x + 36, y + 25, &Arial_8_Bold, on ? UI_BLACK : UI_VALUE, AL_CENTRE);
    }
    str_cpy(b, mu.perf_bank ? "BANK B" : "BANK A", sizeof b);
    gfx_text(b, MUI_PX + 6 + 3 * 76 + 36, MUI_PY + 8 + 56 + 12, &Arial_9_Bold, UI_LIGHTBLUE, AL_CENTRE);
    gfx_text("VOL \x5e \x5f", MUI_PX + 6 + 3 * 76 + 36, MUI_PY + 8 + 56 + 28, &Arial_8, UI_DIM, AL_CENTRE);
    gfx_text("6: EXIT", MUI_PX + 6 + 3 * 76 + 36, MUI_PY + 8 + 56 + 40, &Arial_8, UI_DIM, AL_CENTRE);
}

/* -------------------------------------------------------- dialogs --- */
static void confirm_yes(void)
{
    uint32_t kind = ui.confirm;
    ui.confirm = 0;
    ui.force = 1;
    mu.panel_clear = 1;
    if (kind == CF_OVR_PROJ) {
        name_open(NK_PROJ_SAVE, ui.confirm_trk & 3u);
    } else if (kind == CF_OVR_USER) {
        name_open(NK_USER_SAVE, ui.confirm_trk);
    } else if (kind == CF_ERASE_USER) {
        up_ui(1u, ui.confirm_trk);
    } else if (kind == CF_ERASE_PROJ) {
        (void)project_erase(ui.confirm_trk & 3u);
    } else if (kind == CF_LOAD_PAT) {
        pat_load_ui(&trk[ui.confirm_trk % NTRK], pat_pick());
        mu_say("HOLD SAVE TO UNDO");
    } else if (kind == CF_CLEAR_MOTION) {
        track_t *t = &trk[ui.confirm_trk % NTRK];
        if (!chain_busy()) { load_begin(t, UNDO_PAT); motion_clear(t); load_end(t); ui_message("AUTOMATION CLEARED"); }
    } else if (kind == CF_DEL_ROW) {
        uint32_t r = ui.confirm_trk;
        if (!chain_busy() && r < chain_config.count) {
            for (; r + 1u < chain_config.count; r++) chain_config.row[r] = chain_config.row[r + 1u];
            chain_config.count--;
            if (ui.song_row > chain_config.count) ui.song_row = chain_config.count;
            ui_message("SECTION DELETED");
        }
    } else if (kind == CF_CLEAR_SONG) {
        if (!chain_busy()) { chain_defaults(&chain_config); ui.song_row = 0; ui_message("SONG CLEARED"); }
    } else if (kind == CF_INIT_SOUND) {
        if (!chain_busy()) { set_engine(TSEL->eng_req); ui_message("SOUND INIT"); }
    } else if (kind == CF_LEARN_CLEAR) {
        ui_message(ml_clear_all() ? "LEARN CLEARED" : "NOTHING LEARNED");
    } else if (kind == CF_LOAD_PROJ) {
        project_load(ui.confirm_trk & 3u);
    } else if (kind == CF_CLEAR_ALL) {
        (void)project_new();
    } else if (kind == CF_CLEAN_SOUND) {
        if (!chain_busy()) { clean_engine(); ui_message("CLEAN INIT"); }
    } else {
        track_t *t = &trk[ui.confirm_trk % NTRK];
        load_begin(t, UNDO_PAT);
        track_defaults_steps(t);
        load_end(t);
        t->nheld = 0;
        t->arp_phys = 0;
        if (kind == CF_CLEAR_TRK) {
            char b[12] = "1 CLEARED";
            b[0] = (char)('1' + ui.confirm_trk);
            ui_say("TRACK ", b);
        } else {
            ui_message("PATTERN CLEARED");
        }
    }
}
static void confirm_no(void)
{
    ui.confirm = 0;
    ui.force = 1;
    mu.panel_clear = 1;
}
static void draw_dialog(const char *a, const char *b, const char *yes, const char *no)
{
    gfx_panel(MUI_PX, MUI_PY, MUI_PW, MUI_PH);
    gfx_rrect(MUI_PX + 30, MUI_PY + 14, MUI_PW - 60, MUI_PH - 28, 5, UI_EDGE);
    gfx_text(a, 160, MUI_PY + 34, &Arial_12_Bold, UI_VALUE, AL_CENTRE);
    if (b && b[0])
        gfx_text(b, 160, MUI_PY + 56, &Arial_10, UI_TITLE, AL_CENTRE);
    gfx_text(no, MUI_PX + 40, MUI_PY + 88, &Arial_9_Bold, ENC_BL_COLOUR, AL_LEFT);
    gfx_text(yes, MUI_PX + MUI_PW - 40, MUI_PY + 88, &Arial_9_Bold, ENC_BR_COLOUR, AL_RIGHT);
}
static void corners_dialog(void)
{
    uint32_t c;
    for (c = 0; c < 4u; c++)
        mcap[c].valid = 0;
    corner_set(E_BL, "CANCEL", "", "");
    mcap[E_BL].act = 1;
    corner_set(E_BR, "CONFIRM", "", "");
    mcap[E_BR].act = 1;
}

/* NAME: TL the cursor, TR the character, BL the category (a user preset) or a random name (a project), BR SAVE */
static void corners_name(void)
{
    char b[4];
    fmt_int(b, nm.cur + 1);
    corner_set(E_TL, "CURSOR", b, "");
    b[0] = nm.cur < nm.len ? nm.s[nm.cur] : ' ';
    b[1] = 0;
    corner_set(E_TR, "CHARACTER", b[0] == ' ' ? "SPACE" : b, "");
    if (nm.kind <= NK_USER_RENAME)
        corner_set(E_BL, "CATEGORY", CAT_NAME[nm.cat % CAT_N], "");
    else
        corner_set(E_BL, "RANDOM", "TURN", "");
    corner_set(E_BR, "SAVE", "", "");
    mcap[E_BR].act = 1;
}
static void draw_name_panel(void)
{
    char t[24];
    uint32_t i;
    int32_t x;
    gfx_panel(MUI_PX, MUI_PY, MUI_PW, MUI_PH);
    nm_title(t);
    gfx_text(t, 160, MUI_PY + 14, &Arial_9_Bold, UI_TITLE, AL_CENTRE);
    x = 160 - (int32_t)NM_LEN * 11;
    for (i = 0; i < NM_LEN; i++) {
        char c[2] = {i < nm.len ? nm.s[i] : 0, 0};
        int32_t cx = x + (int32_t)i * 22;
        gfx_rrect(cx, MUI_PY + 40, 19, 28, 3, i == nm.cur ? UI_EDGE : UI_CELL);
        if (c[0] && c[0] != ' ')
            gfx_text(c, cx + 10, MUI_PY + 47, &Arial_14, i == nm.cur ? ENC_TR_COLOUR : UI_VALUE, AL_CENTRE);
        if (i == nm.cur)
            gfx_rect(cx + 2, MUI_PY + 64, 15, 2, ENC_TL_COLOUR);
    }
    if (!nm.len && nm.ph[0])
        gfx_text(nm.ph, 160, MUI_PY + 80, &Arial_9, UI_DIM, AL_CENTRE);
    gfx_text("PUSH BR: SAVE    PUSH BL: CANCEL", 160, MUI_PY + 100, &Arial_8_Bold, UI_DIM, AL_CENTRE);
}

/* ------------------------------------------------------------ input --- */
/* Momentum's encoder scaling (main.cpp encScaling): a count to pass first, by the range of the value */
static int32_t mu_scale(uint32_t e, int32_t delta, int32_t range)
{
    int32_t lim;
    if (range >= 64 && range <= 127) lim = 3;
    else if (range >= 32 && range <= 63) lim = 4;
    else if (range >= 16 && range <= 31) lim = 6;
    else if (range >= 8 && range <= 15) { lim = 9; delta = delta > 3 ? 2 : delta < -3 ? -2 : delta; }
    else if (range >= 4 && range <= 7) { lim = 12; delta = delta > 1 ? 1 : delta < -1 ? -1 : delta; }
    else if (range >= 1 && range <= 3) { lim = 15; delta = delta > 1 ? 1 : delta < -1 ? -1 : delta; }
    else lim = 2;
    mu.enc_cnt[e] = (int8_t)clamp(mu.enc_cnt[e] + delta, -100, 100);
    if (mu.enc_cnt[e] < -lim || mu.enc_cnt[e] > lim) {
        mu.enc_cnt[e] = 0;
        return delta;
    }
    return 0;
}

static int32_t enc_range(uint32_t e)               /* the range of what encoder e changes, for mu_scale */
{
    const mpage_t *p = mu_page();
    const page_t *pg;
    int16_t *vp;
    const param_desc_t *d;
    if (name_on())
        return e == E_TL ? 12 : e == E_TR ? 42 : 8;
    if (p->kind == MK_MAIN)
        return e == E_TL ? 3 : e == E_TR ? 200 : e == E_BL ? 12 : 40;
    if (p->kind == MK_LIST)
        return e == E_TL ? 9 : 6;
    if (p->kind == MK_PERFORM)
        return 100;
    pg = cur_page();
    if (pg->scope == SC_STEP) {
        if (detail_on())
            return 100;
        return e == E_TL ? 63 : e == E_TR ? 40 : 15;
    }
    if (pg->scope == SC_TRK)
        return e == E_BR ? 1 : 127;
    if (pg->graph == GR_MOD && e == E_TL)
        return 3;
    if (lock_held()) {
        uint32_t id = lock_id(e);
        if (id != 0xFFu) {
            d = track_desc(TSEL, id);
            return d->max - d->min;
        }
    }
    d = page_desc(pg, e, &vp);
    if (d && vp)
        return d->fmt == F_ENUM ? d->max - d->min : d->max - d->min;
    return 30;
}

static void main_turn(uint32_t e, int32_t s)
{
    switch (e) {
    case E_TL:
        track_select((uint32_t)clamp((int32_t)song.sel + s, 0, NTRK - 1));
        break;
    case E_TR:
        if (song.g[G_CLOCK]) {
            ui_message("TEMPO: CLOCK IS EXT");
            break;
        }
        song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + s, GP[G_BPM].min, GP[G_BPM].max);
        break;
    case E_BL:
        if (chain_busy()) { ui_message("STOP TO EDIT"); break; }
        select_engine(eng_step(TSEL->eng_req, s > 0 ? 1 : -1));
        break;
    default:
        if (chain_busy()) { ui_message("STOP TO EDIT"); break; }
        eng_list_step(s);
        break;
    }
}

static void list_turn(uint32_t e, int32_t s)
{
    uint32_t n, w;
    const mrow_t *rows = list_rows(&n, &w);
    if (e == E_TL)
        mu.list_row[w] = (uint8_t)clamp((int32_t)mu.list_row[w] + s, 0, (int32_t)n - 1);
    else if (e == E_TR)
        row_step(&rows[mu.list_row[w] % n], s);
}

static void perform_turn(uint32_t e, int32_t s)
{
    int32_t lo = e == 0u ? -100 : 0;
    perf_k[e] = (int8_t)clamp(perf_k[e] + s * 2, lo, 100);
}

/* a turn of encoder e, delta as EncoderTool counts it (accelerated) */
static void mu_turn(uint32_t e, int32_t delta)
{
    const mpage_t *p = mu_page();
    int32_t s = mu_scale(e, delta, enc_range(e));
    if (!s)
        return;
    if (ui.confirm)
        return;
    if (name_on()) {
        if (e < 3u)
            nm_knob(e, s);
        return;
    }
    switch (p->kind) {
    case MK_MAIN: main_turn(e, s); return;
    case MK_LIST: list_turn(e, s); return;
    case MK_PERFORM: perform_turn(e, s); return;
    default: break;
    }
    if (lock_held() && cur_page()->graph == GR_ROLL && e != E_TL) {
        lock_turn(e, s, lock_held());               /* STEP with the step held: its locks of the last value page */
        return;
    }
    if (mu.step_lock && e == E_TL) {                 /* (the cursor moves: the lock goes with it) */
        mu.step_lock = 0;
        mui_lock_mask = 0;
    }
    ui.hot_col = (uint8_t)e;
    ui.hot_t = 30;
    edit_param(e, s);
    if (p->kind == MK_PATTERN)
        cursor_fix();
}

/* STEP / the DRUM grid: the encoders' pushes */
static void step_push(uint32_t e, int held)
{
    track_t *t = TSEL;
    step_t *st = &t->step[ui.cursor];
    if (chain_busy()) { ui_message("STOP TO EDIT"); return; }
    if (held && e == E_TL) {                         /* the cursor step held: knobs lock (TL push again: let go) */
        if (drum_track(t) && !step_on(st))
            return;
        mu.step_lock = !mu.step_lock;
        mui_lock_mask = mu.step_lock ? (uint64_t)1 << ui.cursor : 0u;
        ui_message(mu.step_lock ? (ui.plk_src ? "TURN TO LOCK" : "OPEN A PAGE FIRST") : "LOCK DONE");
        return;
    }
    if (mu.step_lock) {
        mu.step_lock = 0;
        mui_lock_mask = 0;
        return;
    }
    step_undo_take(t, 0);
    if (drum_track(t)) {
        if (e == E_TL || e == E_BL)
            grid_hit(t, ui.cursor, ui.lane, 2);
        else if (e == E_BR)
            grid_acc(t, ui.cursor, ui.lane, 2);
        else
            aud_req = (uint16_t)((uint32_t)ui.cursor << 8 | (song.sel + 1u));
    } else if (e == E_TL) {                          /* the step on (the last note) / off */
        if (step_on(st))
            step_clear(st);
        else {
            st->note[0] = last_note;
            st->n = 1;
            st->time = ST_NOTE;
            st->vel = 0;
        }
    } else if (e == E_TR) {                          /* hear it */
        aud_req = (uint16_t)((uint32_t)ui.cursor << 8 | (song.sel + 1u));
    } else if (e == E_BL) {                          /* a TIE from the step before / back to a REST */
        st->time = st->time == ST_TIE ? ST_REST : ST_TIE;
        if (st->time == ST_REST)
            st->n = 0;
    } else {                                         /* ACCENT */
        st->flags ^= SF_ACCENT;
    }
    motion_undo_done(t);
}

/* the encoder push on a value page: the value's default; on an action page: the action */
static void mu_push(uint32_t e, int held)
{
    const mpage_t *p = mu_page();
    const page_t *pg;
    int16_t *vp;
    const param_desc_t *d;
    if (ui.confirm) {
        if (e == E_BR) confirm_yes();
        else if (e == E_BL) confirm_no();
        return;
    }
    if (name_on()) {
        if (e == E_BR) { name_ok(); mu.panel_clear = 1; }
        else if (e == E_BL) { name_close(); mu.panel_clear = 1; }
        return;
    }
    switch (p->kind) {
    case MK_MAIN:
        if (e == E_TL) {                             /* mute */
            TSEL->p[P_MUTE] = (int16_t)!TSEL->p[P_MUTE];
            ui_message(TSEL->p[P_MUTE] ? "TRACK MUTED" : "TRACK ON");
        } else if (e == E_TR) {
            glo_tap();
        } else if (e == E_BL) {
            mu_open(G_SOUND, 0);
        } else {
            mu_open(G_SAVEG, 0);                     /* SOUNDS */
        }
        return;
    case MK_LIST: {
        uint32_t n, w;
        const mrow_t *rows = list_rows(&n, &w);
        if (e == E_TR)
            row_push(&rows[mu.list_row[w] % n]);
        return;
    }
    case MK_PERFORM:
        perf_k[e] = 0;
        return;
    default:
        break;
    }
    pg = cur_page();
    if (pg->scope == SC_STEP && !detail_on()) {
        step_push(e, held);
        return;
    }
    if (held)
        return;
    if (pg->graph == GR_SONG || pg->graph == GR_EVENTS || pg->graph == GR_PATS) {
        if (pg->graph != GR_PATS || e == E_TR)
            act_do();
        return;
    }
    if ((act_cols() >> e) & 1u) {
        ui.act = (uint8_t)(e + 1u);
        act_do();
        return;
    }
    if (pg->graph == GR_BROWSE) {                    /* SOUNDS: TL push loads the next sound list ...: the browser */
        if (e == E_TR)
            preset_mark(1);
        return;
    }
    if (pg->scope == SC_TRK) {                       /* MIXER: LEVEL PAN REV to their defaults, MUTE toggles */
        if (e == E_BR)
            TSEL->p[P_MUTE] = (int16_t)!TSEL->p[P_MUTE];
        else
            TSEL->p[e == E_TL ? P_LEVEL : e == E_TR ? P_PAN : P_REV] =
                TP[e == E_TL ? P_LEVEL : e == E_TR ? P_PAN : P_REV].def;
        return;
    }
    if (pg->graph == GR_MOD && e == E_TL)
        return;
    if (fop_page(pg->graph))
        return;
    d = page_desc(pg, e, &vp);
    if (d && vp && d->max > d->min) {
        *vp = d->def;
        if (pg->scope != SC_GLOBAL)
            motion_capture(TSEL, (uint32_t)(vp - TSEL->p), *vp);
        ui_message("DEFAULT");
    }
}

/* ---------------------------------------------------- the buttons --- */
static void transport_toggle(void)
{
    if (song.playing || chain_busy() || seq_counting())
        transport_req = 2;
    else if (mu_page()->kind == MK_FEL && cur_page()->graph == GR_SONG)
        chain_play_ui();
    else
        transport_req = 1;
}
static void all_stop(void)
{
    transport_req = 2;
    panic_req = (uint8_t)((1u << NTRK) - 1u);
    perf_latched = 0;
    mu_say("STOP  ALL NOTES OFF");
}
static void vol_step(int32_t s)
{
    int32_t v = clamp(port_master + s * 32, 0, 1023);
    char b[16];
    port_master = v;
    str_cpy(b, "VOLUME ", sizeof b);
    fmt_int(b + 7, v * 100 / 1023);
    str_cpy(b + str_len(b), "%", 4);
    mu_say(b);
}
static void kbd_toggle(void)
{
    if (mu.perf)
        perform_close();
    mu.kbd = !mu.kbd;
    mu.kbd_notes = 0;
    fm1_in.notes = 0;
    mu_say(mu.kbd ? "KEYBOARD ON" : "KEYBOARD OFF");
}

static void btn_event(uint32_t b, uint32_t ev)
{
    if (ui.confirm) {                                /* a dialog: B7 confirms, any other button cancels */
        if (ev == EV_TAP) {
            if (b == MB_B7) confirm_yes();
            else confirm_no();
        }
        return;
    }
    if (name_on()) {
        if (ev == EV_TAP && b <= MB_B8) { name_close(); mu.panel_clear = 1; }
        return;
    }
    if (b == MB_UP || b == MB_DN) {
        int32_t d = b == MB_UP ? 1 : -1;
        if (mu.perf) {
            if (ev == EV_TAP) mu.perf_bank = (uint8_t)(d > 0 ? 1 : 0);
            return;
        }
        if (mu.kbd) {
            if (ev == EV_TAP) {
                song.octave = (int8_t)clamp(song.octave + d, -3, 3);
                return;
            }
        }
        if (ev == EV_TAP)
            track_select((uint32_t)clamp((int32_t)song.sel + d, 0, NTRK - 1));
        else
            vol_step(d);
        return;
    }
    if (mu.perf) {                                   /* (B6 tap: leave; the rest are the effects, held) */
        if (b == MB_B6 && ev == EV_TAP) {
            perform_close();
            mu_main();
        }
        return;
    }
    if (ev == EV_REPEAT)
        return;
    if (b == MB_B8) {
        if (ev == EV_TAP)
            transport_toggle();
        else if (rec_tap())
            ui_message((song.rec >> song.sel) & 1u ? "RECORD ARMED" : "RECORD OFF");
        return;
    }
    if (b == MB_B7 && ev == EV_HOLD) {
        undo_swap();
        return;
    }
    if (ev == EV_TAP) {
        mu_group(GRP_TAP[b]);
        return;
    }
    if (GRP_HOLD[b] == G_PERF) {
        mu_open(G_PERF, 0);
        perform_open();
        return;
    }
    if (GRP_HOLD[b] == mu.grp && mu.grp != G_HOME)
        mu_main();                                   /* held in its own group: MAIN */
    else
        mu_group(GRP_HOLD[b]);
}

/* the raw buttons (bit MB_*), each frame: taps on release, holds after MB_HOLD_MS, combos, KEYBOARD and PERFORM keys */
static void mu_buttons(uint32_t down)
{
    uint32_t now = fm1_ms, b, pressed = down & ~mu.down, released = mu.down & ~down;
    uint32_t keys = mu.kbd || mu.perf;
    for (b = 0; b < MB_N; b++)
        if ((pressed >> b) & 1u) {
            mu.t0[b] = now;
            mu.held &= ~(1u << b);
            mu.used &= ~(1u << b);
        }
    /* combos: VOL▲ + VOL▼ (KEYBOARD), B2 + B3 (STOP); pressed close together */
    if ((down & 0x300u) == 0x300u && ((pressed >> MB_UP) & 1u || (pressed >> MB_DN) & 1u) &&
        !((mu.used | mu.held) & 0x300u) && (uint32_t)(now - mu.t0[(pressed >> MB_UP) & 1u ? MB_DN : MB_UP]) < MB_COMBO_MS) {
        mu.used |= 0x300u;
        if (mu.perf) { perform_close(); mu_main(); }
        else kbd_toggle();
    }
    if (!keys && (down & 6u) == 6u && ((pressed >> MB_B2) & 1u || (pressed >> MB_B3) & 1u) && !((mu.used | mu.held) & 6u) &&
        (uint32_t)(now - mu.t0[(pressed >> MB_B2) & 1u ? MB_B3 : MB_B2]) < MB_COMBO_MS) {
        mu.used |= 6u;
        all_stop();
    }
    if (keys) {                                      /* B1..B8 are keys (PERFORM: not B6) */
        uint32_t k;
        for (b = 0; b < 8u; b++) {
            uint32_t bit;
            if (mu.perf && b == MB_B6)
                continue;
            if (mu.perf) {
                uint32_t p = PERF_BTN[b] + mu.perf_bank * 7u;
                k = p < 16u ? WHITE_KEY[p] : 27u;
            } else {
                k = KBD_KEY[b];
            }
            if (k >= 27u)
                continue;
            bit = 1u << k;
            if ((pressed >> b) & 1u) {
                mu.kbd_notes |= bit;
                mu.used |= 1u << b;
            }
            if ((released >> b) & 1u)
                mu.kbd_notes &= ~bit;
        }
        if (mu.perf)
            perform_keys();
        else
            fm1_in.notes = mu.kbd_notes;
    }
    for (b = 0; b < MB_N; b++) {
        uint32_t bit = 1u << b;
        if ((released & bit) && !(mu.used & bit) && !(mu.held & bit))
            btn_event(b, EV_TAP);
        if ((down & bit) && !(mu.used & bit)) {
            if (!(mu.held & bit) && (uint32_t)(now - mu.t0[b]) >= MB_HOLD_MS) {
                mu.held |= bit;
                mu.last_rep[b] = now;
                btn_event(b, EV_HOLD);
            } else if ((mu.held & bit) && (b == MB_UP || b == MB_DN) && (uint32_t)(now - mu.last_rep[b]) >= MB_REPEAT_MS) {
                mu.last_rep[b] = now;
                btn_event(b, EV_REPEAT);
            }
        }
    }
    mu.down = down;
}

/* ------------------------------------------------------ MIDI step entry --- */
/* On STEP with the track armed and stopped (or STEP REC), MIDI notes write the cursor step as the FM-1's keys do
 * (ui_input.c seq_entry): the notes held together, then the cursor moves on when the last is let go */
static int midi_entry_on(void)
{
    const mpage_t *p = mu_page();
    return p->kind == MK_FEL && cur_page()->graph == GR_ROLL && !detail_on() && !ui.confirm && !name_on() &&
           ((song.rec >> song.sel) & 1u) && !live_rec_sel() && !seq_counting() && !chain_busy() && !drum_track(TSEL);
}
static void midi_entry(uint32_t note, uint32_t on)
{
    track_t *t = TSEL;
    step_t *st = &t->step[ui.cursor];
    uint32_t f, j;
    if (on) {
        f = motion_guard();
        if (!mu.midi_entry_open) {
            mu.midi_entry_open = 1;
            step_undo_take(t, 0);
            st->n = 0;
            st->time = ST_NOTE;
            st->flags &= (uint8_t)~SF_ACCENT;
        }
        for (j = 0; j < st->n && st->note[j] != note; j++)
            ;
        if (j == st->n && st->n < 4u && !(t->p[P_VOICE] && st->n))
            st->note[st->n++] = (uint8_t)note;
        last_note = (uint8_t)note;
        motion_unguard(f);
        mu.midi_entry_n++;
        return;
    }
    if (mu.midi_entry_n && !--mu.midi_entry_n && mu.midi_entry_open) {
        mu.midi_entry_open = 0;
        motion_undo_done(t);
        cursor_set(ui.cursor + 1);
    }
}

/* ------------------------------------------------------------ frames --- */
static uint32_t view_signature(void)
{
    const mpage_t *p = mu_page();
    return (uint32_t)mu.grp * 7919u + mu.idx[mu.grp] * 131u + song.sel * 17u + (ui.confirm ? 1000003u : 0u) +
           (name_on() ? 2000003u : 0u) + (uint32_t)p->kind * 3u + TSEL->eng_req * 104729u + (mu.step_lock ? 7u : 0u);
}

static void mu_frame(uint16_t *fb)
{
    const mpage_t *p;
    uint32_t sig, pages = 0, cur = 0, i;
    const mgroup_t *gr;
    g_fb = fb;
    mu.frame++;
    ui.frame++;                                      /* Felucca's frame count (ui_draw.c ui_draw): the scope and the
                                                     * other animated graphs redraw on it (ui_graph.c graph_signature) */
    if (mu_page()->kind == MK_FEL && !mpage_ok(mu_page()))
        mu_open(mu.grp, mu.idx[mu.grp]);           /* (the engine changed: its pages) */
    p = mu_page();
    if (p->kind == MK_FEL || p->kind == MK_PATTERN)
        cursor_fix();
    mu_palette();
    sig = view_signature();
    if (sig != mu.view_sig) {
        mu.view_sig = sig;
        mu.panel_clear = 1;
    }
    /* the bands outside the panel: cleared each frame */
    gfx_rect(0, 0, SCR_W, MUI_PY, UI_BG);
    gfx_rect(0, MUI_PY + MUI_PH, SCR_W, SCR_H - MUI_PY - MUI_PH, UI_BG);
    if (mu.panel_clear) {
        gfx_rect(0, MUI_PY, SCR_W, MUI_PH, UI_BG);
        gfx_panel(MUI_PX, MUI_PY, MUI_PW, MUI_PH);
    }
    for (i = 0; i < 4u; i++)
        mcap[i].valid = 0;
    if (ui.confirm) {
        char a[32], b[32];
        confirm_text(a, b);
        corners_dialog();
        draw_dialog(a, b, "CONFIRM: PUSH BR / B7", "CANCEL: PUSH BL");
    } else if (name_on()) {
        corners_name();
        draw_name_panel();
    } else {
        switch (p->kind) {
        case MK_MAIN:
            corners_main();
            draw_main_panel();
            break;
        case MK_LIST:
            corners_list();
            draw_list_panel();
            break;
        case MK_PERFORM:
            corners_perform();
            draw_perform_panel();
            break;
        default:
            corners_felucca();
            draw_felucca_graph();
            break;
        }
    }
    mu.panel_clear = 0;
    draw_corners();
    gr = &MGROUPS[mu.grp];
    for (i = 0; i < gr->n; i++)
        if (mpage_ok(&gr->pg[i])) {
            if (i == mu.idx[mu.grp])
                cur = pages;
            pages++;
        }
    {
        char t[24];
        const char *pt = mpage_title(p);
        if (mu.grp == G_HOME && p->kind == MK_MAIN)
            str_cpy(t, "MAIN", sizeof t);
        else if (str_eq(pt, gr->name) || p->kind == MK_PATTERN || mu.grp == G_SOUND)
            str_cpy(t, pt, sizeof t);
        else {
            str_cpy(t, gr->name, sizeof t);
            str_cpy(t + str_len(t), " ", 2);
            str_cpy(t + str_len(t), pt, sizeof t - str_len(t));
        }
        if (mu.grp == G_SEQ && p->kind == MK_FEL && str_eq(p->title, "STEP") && drum_track(TSEL))
            str_cpy(t, "SEQ GRID", sizeof t);
        draw_header(t, pages, cur);
    }
    if (ui.msg_t)                                    /* (Felucca's messages: frames) */
        ui.msg_t--;
    if (ui.hot_t)
        ui.hot_t--;
    if (ui.bpm_t)
        ui.bpm_t--;
}

/* the LEDs (bit n: button n + 1): the group shown, red for a tap's group, green for a hold's; PLAY green, REC red */
static void mu_leds(uint8_t *r, uint8_t *g)
{
    uint32_t b;
    uint8_t rr = 0, gg = 0;
    if (mu.kbd) {
        for (b = 0; b < 8u; b++)
            if ((mu.kbd_notes >> KBD_KEY[b]) & 1u)
                gg |= (uint8_t)(1u << b);
        *r = 0;
        *g = gg;
        return;
    }
    if (mu.perf) {
        for (b = 0; b < 8u; b++) {
            uint32_t e = perf_effect(b);
            if (b == MB_B6)
                gg |= 1u << b;
            else if (e < PF_N && (((perf_held | perf_latched) >> e) & 1u))
                rr |= (uint8_t)(1u << b);
        }
        *r = rr;
        *g = gg;
        return;
    }
    for (b = 0; b < 7u; b++) {
        if (GRP_TAP[b] == mu.grp)
            rr |= (uint8_t)(1u << b);
        if (GRP_HOLD[b] == mu.grp)                   /* (MAIN too: green = a hold group shown) */
            gg |= (uint8_t)(1u << b);
    }
    if (song.playing || seq_counting()) {
        if (!seq_counting() || ((fm1_ms / 250u) & 1u))   /* (counting in: a blink) */
            gg |= 0x80u;
    }
    if ((song.rec >> song.sel) & 1u)
        rr |= 0x80u;
    *r = rr;
    *g = gg;
}

static void mu_init(void)
{
    mu.grp = G_HOME;
    mu_main();
    mu.started = 1;
}
