/*
 * frank-arcade — Capcom's CPS boards: what their files share.
 *
 * The picture is made by two custom chips, the CPS-A (three layers of tiles
 * and the objects, all read from the graphics RAM) and the CPS-B (their order,
 * the palette). CPS-2 has the same two, with objects of its own.
 *
 * After MAME's cps1.cpp, cps1_v.cpp and cps2.cpp (Paul Leaman, Razoola and
 * others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <string.h>

#include "machines/machine.h"

#define CPS_W 384
#define CPS_H 224
#define CPS_PIXELS 512u        /* a line's, at 8 MHz */
#define CPS_BLANK 38u          /* lines from the vertical blank's start to the picture */

/* CPS-A's registers, words */
enum { A_OBJ, A_SCR1, A_SCR2, A_SCR3, A_OTHER, A_PAL, A_X1, A_Y1, A_X2, A_Y2, A_X3, A_Y3, A_STARS, A_ROWS = 0x10, A_VIDEO };
/* CPS-B's: every CPS-1 game has them elsewhere (CPS1_GAME: its header) */
#ifdef CPS2
enum { B_MUL1, B_MUL2, B_MUL_LO, B_MUL_HI, B_LAYERS = 0x26 / 2, B_PAL = 0x30 / 2 };
#define B_FRONTS {0x28 / 2, 0x2a / 2, 0x2c / 2, 0x2e / 2}
#define LAYER_ON {0x02, 0x04, 0x08}
#include CPS2_GAME
#else
enum { B_NONE = 0x40 };        /* a register the game does not have: from here on */
#include CPS1_GAME
#endif
/* CPS-2's object registers at 400000 */
enum { O_BASE, O_UNK1, O_PRI, O_UNK2, O_X, O_Y };

#ifdef CPS2
#define CPS_OBJ_WORDS 0x1000u
#define CPS_SEGS 6
#else
#define CPS_OBJ_WORDS 0x400u
#define CPS_SEGS 1
#endif
#define GFXRAM_SIZE 0x30000u

typedef struct {
    uint16_t a[32], b[32];
    uint16_t o[6];             /* CPS-2 */
    uint16_t obj_pri;          /* O_PRI as of the objects' latching */
    uint16_t pal[0xc00];       /* RGB444 */
    uint8_t obj[CPS_OBJ_WORDS * 2];   /* the objects of the picture under way, as the RAM has them */
} cps_video_t;
extern cps_video_t cps_v;
extern uint8_t *cps_gfxram;

void cps_video_init(uint8_t *fast, uint32_t n);   /* its share of machine_fast */
uint32_t cps_video_bytes(void);
void cps_video_reset(void);
void cps_a_write(unsigned r, uint16_t v);
void cps_objects(const uint8_t *from);     /* the vertical blank's start: they are latched */
/* the picture, handed to core 1: all rows up to y (of 0..224) as the registers are now, */
void cps_rows(int y);
void cps_show(void);                       /* the rest of it, and off it goes */
bool cps_work(uint32_t beam);
#ifdef STARS_ON
bool cps_stars_init(void);
#endif
void cps_video_loaded(void);               /* cps_v is another state's */
void cps_video_wake(void);                 /* its memory was another's meanwhile (core 1 out of it) */
void cps_video_stat(uint32_t frames);

/* ---- the graphics, in flash: 4 bits a pixel, a row's first in the low ones ---- */
extern const uint8_t *cps_gfx;
extern uint32_t *cps_blank;                /* a bit for 64 bytes: nothing to draw there */
extern const uint32_t cps_gfx_size;
#ifdef CPS2
/* where the objects' 16x16, the layers' pieces and more of the objects' are; 0xffff: nothing there */
extern const uint16_t *cps2_cells, *cps2_fours, *cps2_more;
extern uint32_t cps2_fours_at, cps2_more_at;      /* the first of them, in 64 bytes */
#ifdef LAYER_CELLS
/* Cells of which one plane says nothing new (it is all one, or another one again): the other three's bytes, 96, and how to
 * make it. In a map their numbers go down from 0xfffe to `small_from`; a place from SMALL on is one of them */
#define SMALL 0x100000u
extern const uint8_t *cps2_small, *cps2_small_how;
extern uint32_t cps2_small_from[3], cps2_small_at[3];
#endif
#endif
extern const machine_store_t cps_store;
bool cps_gfx_init(int set);
