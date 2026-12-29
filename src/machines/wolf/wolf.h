/*
 * frank-arcade — Midway's Wolf Unit (Mortal Kombat 3, 1995) and the T-Unit
 * before it (TUNIT: Mortal Kombat II, 1993), after MAME's midwunit.cpp,
 * midwunit_m.cpp, midtunit.cpp, midtunit_m.cpp, midtunit_v.cpp and midwayic.cpp
 * (Alex Pasadyn, Zsolt Vasvari, Ernesto Corvi, Kurt Mahan, Aaron Giles;
 * BSD-3-Clause). A game is a header (WOLF_GAME) and a file of its own.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "machines/machine.h"
#include WOLF_GAME

#ifdef SOUND_ADPCM
enum { R_MAIN, R_GFX, R_SND, R_OKI, R_COUNT };
#else
enum { R_MAIN, R_GFX, R_DCS, R_COUNT };
#endif
extern const rom_region_t wolf_regions[R_COUNT];
extern const rom_set_t wolf_sets[];
#define WOLF_SETS 1
extern const machine_dip_t wolf_dips[];
#ifndef GAME_DSW
#define GAME_DSW 0xffffu
#endif

/* the picture: 400 x 254 of a 506 x 289 frame, 8 MHz pixels */
#define WOLF_W 400
#define WOLF_H 254
#ifdef TUNIT
#define WOLF_X0 100
#else
#define WOLF_X0 101
#endif
#define WOLF_Y0 20
#define WOLF_LINES 289
/* a line is 506 pixels, 6.25 CPU cycles to 8 pixels: in sixteenths of a cycle */
#define LINE16 6325

#define VRAM_WORDS 0x40000u      /* 512 across: palette << 8 | pixel */

/* ---- wolf_blit.c: the DMA chip ---- */

enum {
    DMA_LRSKIP, DMA_COMMAND, DMA_OFFSETLO, DMA_OFFSETHI, DMA_XSTART, DMA_YSTART, DMA_WIDTH, DMA_HEIGHT,
    DMA_PALETTE, DMA_COLOR, DMA_SCALE_X, DMA_SCALE_Y, DMA_TOPCLIP, DMA_BOTCLIP, DMA_UNKNOWN_E, DMA_CONFIG,
    DMA_LEFTCLIP, DMA_RIGHTCLIP, DMA_REGS
};

typedef struct {
    uint32_t offset;                 /* the source, in bits */
    uint16_t palette, color, command;
    int16_t xpos, ypos, width, height;
    int16_t topclip, botclip, leftclip, rightclip;
    uint16_t startskip, endskip, xstep, ystep;
} wolf_blit_t;

void wolf_blit(const wolf_blit_t *b, uint16_t *vram);

/* the graphics ROM, `n` bytes from byte `at` (n < 1100) */
const uint8_t *wolf_gfx(uint32_t at, uint32_t n);

#ifdef WOLF_STATS
typedef struct {
    uint32_t blits, pixels, rows, src_bytes, vram_rd, vram_wr, gfx_rd, dma_cycles, instr, skipped;
    uint32_t mode[16], bpp[8], scaled, clipped;
} wolf_stats_t;
extern wolf_stats_t wolf_stats;
#define STAT(x) (wolf_stats.x)
#else
#define STAT(x) ((void)0)
#endif

/* ---- the sound board (src/cores/dcs) ---- */
