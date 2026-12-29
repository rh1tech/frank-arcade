/*
 * frank-arcade — 1941: Counter Attack on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "1941"
#define GAME_TITLE "1941: Counter Attack"
#define GAME_MAKER "Capcom, 1990"
#define GAME_HARDWARE "CPS-1: 68000 10 MHz, Z80, YM2151, MSM6295"
#define GAME_ACCENT {0x30, 0x90, 0xc0}
#define GAME_PLAYERS 2
#define GAME_SETS 1
#define GAME_DIPS 11
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Attack", "Special"}
#define GAME_UPRIGHT 1              /* the monitor stands on its side */

#define M68K_HZ 10000000u
#define MAIN_SIZE 0x100000u
#define GFX_SIZE 0x200000u

/* the CPS-B registers (MAME's CPS_B_05) */
enum {
    B_MUL1 = 0, B_MUL2 = 0, B_MUL_LO = B_NONE, B_MUL_HI,
    B_LAYERS = 0x28 / 2, B_PAL = 0x32 / 2,
};
#define B_FRONTS {0x2a / 2, 0x2c / 2, 0x2e / 2, 0x30 / 2}
#define LAYER_ON {0x02, 0x08, 0x20}
#define B_ID (0x20 / 2)              /* reads as */
#define B_ID_IS 0x0005

/* PAL YI24B: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) >= 0x4000 && (n) <= 0x47ff ? (n) : GFX_NONE)
#define GAME_TILE16(n) ((n) >= 0x4800 && (n) <= 0x7fff ? (n) : GFX_NONE)
#define GAME_TILE32(n) ((n) >= 0x2000 && (n) <= 0x3fff ? (n) : GFX_NONE)
#define GAME_CELL(n) ((n) <= 0x1fff ? (n) : GFX_NONE)
