/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: what audio.c needs of the FM-1's I2S (bsp/boards/fm1/fm1_audio.h). On Momentum the Teensy Audio
 * library asks for the samples (main.cpp AudioFelucca -> port_api.c fel_render), so audio.c's ISR never runs: only
 * its audio_block (mix, scope, click) is used. */
#define FM1_AUDIO_HALF 1u
static uint8_t fm1_audio_pending(void) { return FM1_AUDIO_HALF; }
static void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static uint32_t fm1_audio_free_half(void) { return 0; }
static void fm1_audio_ack_half(void) {}
static void fm1_audio_init(int32_t *buf, uint32_t words, void (*isr)(void), uint32_t prio)
{ (void)buf; (void)words; (void)isr; (void)prio; }
static void fm1_audio_stop(void) {}
static void isr_alnk0(void) {}
/* audio.c's ISR (the FM-1's DMA half interrupt) is never called: static, so it and what only it uses are left out */
#define fm1_alnk0_irq static fm1_alnk0_irq_unused
