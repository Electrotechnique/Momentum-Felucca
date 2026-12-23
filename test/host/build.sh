#!/bin/sh
# Host builds: render_test (audio to WAV) and ui_shot (screens to PPM). Run from test/host.
set -e
LIB=../../.pio/libdeps/teensymm/ILI9341_t3n/src
mkdir -p out
CF="-std=gnu99 -O2 -DFELUCCA_HOST -I../../gen -I../../src -I$LIB"
FONTS="$LIB/ili9341_t3n_font_Arial.c $LIB/ili9341_t3n_font_ArialBold.c"
gcc $CF -o out/render_test.exe ../../src/felucca_core.c host_port.c render_test.c $FONTS -lm
gcc $CF -o out/ui_shot.exe ../../src/felucca_core.c host_port.c ui_shot.c $FONTS -lm
