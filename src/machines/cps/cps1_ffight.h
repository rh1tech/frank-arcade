/*
 * frank-arcade — Final Fight on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "ffight"
#define GAME_TITLE "Final Fight"
#define GAME_MAKER "Capcom, 1989"
#define GAME_HARDWARE "CPS-1: 68000 10 MHz, Z80, YM2151, MSM6295"
#define GAME_ACCENT {0xe0, 0x60, 0x20}
#define GAME_PLAYERS 2
#define GAME_SETS 1
#define GAME_DIPS 11
#define GAME_BUTTONS 3
#define GAME_BUTTON {"Attack", "Jump", "Special"}

#define M68K_HZ 10000000u
#define MAIN_SIZE 0x100000u
#define GFX_SIZE 0x200000u

/* the CPS-B registers (MAME's CPS_B_04) */
enum {
    B_MUL1 = 0, B_MUL2 = 0, B_MUL_LO = B_NONE, B_MUL_HI,
    B_LAYERS = 0x2e / 2, B_PAL = 0x2a / 2,
};
#define B_FRONTS {0x26 / 2, 0x30 / 2, 0x28 / 2, 0x32 / 2}
#define LAYER_ON {0x02, 0x04, 0x08}
#define B_ID (0x20 / 2)              /* reads as */
#define B_ID_IS 0x0004

/* PAL S224B: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) >= 0x4400 && (n) <= 0x4bff ? (n) : GFX_NONE)
#define GAME_TILE16(n) ((n) >= 0x6000 && (n) <= 0x7fff ? (n) : GFX_NONE)
#define GAME_TILE32(n) ((n) >= 0x4c00 && (n) <= 0x5fff ? (n) : GFX_NONE)
#define GAME_CELL(n) ((n) <= 0x43ff ? (n) : GFX_NONE)
