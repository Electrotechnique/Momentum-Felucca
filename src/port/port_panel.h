/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: the FM-1's panel and screen (felucca-bsp boards/fm1) as Felucca's own UI code reads and draws
 * them. That UI is compiled for its logic (sounds, patterns, projects, tools: ui.c and the rest), never run: Momentum
 * has its own (ui/). So the keys and knobs read nothing and the screen and LEDs go nowhere. After Felucca's browser
 * build (web/emu/felucca_web.c), which gives the same functions a simulated FM-1. */
#define FM1_NCOL 11u
static const int8_t FM1_KEYMAP[6][FM1_NCOL] = {      /* as bsp/boards/fm1/fm1_input.h: key id at (column, row bit) */
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
static uint8_t fm1_led[FM1_NCOL], fm1_led_dim[FM1_NCOL], fm1_led_breath[FM1_NCOL], fm1_led_mid[FM1_NCOL];
static void fm1_led_dim_level(uint32_t lo) { (void)lo; }
static void fm1_led_anim_start(uint32_t glow) { (void)glow; }
static int fm1_led_anim_on(void) { return 0; }
static void fm1_led_idle_start(uint32_t glow) { (void)glow; }
static int fm1_led_idle_on(void) { return 0; }
static void fm1_led_anim_stop(void) {}
static uint32_t fm1_input_edges(uint32_t *released)
{
    if (released)
        *released = 0;
    return 0;
}
static uint32_t fm1_input_note_edges(void) { return 0; }
static int32_t fm1_enc_take(uint32_t e) { (void)e; return 0; }
static void fm1_input_init(void) {}
static void fm1_input_tick(void) {}
static void fm1_wdt_feed(void) {}

/* Felucca's panel graphics (ui_graph.c: the 240 x 122 strip at y 76 of its screen) land in Momentum's panel: ui/mui.c
 * mui_blit / mui_fill place them while mui_gfx_on is set, everything else Felucca would draw goes nowhere */
static uint8_t mui_gfx_on;
static uint8_t mui_cap_on;               /* ui_draw.c draw_column / draw_act_column: to the corners (mui_cap_column) */
static uint64_t mui_lock_mask;           /* ui_input.c lock_held: the steps Momentum's STEP page holds for locks */
static void mui_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c);
static void mui_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p);
static void mui_cap_column(uint32_t c, const char *label, const char *val, const char *unit, uint16_t vc, int32_t ratio,
                           uint32_t act);
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    if (mui_gfx_on)
        mui_fill(x, y, w, h, c);
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    if (mui_gfx_on)
        mui_blit(x, y, w, h, p);
}
static void lcd_sync(void) {}
static void lcd_power(uint32_t s) { (void)s; }
static void lcd_wake_now(void) {}
static void lcd_init(void) {}
