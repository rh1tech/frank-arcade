// license:BSD-3-Clause
// copyright-holders:Alex Pasadyn,Zsolt Vasvari
/*
 * TMS34010: Texas Instruments' graphics CPU, from MAME's tms34010 (Alex
 * Pasadyn, Zsolt Vasvari, parts by Aaron Giles) as plain C: one CPU, its
 * memory reached straight where the machine says so.
 * Changes for frank-arcade: (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 *
 * Addresses are in bits, as the CPU's own.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { int16_t x, y; } tms_xy_t;

typedef struct {
    union { int32_t reg; tms_xy_t xy; } regs[31];   /* A0-A14, SP, B14-B0 */
    uint32_t pc, st;
    int icount;
    uint32_t convsp, convdp;
    int32_t gfxcycles;
    uint8_t pixelshift, executing;
    uint16_t io[32];
    /* not state: set from io[] and by the machine */
    uint8_t *ram;                /* RAM_BASE..RAM_BASE+RAM_BITS */
    const uint8_t *rom;          /* the 1 MB at ff800000 (mirrored) */
    void (*pixel_write)(uint32_t offset, uint32_t data);
    uint32_t (*pixel_read)(uint32_t offset);
    uint32_t (*raster_op)(uint32_t newpix, uint32_t oldpix);
    uint32_t (*pixel_op)(uint32_t dst, uint32_t mask, uint32_t src);
    uint32_t pixel_op_timing;
} tms34010_t;

extern tms34010_t tms;

#define TMS_RAM_BASE 0x01000000u
#define TMS_RAM_BITS 0x00400000u          /* 512 KB */
#define TMS_ROM_BASE 0xff800000u

#define TMS_STATE_BYTES offsetof(tms34010_t, ram)

/* the machine's: 16-bit accesses outside RAM, ROM and the CPU's registers */
uint32_t tms_bus_read(uint32_t bit_addr);
void tms_bus_write(uint32_t bit_addr, uint32_t data);
bool tms_bus_fill(uint32_t a, uint32_t v, uint32_t n, uint32_t bits);
/* writes to the 64 bits from here cost 100 cycles more a word (0: none) */
extern uint32_t tms_slow_words;
/* the row registers of the video RAM */
void tms_to_shiftreg(uint32_t bit_addr);
void tms_from_shiftreg(uint32_t bit_addr);

/* the 1 KB pages of RAM that are in SRAM, up to TMS_KEEP; ram_out: T.ram whole again (a state is taken) */
#define TMS_KEEP 7
#define TMS_ROM_TOP 4096u                  /* and this much of the program, from TMS_ROM_AT on */
#ifndef TMS_ROM_AT
#define TMS_ROM_AT 0u
#endif
void tms_keep(const uint16_t *no, int n);  /* after ram and rom are set */
void tms_ram_in(void);
void tms_ram_out(void);

void tms_reset(void);                      /* after ram and rom are set */
void tms_restored(void);                   /* after a state is loaded */
int tms_run(int cycles);                   /* cycles really spent (at least `cycles`, unless cut) */
/* a waiting CPU is not run slice by slice: before its state is looked at (or its inputs change).
 * The cycles it ran over */
int tms_catch_up(void);
void tms_irq(int line, bool on);           /* the external interrupts: 0, 1 */
void tms_scanline(int line);               /* VCOUNT, the display interrupt, the display address */

/* where the screen's line comes from, once tms_scanline has run for it */
typedef struct { bool enabled; uint16_t row, col, heblnk, hsblnk, veblnk, vsblnk, vtotal; } tms_display_t;
void tms_display(tms_display_t *d);

enum {
    REG_HESYNC, REG_HEBLNK, REG_HSBLNK, REG_HTOTAL, REG_VESYNC, REG_VEBLNK, REG_VSBLNK, REG_VTOTAL,
    REG_DPYCTL, REG_DPYSTRT, REG_DPYINT, REG_CONTROL, REG_HSTDATA, REG_HSTADRL, REG_HSTADRH, REG_HSTCTLL,
    REG_HSTCTLH, REG_INTENB, REG_INTPEND, REG_CONVSP, REG_CONVDP, REG_PSIZE, REG_PMASK, REG_UNK23,
    REG_UNK24, REG_UNK25, REG_UNK26, REG_DPYTAP, REG_HCOUNT, REG_VCOUNT, REG_DPYADR, REG_REFCNT
};
