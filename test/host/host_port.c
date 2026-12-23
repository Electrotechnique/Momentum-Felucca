/* SPDX-License-Identifier: GPL-3.0-only
 * Momentum-Felucca host build: the port_* functions main.cpp gives on the synth, for the tests on the computer.
 * The NOR image is a file (test/host/out/NOR.BIN). */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

static uint32_t host_cyc;
uint32_t port_cycles(void) { return host_cyc += 600u; }
uint32_t port_irq_save(void) { return 0; }
void port_irq_restore(uint32_t f) { (void)f; }

static FILE *nor;
const char *host_nor_path = "NOR.BIN";
static int nor_open(void)
{
    if (nor)
        return 1;
    nor = fopen(host_nor_path, "r+b");
    if (!nor) {
        static uint8_t ff[4096];
        int i;
        nor = fopen(host_nor_path, "w+b");
        if (!nor)
            return 0;
        memset(ff, 0xFF, sizeof ff);
        for (i = 0; i < 256; i++)
            fwrite(ff, 1, sizeof ff, nor);
    }
    return 1;
}
int port_nor_ok(void) { return nor_open(); }
int port_nor_read(uint32_t off, void *dst, uint32_t n)
{
    if (!nor_open() || fseek(nor, (long)off, SEEK_SET) || fread(dst, 1, n, nor) != n)
        return -1;
    return 0;
}
int port_nor_erase(uint32_t off)
{
    static uint8_t ff[4096];
    memset(ff, 0xFF, sizeof ff);
    if (!nor_open() || fseek(nor, (long)off, SEEK_SET) || fwrite(ff, 1, sizeof ff, nor) != sizeof ff)
        return -8;
    fflush(nor);
    return 0;
}
int port_nor_prog(uint32_t off, const void *src, uint32_t n)
{
    uint8_t b[256];
    const uint8_t *s = src;
    while (n) {
        uint32_t k = n > sizeof b ? sizeof b : n, i;
        if (port_nor_read(off, b, k))
            return -8;
        for (i = 0; i < k; i++)
            b[i] &= s[i];
        if (fseek(nor, (long)off, SEEK_SET) || fwrite(b, 1, k, nor) != k)
            return -8;
        off += k;
        s += k;
        n -= k;
    }
    fflush(nor);
    return 0;
}
