/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca host tool: runs the core and Momentum's UI on the PC and saves the screen as PPM images, for
 * layout checks without the synth. Commands (argv, in order):
 *   tN   tap button N (1..8 B1..B8, 9 VOL UP, 10 VOL DOWN)     hN  hold button N (600 ms)
 *   cA,B both buttons together (a combo)                       eE:D  encoder E (0 TL 1 TR 2 BL 3 BR) by D counts
 *   pE   push encoder E                                        PE   hold-push encoder E
 *   wMS  run MS milliseconds (audio and frames)                play  the test phrases, then PLAY
 *   shot:FILE.ppm  the screen to FILE.ppm */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "felucca_api.h"

static uint16_t fb[320 * 240];
static uint32_t ms;
static uint32_t buttons;

static void run(uint32_t dt)
{
    static int32_t buf[2 * 64];
    static double acc;
    uint32_t end = ms + dt;
    while (ms < end) {
        acc += 1.0;
        while (acc > 0) {                            /* 44.1 frames a ms */
            fel_render(buf, 64, 0);
            acc -= 64.0 / 44.1;
        }
        ms++;
        fel_ms_set(ms);
        fel_ui_poll(buttons);
        if (ms % 20u == 0u)
            fel_ui_frame(fb);
    }
}

static void shot(const char *name)
{
    FILE *f = fopen(name, "wb");
    uint32_t i;
    fel_ui_frame(fb);
    fprintf(f, "P6 320 240 255\n");
    for (i = 0; i < 320u * 240u; i++) {
        uint16_t c = fb[i];
        uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63),
                          (uint8_t)((c & 31) * 255 / 31)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    int i;
    fel_boot();
    fel_ui_init();
    run(100);
    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (a[0] == 't' || a[0] == 'h') {
            uint32_t b = (uint32_t)atoi(a + 1) - 1u;
            buttons |= 1u << b;
            run(a[0] == 't' ? 60 : 650);
            buttons &= ~(1u << b);
            run(60);
        } else if (a[0] == 'c') {
            uint32_t x = (uint32_t)atoi(a + 1) - 1u, y = (uint32_t)atoi(strchr(a, ',') + 1) - 1u;
            buttons |= 1u << x;
            run(20);
            buttons |= 1u << y;
            run(100);
            buttons = 0;
            run(60);
        } else if (a[0] == 'e') {
            uint32_t e = (uint32_t)atoi(a + 1);
            int32_t d = atoi(strchr(a, ':') + 1), k, s = d > 0 ? 1 : -1;
            for (k = 0; k < (d > 0 ? d : -d); k++) {
                fel_ui_enc(e, s);
                run(30);
            }
        } else if (!strcmp(a, "play")) {
            fel_test_play();
            run(200);
        } else if (a[0] == 'p' || a[0] == 'P') {
            fel_ui_push((uint32_t)atoi(a + 1), a[0] == 'P');
            run(60);
        } else if (a[0] == 'w') {
            run((uint32_t)atoi(a + 1));
        } else if (!strncmp(a, "shot:", 5)) {
            shot(a + 5);
        }
    }
    return 0;
}
