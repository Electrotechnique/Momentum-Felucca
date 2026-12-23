/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca host test: boots the core as the synth does, plays the power-on project for SECS seconds and
 * writes the master output to a WAV:  render_test OUT.wav [SECS] */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include "felucca_api.h"

static void put32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void put16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

int main(int argc, char **argv)
{
    uint32_t secs = argc > 2 ? (uint32_t)atoi(argv[2]) : 8u, fs, frames, i, k, ms = 0;
    int32_t buf[2 * 64];
    double peak = 0, sum = 0;
    FILE *f;
    if (argc < 2) {
        fprintf(stderr, "render_test OUT.wav [SECS]\n");
        return 2;
    }
    fel_boot();
    fs = fel_fs();
    fel_test_play();
    frames = secs * fs / 64u;
    f = fopen(argv[1], "wb");
    fwrite("RIFF", 1, 4, f); put32(f, 36 + frames * 64u * 4u); fwrite("WAVEfmt ", 1, 8, f); put32(f, 16);
    put16(f, 1); put16(f, 2); put32(f, fs); put32(f, fs * 4u); put16(f, 4); put16(f, 16);
    fwrite("data", 1, 4, f); put32(f, frames * 64u * 4u);
    for (i = 0; i < frames; i++) {
        fel_render(buf, 64, 0);
        for (k = 0; k < 128; k++) {
            int32_t v = buf[k] >> 8;                      /* 24-bit -> 16-bit */
            int16_t s = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            fwrite(&s, 2, 1, f);
            if (abs(s) > peak)
                peak = abs(s);
            sum += (double)s * s;
        }
        ms = (uint32_t)((uint64_t)(i + 1) * 64u * 1000u / fs);
        fel_ms_set(ms);
    }
    fclose(f);
    printf("%s: %u s, peak %.0f, rms %.0f\n", argv[1], secs, peak, sqrt(sum / (frames * 128.0)));
    return 0;
}
