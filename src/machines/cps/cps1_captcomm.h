/*
 * frank-arcade — Captain Commando on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "captcomm"
#define GAME_TITLE "Captain Commando"
#define GAME_MAKER "Capcom, 1991"
#define GAME_HARDWARE "CPS-1: 68000 10 MHz, Z80, YM2151, MSM6295"
#define GAME_ACCENT {0x20, 0x90, 0xd0}
#define GAME_PLAYERS 4
#define GAME_SETS 1
#define GAME_DIPS 10
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Attack", "Jump"}

#define M68K_HZ 10000000u
#define MAIN_SIZE 0x140000u
#define GFX_SIZE 0x400000u

/* the CPS-B registers (MAME's CPS_B_21_BT3) */
enum {
    B_MUL1 = 0x06 / 2, B_MUL2 = 0x04 / 2, B_MUL_LO = 0x02 / 2, B_MUL_HI = 0x00 / 2,
    B_LAYERS = 0x20 / 2, B_PAL = 0x30 / 2,
};
#define B_FRONTS {0x2e / 2, 0x2c / 2, 0x2a / 2, 0x28 / 2}
#define LAYER_ON {0x20, 0x12, 0x12}
#define B_IN2 (0x36 / 2)             /* players 3 and 4 */
#define B_IN3 (0x38 / 2)

/* PAL CC63B: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) >= 0x8000 && (n) <= 0xffff ? (n) : GFX_NONE)
#define GAME_TILE16(n) ((n) <= 0xffff ? (n) : GFX_NONE)
#define GAME_TILE32(n) ((n) >= 0x8000 && (n) <= 0xffff ? (n) : GFX_NONE)
#define GAME_CELL(n) ((n) <= 0xffff ? (n) : GFX_NONE)
