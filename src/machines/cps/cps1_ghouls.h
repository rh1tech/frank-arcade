/*
 * frank-arcade — Ghouls'n Ghosts on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "ghouls"
#define GAME_TITLE "Ghouls'n Ghosts"
#define GAME_MAKER "Capcom, 1988"
#define GAME_HARDWARE "CPS-1: 68000 10 MHz, Z80, YM2151"
#define GAME_ACCENT {0x70, 0x40, 0xb0}
#define GAME_PLAYERS 2
#define GAME_SETS 1
#define GAME_DIPS 8
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Attack", "Jump"}

#define M68K_HZ 10000000u
#define MAIN_SIZE 0x100000u
#define GFX_SIZE 0x300000u
#define MAIN_BE_AT 0x80000u            /* this ROM is big-endian already */
#define MAIN_BE_SIZE 0x80000u

/* the CPS-B registers (MAME's CPS_B_01) */
enum {
    B_MUL1 = 0, B_MUL2 = 0, B_MUL_LO = B_NONE, B_MUL_HI,
    B_LAYERS = 0x26 / 2, B_PAL = 0x30 / 2,
};
#define B_FRONTS {0x28 / 2, 0x2a / 2, 0x2c / 2, 0x2e / 2}
#define LAYER_ON {0x02, 0x04, 0x08}

/* PAL DM620: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) <= 0x1ffff ? ((n) & 0x7fff) : GFX_NONE)
#define GAME_TILE16(n) ((n) <= 0x1ffff ? ((n) & 0x7fff) : GFX_NONE)
#define GAME_TILE32(n) ((n) >= 0x8000 && (n) <= 0xbfff ? (0x8000 + ((n) & 0x1fff)) : (n) <= 0x1ffff ? ((n) & 0x7fff) : GFX_NONE)
#define GAME_CELL(n) ((n) >= 0x2000 && (n) <= 0x3fff ? (0xa000 + ((n) & 0x1fff)) : (n) <= 0x1ffff ? ((n) & 0x7fff) : GFX_NONE)
