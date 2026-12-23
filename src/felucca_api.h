/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: what main.cpp calls of the Felucca core and Momentum's UI (felucca_core.c). */
#ifndef FELUCCA_API_H
#define FELUCCA_API_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void fel_boot(void);
uint32_t fel_fs(void);
void fel_ms_set(uint32_t ms);
void fel_test_play(void);
void fel_render(int32_t *out, uint32_t n, uint32_t budget);
void fel_ui_init(void);
void fel_ui_poll(uint32_t buttons);
void fel_ui_enc(uint32_t e, int32_t delta);
void fel_ui_push(uint32_t e, uint32_t held);
void fel_ui_frame(uint16_t *fb);
void fel_ui_leds(uint8_t *r, uint8_t *g);
void fel_midi_in(uint32_t pkt, uint32_t source);
uint32_t fel_midi_out(void);
uint32_t fel_cpu_pct(void);
#ifdef __cplusplus
}
#endif
#endif
