/*
 * frank-arcade — Strider on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "strider"
#define GAME_TITLE "Strider"
#define GAME_MAKER "Capcom, 1989"
#define GAME_HARDWARE "CPS-1: 68000 10 MHz, Z80, YM2151, MSM6295"
#define GAME_ACCENT {0x20, 0x80, 0xc0}
#define GAME_PLAYERS 2
#define GAME_SETS 1
#define GAME_DIPS 10
#define GAME_BUTTONS 3
#define GAME_BUTTON {"Attack", "Jump", "Unused"}

#define M68K_HZ 10000000u
#define MAIN_SIZE 0x100000u
#define GFX_SIZE 0x400000u

/* the CPS-B registers (MAME's CPS_B_01) */
enum {
    B_MUL1 = 0, B_MUL2 = 0, B_MUL_LO = B_NONE, B_MUL_HI,
    B_LAYERS = 0x26 / 2, B_PAL = 0x30 / 2,
};
#define B_FRONTS {0x28 / 2, 0x2a / 2, 0x2c / 2, 0x2e / 2}
#define LAYER_ON {0x02, 0x04, 0x08}
#define STARS_ON {0x30, 0x30}

/* PAL ST24M1: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) >= 0x7000 && (n) <= 0x7fff ? (0x8000 + ((n) & 0x7fff)) : GFX_NONE)
#define GAME_TILE16(n) ((n) >= 0x4000 && (n) <= 0x7fff ? (n) : GFX_NONE)
#define GAME_TILE32(n) ((n) <= 0x7fff ? (0x8000 + ((n) & 0x7fff)) : GFX_NONE)
#define GAME_CELL(n) ((n) <= 0x4fff ? (n) : GFX_NONE)
