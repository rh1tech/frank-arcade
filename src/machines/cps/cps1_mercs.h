/*
 * frank-arcade — Mercs on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "mercs"
#define GAME_TITLE "Mercs"
#define GAME_MAKER "Capcom, 1990"
#define GAME_HARDWARE "CPS-1: 68000 10 MHz, Z80, YM2151, MSM6295"
#define GAME_ACCENT {0x70, 0x90, 0x30}
#define GAME_PLAYERS 3
#define GAME_SETS 1
#define GAME_DIPS 8
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Attack", "Mega Crash"}
#define GAME_UPRIGHT 1              /* the monitor stands on its side */

#define M68K_HZ 10000000u
#define MAIN_SIZE 0x100000u
#define GFX_SIZE 0x300000u

/* the CPS-B registers (MAME's CPS_B_12) */
enum {
    B_MUL1 = 0, B_MUL2 = 0, B_MUL_LO = B_NONE, B_MUL_HI,
    B_LAYERS = 0x2c / 2, B_PAL = 0x22 / 2,
};
#define B_FRONTS {0x2a / 2, 0x28 / 2, 0x26 / 2, 0x24 / 2}
#define LAYER_ON {0x02, 0x04, 0x08}
#define B_ID (0x20 / 2)              /* reads as */
#define B_ID_IS 0x0402
#define B_IN2 (0x36 / 2)             /* players 3 and 4 */

/* PAL O224B: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) <= 0xbff ? (n) : GFX_NONE)
#define GAME_TILE16(n) ((n) >= 0xc00 && (n) <= 0x3bff ? (n) : (n) >= 0xa800 && (n) <= 0xb7ff ? (0x8000 + ((n) & 0x3fff)) : GFX_NONE)
#define GAME_TILE32(n) ((n) >= 0x3c00 && (n) <= 0x4bff ? (n) : (n) >= 0xb800 && (n) <= 0xbfff ? (0x8000 + ((n) & 0x3fff)) : GFX_NONE)
#define GAME_CELL(n) ((n) >= 0x4c00 && (n) <= 0x7fff ? (n) : (n) >= 0x8000 && (n) <= 0xa7ff ? (0x8000 + ((n) & 0x3fff)) : GFX_NONE)
