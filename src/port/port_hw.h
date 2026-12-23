/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: what Felucca's firmware expected of the FM-1's hardware layer (felucca-bsp), on Momentum.
 * Included by felucca_core.c before the core. The functions named port_* are Momentum's (main.cpp, or the host test). */
#ifndef PORT_HW_H
#define PORT_HW_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
uint32_t port_cycles(void);                /* a free-running count at FM1_TICKS_PER_US per microsecond */
uint32_t port_irq_save(void);              /* the audio update held off (and returns what to give irq_restore) */
void port_irq_restore(uint32_t f);
#ifdef __cplusplus
}
#endif

/* The FM-1's panel as the core reads it: seq.c keyboard_block plays fm1_in.notes (one bit a key, 0 = the lowest).
 * Momentum has no keys: its keyboard mode sends notes through the MIDI ring instead, so this stays 0. */
static struct { volatile uint32_t notes, buttons; } fm1_in;

static void fm1_delay_ms(uint32_t ms) { (void)ms; }

/* TIMER4 on the FM-1 counted 24 MHz; here the CPU's cycle counter (600 MHz) */
#ifndef FM1_TICKS_PER_US
#define FM1_TICKS_PER_US 600u
#endif
static uint32_t fm1_ticks(void) { return port_cycles(); }

/* IRQ masking: on Momentum only the audio update shares the core's state with the main loop */
static uint32_t irq_save(void) { return port_irq_save(); }
static void irq_restore(uint32_t f) { port_irq_restore(f); }
static void fm1_irq_off(void) { (void)port_irq_save(); }
static void fm1_irq_on(void) { port_irq_restore(1); }

/* The SAMPLE / GRAIN / SLICE user sample slots (eng_sample.c): on the FM-1 3 x 80 KiB of flash read in place. Here a
 * slot is a buffer in RAM (port_api.c); an empty one reads as erased flash, so the engines see no sample there. */
#define PORT_USER_SLOT_SIZE 0x14000u
static const uint8_t *port_user_slot[3];
#define SMP_USER_XIP(k) (port_user_slot[(k) % 3u])

#endif
