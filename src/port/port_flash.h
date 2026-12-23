/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca: storage.c's flash hooks. The FM-1 kept its projects, user presets, settings and autosave in its
 * SPI NOR; here they live in 1 MiB of the MicroMod's QSPI program flash, just under the EEPROM emulation (main.cpp port_nor_*),
 * with NOR's rules (erase a 4 KiB sector to 0xFF, a write only clears bits), so storage.c runs unchanged. */
#ifdef __cplusplus
extern "C" {
#endif
int port_nor_read(uint32_t off, void *dst, uint32_t n);         /* 0 = done */
int port_nor_erase(uint32_t off);                               /* a 4 KiB sector */
int port_nor_prog(uint32_t off, const void *src, uint32_t n);
int port_nor_ok(void);                                          /* the area is free (the program has not grown into it) */
#ifdef __cplusplus
}
#endif
#define PORT_NOR_SIZE 0x100000u
static uint8_t flash_ok;
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    if (off >= PORT_NOR_SIZE || n > PORT_NOR_SIZE - off)
        return -1;
    return port_nor_read(off, dst, n);
}
static int st_erase(uint32_t off)
{
    if (off >= PORT_NOR_SIZE || 4096u > PORT_NOR_SIZE - off)
        return -8;
    return port_nor_erase(off & ~4095u);
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    if (off >= PORT_NOR_SIZE || n > PORT_NOR_SIZE - off)
        return -8;
    return port_nor_prog(off, src, n);
}
static uint32_t fl_jedec_ram(void) { return 0x856014u; }             /* the FM-1's part (project.c) */
static void fl_plain_window_init(void) {}
#define FL_FAR(fn) (fn)
