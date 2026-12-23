/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: main.c's calls into the FM-1's HAL, as Felucca's browser build stubs them (web/emu/felucca_web.c).
 * Only main.c's felucca_init and the boot steps are used (port_api.c fel_boot); its main loop never runs. */
typedef struct { uint32_t magic, count, vec, pc, emu, dbg, rets; } fm1_crash_t;
#define FM1_CRASH_MAGIC 0x43525348u
static fm1_crash_t fm1_crash;
static struct { uint8_t p3_rst, wdt_con; uint32_t rst_src; } fm1_boot;
enum { FM1_ADC_BATT = 3, FM1_ADC_MASTER = 4 };
static volatile int32_t port_master = 820;   /* Momentum's VOL buttons (ui/mui.c): the FM-1's MASTER knob, 0..1023 */
static int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? port_master : 620; }
static void fm1_adc_init(void) {}
static void fm1_timer5_ack(void) {}
static void fm1_timer5_start(void (*isr)(void), uint32_t prio) { (void)isr; (void)prio; }
static void isr_timer5(void) {}
static void fm1_reboot(void) {}
static void fm1_enter_uboot(void) {}
static void fm1_guard_lock_top(void) {}
static void fm1_irq_enable_all(void) {}
static void fm1_irq_init(void) {}
static void fm1_time_init(void) {}
static void fm1_reset_reason(void) {}
static void fm1_wdt_arm(uint32_t v) { (void)v; }
static void fm1_mailbox_clear(void) {}
static void fm1_guard_enable(uint32_t m) { (void)m; }
enum { FM1_GUARD_STACK = 1, FM1_GUARD_WRITE = 2, FM1_GUARD_BUS = 4, FM1_GUARD_PC = 8 };
#define usb_poll() ((void)0)
#define usb_start() ((void)0)
#define usb_retry(ms) ((void)(ms))
#define usb_detach() ((void)0)
/* main.c's main() is the FM-1's reset entry (RAM set-up, then its main loop): renamed, never called. Its section
 * symbols as the FM-1's linker script gave them: empty here */
/* main.c's global entry points (the FM-1's reset entry, its interrupts) are never called here: static, so they and
 * the FM-1's main loop and screen code only they reach are left out of the build */
#define fm1_cstart static fm1_cstart_unused
#define fm1_timer5_irq static fm1_timer5_irq_unused
#define fm1_spi1_irq static fm1_spi1_irq_unused
static uint32_t _data_start[1], _data_end[1], _data_load[1], _bss_start[1], _bss_end[1];
static uint32_t _pool_start[1], _pool_end[1], _rt_start[1], _rt_end[1], _rt_load[1];
