/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: drawing into the 320 x 240 RGB565 frame buffer, in Momentum's style (its DisplayStyle.h, MIT,
 * ElectroTechnique: the colours, the encoder corners, the header band, the graphic panel), written in C so the UI can
 * live beside Felucca's core. Text uses the ILI9341_t3n fonts (Arial, Arial Bold), drawn straight into the buffer.
 *
 * Screen grid (as Momentum's):
 *   corners   label / value / bar at the top (y 2-42) and bottom (y 194-238)
 *   header    y 49-60: chips (left), title and page pips (centre), voice dots (right)
 *   panel     x 4-316, y 64-190 */
#include "ILI9341_fonts.h"
#include "ili9341_t3n_font_Arial.h"
#include "ili9341_t3n_font_ArialBold.h"

#define SCR_W 320
#define SCR_H 240

/* Colours (RGB565), Momentum's */
#define UI_BG 0x0000
#define UI_PANEL 0x0862          /* #0A0D11 */
#define UI_EDGE 0x1905           /* #1C232C */
#define UI_GRID 0x10E4           /* #161C23 */
#define UI_TRACK 0x4AAC          /* #4E5761: unlit pips, bar segments, bar tracks */
#define UI_DIM 0x7C32            /* #7C8691 */
#define UI_TITLE 0xADB8          /* #AEB7C1 */
#define UI_VALUE 0xF79E          /* #F2F2F2 */
#define UI_PIP_ON 0xCE9B         /* #C8D0D8 */
#define UI_VOICE_ON 0x4E94       /* #4FD1A5 */
#define UI_SEQ_RED 0xC125        /* #C0262D */
#define UI_NEUTRAL_FILL 0x18E4   /* #1B1F25 */
#define UI_CELL 0x10A3           /* #11161C */
#define UI_CELL_EDGE 0x2987      /* #2A3038 */
#define UI_WHITE 0xFFFF
#define UI_BLACK 0x0000
#define UI_LIGHTBLUE 0x853E
#define UI_YELLOW 0xFFE0
#define UI_ORANGE 0xFD20
#define UI_GREEN 0x07E0
#define UI_PINK 0xF81F

/* Each graphic element takes the colour of the encoder that changes it (Momentum's rule) */
#define ENC_TL_COLOUR UI_WHITE
#define ENC_TR_COLOUR UI_LIGHTBLUE
#define ENC_BL_COLOUR UI_ORANGE
#define ENC_BR_COLOUR UI_YELLOW
#define ENC_TL_TINT 0x39C7
#define ENC_TR_TINT 0x1928
#define ENC_BL_TINT 0x3940
#define ENC_BL_FILL 0x28E0
#define ENC_BR_TINT 0x39C0

/* The four tracks' colours */
static const uint16_t TRK_COLOUR[4] = {0x4E94, 0x6D7F, 0xF3B5, 0xFE08};   /* teal, blue, pink, amber */
static const uint16_t TRK_TINT[4] = {0x1144, 0x112A, 0x3088, 0x3940};

#define MUI_PX 4
#define MUI_PY 64
#define MUI_PW 312
#define MUI_PH 126
#define CORNER_BAR_W 120
#define CORNER_BAR_H 3

enum { AL_LEFT, AL_CENTRE, AL_RIGHT };

static uint16_t *g_fb;                       /* the frame being drawn */

/* ------------------------------------------------------------------ fills --- */
static inline void gfx_fill16(uint16_t *p, int32_t a, int32_t b, uint16_t c)
{
    if (a >= b)
        return;
    while ((a & 3) && a < b)
        p[a++] = c;
    {
        const uint64_t c4 = c * 0x0001000100010001ULL;
        uint64_t *q = (uint64_t *)(p + a);
        int32_t n;
        for (n = (b - a) >> 2; n > 0; n--)
            *q++ = c4;
        for (a += (b - a) & ~3; a < b; a++)
            p[a] = c;
    }
}

static void gfx_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    int32_t x1 = x + w > SCR_W ? SCR_W : x + w, y1 = y + h > SCR_H ? SCR_H : y + h;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    for (; y < y1; y++)
        gfx_fill16(g_fb + y * SCR_W, x, x1, c);
}

static inline void gfx_px(int32_t x, int32_t y, uint16_t c)
{
    if ((uint32_t)x < SCR_W && (uint32_t)y < SCR_H)
        g_fb[y * SCR_W + x] = c;
}

static void gfx_hline(int32_t x, int32_t y, int32_t w, uint16_t c) { gfx_rect(x, y, w, 1, c); }
static void gfx_vline(int32_t x, int32_t y, int32_t h, uint16_t c)
{
    int32_t i;
    if ((uint32_t)x >= SCR_W)
        return;
    for (i = 0; i < h; i++)
        gfx_px(x, y + i, c);
}

static void gfx_frame(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    gfx_hline(x, y, w, c);
    gfx_hline(x, y + h - 1, w, c);
    gfx_vline(x, y, h, c);
    gfx_vline(x + w - 1, y, h, c);
}

/* a rounded rectangle, corner radius r (r <= 6): the corner rows are shortened as a circle would */
static int32_t gfx_inset(int32_t r, int32_t row)      /* pixels cut from the end of corner row `row` (0 = the edge) */
{
    int32_t dy = r - row, dx = 0;
    if (row >= r)
        return 0;
    while ((dx + 1) * (dx + 1) + dy * dy <= r * r)
        dx++;
    return r - dx;
}
static void gfx_rrect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t j;
    if (r * 2 > h)
        r = h / 2;
    if (r * 2 > w)
        r = w / 2;
    for (j = 0; j < h; j++) {
        int32_t k = j < r ? gfx_inset(r, j) : j >= h - r ? gfx_inset(r, h - 1 - j) : 0;
        gfx_rect(x + k, y + j, w - 2 * k, 1, c);
    }
}
static void gfx_rframe(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t j;
    if (r * 2 > h)
        r = h / 2;
    for (j = 0; j < h; j++) {
        int32_t k = j < r ? gfx_inset(r, j) : j >= h - r ? gfx_inset(r, h - 1 - j) : 0;
        if (j == 0 || j == h - 1) {
            gfx_rect(x + k, y + j, w - 2 * k, 1, c);
            continue;
        }
        {   /* the sides, with the steps of the corner between this row and the next nearer the edge */
            int32_t kn = j < r ? gfx_inset(r, j - 1) : j >= h - r ? gfx_inset(r, h - j) : 0;
            int32_t len = kn > k ? kn - k : 1;
            gfx_rect(x + k, y + j, len, 1, c);
            gfx_rect(x + w - k - len, y + j, len, 1, c);
        }
    }
}

static void gfx_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int32_t dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy;
    for (;;) {
        gfx_px(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        {
            int32_t e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
        }
    }
}
static void gfx_line2(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* 2 px */
{
    gfx_line(x0, y0, x1, y1, c);
    if ((x1 > x0 ? x1 - x0 : x0 - x1) >= (y1 > y0 ? y1 - y0 : y0 - y1))
        gfx_line(x0, y0 + 1, x1, y1 + 1, c);
    else
        gfx_line(x0 + 1, y0, x1 + 1, y1, c);
}

/* the corner triangles: legs of n pixels at the screen corner (cx, cy), pointing into the screen (dx, dy = +-1) */
static void gfx_corner_tri(int32_t cx, int32_t cy, int32_t dx, int32_t dy, int32_t n, uint16_t c)
{
    int32_t j;
    for (j = 0; j < n; j++) {
        int32_t len = n - j, y = cy + dy * j;
        gfx_rect(dx > 0 ? cx : cx - len + 1, y, len, 1, c);
    }
}

/* ------------------------------------------------------------------- text --- */
static inline uint32_t gfx_bits(const uint8_t *p, uint32_t index, uint32_t n)
{
    const uint8_t *b = p + (index >> 3);
    const uint64_t w = ((uint64_t)b[0] << 32) | ((uint32_t)b[1] << 24) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 8) | b[4];
    return (uint32_t)(w >> (40 - (index & 7) - n)) & (uint32_t)((1ULL << n) - 1);
}
static inline int32_t gfx_sbits(const uint8_t *p, uint32_t index, uint32_t n)
{
    const uint32_t v = gfx_bits(p, index, n);
    return (v & (1u << (n - 1))) ? (int32_t)v - (1 << n) : (int32_t)v;
}
static const uint8_t *gfx_glyph(const ILI9341_t3_font_t *f, uint8_t c)
{
    uint32_t i;
    const uint8_t *d;
    if (c >= f->index1_first && c <= f->index1_last)
        i = c - f->index1_first;
    else if (c >= f->index2_first && c <= f->index2_last)
        i = c - f->index2_first + f->index1_last - f->index1_first + 1;
    else
        return 0;
    d = f->data + gfx_bits(f->index, i * f->bits_index, f->bits_index);
    return gfx_bits(d, 0, 3) == 0 ? d : 0;
}

static int32_t gfx_text_w(const char *s, const ILI9341_t3_font_t *f)
{
    const uint32_t at = 3 + f->bits_width + f->bits_height + f->bits_xoffset + f->bits_yoffset;
    int32_t w = 0;
    for (; *s; s++) {
        const uint8_t *g = gfx_glyph(f, (uint8_t)*s);
        if (g)
            w += gfx_bits(g, at, f->bits_delta);
        else if (*s == ' ')
            w += f->cap_height / 3 + 1;
    }
    return w;
}

/* text from x (left edge), its cap top at y; returns the x after it */
static int32_t gfx_draw_text(const char *s, int32_t x, int32_t y, const ILI9341_t3_font_t *f, uint16_t colour)
{
    int32_t cx = x;
    for (; *s; s++) {
        const uint8_t *g = gfx_glyph(f, (uint8_t)*s);
        uint32_t bit = 3, width, height, delta;
        int32_t xoffset, yoffset, ox, row, lines;
        if (!g) {
            if (*s == ' ')
                cx += f->cap_height / 3 + 1;
            continue;
        }
        width = gfx_bits(g, bit, f->bits_width);
        bit += f->bits_width;
        height = gfx_bits(g, bit, f->bits_height);
        bit += f->bits_height;
        xoffset = gfx_sbits(g, bit, f->bits_xoffset);
        bit += f->bits_xoffset;
        yoffset = gfx_sbits(g, bit, f->bits_yoffset);
        bit += f->bits_yoffset;
        delta = gfx_bits(g, bit, f->bits_delta);
        bit += f->bits_delta;
        ox = cx + xoffset;
        if (ox < 0 || ox + (int32_t)width > SCR_W) {
            cx += delta;
            continue;
        }
        row = y + f->cap_height - (int32_t)height - yoffset;
        for (lines = (int32_t)height; lines > 0;) {
            uint32_t n = 1, px;
            if (gfx_bits(g, bit++, 1)) {
                n = gfx_bits(g, bit, 3) + 2;
                bit += 3;
            }
            for (px = 0; px < width;) {
                const uint32_t xs = width - px < 32u ? width - px : 32u;
                const uint32_t bits = gfx_bits(g, bit, xs);
                bit += xs;
                if (bits) {
                    uint32_t r, k;
                    for (r = 0; r < n; r++) {
                        const int32_t yy = row + (int32_t)r;
                        uint16_t *p;
                        if (yy < 0 || yy >= SCR_H)
                            continue;
                        p = g_fb + yy * SCR_W + ox + px;
                        for (k = 0; k < xs; k++)
                            if (bits & (1u << (xs - 1 - k)))
                                p[k] = colour;
                    }
                }
                px += xs;
            }
            row += (int32_t)n;
            lines -= (int32_t)n;
        }
        cx += delta;
    }
    return cx;
}

/* text aligned on x (left edge, centre or right edge), cap top at y; returns its width */
static int32_t gfx_text(const char *s, int32_t x, int32_t y, const ILI9341_t3_font_t *f, uint16_t c, uint32_t al)
{
    int32_t w = gfx_text_w(s, f);
    if (al == AL_CENTRE)
        x -= w / 2;
    else if (al == AL_RIGHT)
        x -= w;
    gfx_draw_text(s, x, y, f, c);
    return w;
}

/* letter-spaced text */
static int32_t gfx_spaced_w(const char *s, const ILI9341_t3_font_t *f, int32_t sp)
{
    int32_t n = (int32_t)str_len(s);
    return gfx_text_w(s, f) + (n > 1 ? sp * (n - 1) : 0);
}
static int32_t gfx_spaced(const char *s, int32_t x, int32_t y, const ILI9341_t3_font_t *f, uint16_t c, int32_t sp,
                          uint32_t al)
{
    char one[2] = {0, 0};
    int32_t w = gfx_spaced_w(s, f, sp);
    if (al == AL_CENTRE)
        x -= w / 2;
    else if (al == AL_RIGHT)
        x -= w;
    for (; *s; s++) {
        one[0] = *s;
        x = gfx_draw_text(one, x, y, f, c) + sp;
    }
    return w;
}

/* the widest of fonts (largest first) that fits s in w pixels */
static const ILI9341_t3_font_t *gfx_fit(const char *s, int32_t w, const ILI9341_t3_font_t *const *fonts, uint32_t n)
{
    uint32_t i;
    for (i = 0; i + 1 < n; i++)
        if (gfx_text_w(s, fonts[i]) <= w)
            break;
    return fonts[i];
}

/* a status chip: bold text on a filled rounded rect, 11 px high; returns its width */
static int32_t gfx_chip(int32_t x, int32_t y, const char *s, uint16_t fg, uint16_t bg)
{
    int32_t w = gfx_text_w(s, &Arial_8_Bold) + 6;
    gfx_rrect(x, y, w, 11, 2, bg);
    gfx_draw_text(s, x + 3, y + 2, &Arial_8_Bold, fg);
    return w;
}

/* the graphic panel: a rounded panel with an edge */
static void gfx_panel(int32_t x, int32_t y, int32_t w, int32_t h)
{
    gfx_rrect(x, y, w, h, 5, UI_PANEL);
    gfx_rframe(x, y, w, h, 5, UI_EDGE);
}

/* a colour between a (0) and b (256) */
static uint16_t gfx_mix(uint16_t a, uint16_t b, uint32_t t)
{
    uint32_t r = ((a >> 11) * (256u - t) + (b >> 11) * t) >> 8;
    uint32_t g = (((a >> 5) & 63u) * (256u - t) + ((b >> 5) & 63u) * t) >> 8;
    uint32_t bl = ((a & 31u) * (256u - t) + (b & 31u) * t) >> 8;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
