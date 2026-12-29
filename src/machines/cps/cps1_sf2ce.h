/*
 * frank-arcade — Street Fighter II' Champion Edition on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "sf2ce"
#define GAME_TITLE "Street Fighter II' Champion Edition"
#define GAME_MAKER "Capcom, 1992"
#define GAME_HARDWARE "CPS-1: 68000 12 MHz, Z80, YM2151, MSM6295"
#define GAME_ACCENT {0x2a, 0x7c, 0xe0}
#define GAME_PLAYERS 2
#define GAME_SETS 1
#define GAME_DIPS 8
#define GAME_BUTTONS 6
#define GAME_BUTTON {"Jab punch", "Strong punch", "Fierce punch", "Short kick", "Forward kick", "Roundhouse kick"}

#define M68K_HZ 12000000u
#define MAIN_SIZE 0x180000u
#define GFX_SIZE 0x600000u

/* the CPS-B registers (MAME's CPS_B_21_DEF) */
enum {
    B_MUL1 = 0x00 / 2, B_MUL2 = 0x02 / 2, B_MUL_LO = 0x04 / 2, B_MUL_HI = 0x06 / 2,
    B_LAYERS = 0x26 / 2, B_PAL = 0x30 / 2,
};
#define B_FRONTS {0x28 / 2, 0x2a / 2, 0x2c / 2, 0x2e / 2}
#define LAYER_ON {0x02, 0x04, 0x08}
#define B_IN2 (0x36 / 2)             /* the kicks */
#define GAME_KICKS 1

/* PAL S9263B: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) >= 0x4000 && (n) <= 0x4fff ? 0x10000 + (n) : GFX_NONE)
#define GAME_TILE16(n) ((n) >= 0x5000 && (n) <= 0x7fff ? 0x10000 + (n) : GFX_NONE)
#define GAME_TILE32(n) ((n) >= 0x2000 && (n) <= 0x3fff ? 0x10000 + (n) : GFX_NONE)
#define GAME_CELL(n) ((n) <= 0x11fff ? (n) : GFX_NONE)
