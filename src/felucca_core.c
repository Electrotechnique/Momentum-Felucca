/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: Felucca's firmware (engines, voices, modulation, effects, sequencer, songs, presets, projects) as
 * one compilation unit, with the FM-1's hardware layer replaced by Momentum's, and Momentum's own user interface
 * (ui/) on top. Felucca's sources in felucca/ are as they are upstream; the FM-1's panel and screen code compiles
 * but never runs (every function is static: what nothing calls is left out of the build). The include order follows
 * Felucca's browser build (web/emu/felucca_web.c), which runs the firmware the same way.
 *
 * Felucca: Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments, GPL-3.0-only (felucca/, see
 * LICENSING.md for its parts' licences). Momentum-Felucca: Copyright (C) 2026 ElectroTechnique, GPL-3.0-only. */
#include <stdint.h>
#include <string.h>

/* Felucca's FM-1 UI code is compiled for its logic only: much of it is never called here */
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"

/* ---------------------------------------------------- build options --- */
#define FELUCCA_FLASH 1          /* storage.c: projects, user presets, settings, the autosave (port/port_flash.h: SD) */
#define FELUCCA_OTA 0
#define FELUCCA_CDC 0
#define FELUCCA_UAC 0            /* USB audio: the Teensy Audio library's (main.cpp) */
#define FELUCCA_UART 0           /* TRS MIDI: Momentum's own parser feeds the ring (port/port_midi.h) */
#define FELUCCA_CPU2 0
#define FELUCCA_ADPCM 0
#define FELUCCA_MOMENTUM 1
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "v1.8.6"
#endif

#ifdef FELUCCA_HOST
#define __attribute__(x)
#endif

/* Felucca's own small libc (felucca-bsp, MPL-2.0): its string helpers; memset / memcpy / memcmp stay the toolchain's */
#define memset felucca_memset
#define memcpy felucca_memcpy
#define memcmp felucca_memcmp
#include "felucca_tables.h"
#include "felucca/bsp/chip/libc.c"
#undef memset
#undef memcpy
#undef memcmp

#include "port/port_hw.h"        /* fm1_in, the clock, IRQ masking, user sample slots: what the FM-1's HAL gave */

/* ----------------------------------------------------------- sound --- */
#include "felucca/src/core.h"
#include "felucca/src/engines.c"
#include "felucca/src/params.c"
#include "felucca/src/mod.c"
#include "felucca/src/voice.c"
#include "felucca/src/slicer.c"
#include "felucca/src/fx.c"

/* ------------------------------------------------- MIDI, sequencer --- */
#include "port/port_midi.h"      /* the MIDI rings and USB state usb.c kept */
#include "felucca/src/song_chain.c"
#include "felucca/src/seq.c"
#include "port/port_audio.h"     /* what audio.c needs of the I2S */
#include "felucca/src/audio.c"

/* ---------------------------------------- the FM-1's UI (logic only) --- */
#include "port/port_panel.h"     /* the FM-1's keys, buttons, LEDs and screen: nothing behind them */
#include "felucca/src/gfx.c"
#include "felucca/src/panel.c"
#include "felucca/src/ui.c"
#include "felucca/src/menu_items.c"
#include "felucca/src/icons.c"
#include "felucca/src/ui_graph.c"
#include "felucca/src/ui_draw.c"
#include "felucca/src/ui_menu.c"
#include "felucca/src/ui_input.c"
#include "felucca/src/ui_layer.c"

/* ------------------------------------------------------- storage --- */
#include "port/port_flash.h"     /* st_read / st_erase / st_prog: a NOR image in a file on the SD card */
#include "felucca/src/storage.c"
#include "felucca/src/upreset.c"
#include "felucca/src/project.c"

/* ------------------------------------------------------ main.c --- */
#include "port/port_main.h"      /* main.c's calls into the FM-1's HAL */
#include "felucca/src/master.c"
#include "felucca/src/main.c"
#include "port/port_main_end.h"

/* --------------------------------------------- Momentum: API and UI --- */
#include "port/port_api.c"
