/*
 * frank-arcade — Cadillacs and Dinosaurs on the CPS-1 board: what is its own.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "dino"
#define GAME_TITLE "Cadillacs and Dinosaurs"
#define GAME_MAKER "Capcom, 1993"
#define GAME_HARDWARE "CPS-1: 68000 12 MHz, Z80, QSound"
#define GAME_ACCENT {0xd0, 0x90, 0x20}
#define GAME_PLAYERS 3
#define GAME_SETS 1
#define GAME_DIPS 0
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Attack", "Jump"}

#define M68K_HZ 12000000u
#define MAIN_SIZE 0x180000u
#define GFX_SIZE 0x400000u
#define SAMPLES_SIZE 0x200000u
/* the sound program's key (cps1_kabuki.c) */
#define KABUKI_KEYS 0x76543210, 0x24601357, 0x4343, 0x43

/* the CPS-B registers (MAME's CPS_B_21_QS2) */
enum {
    B_MUL1 = 0, B_MUL2 = 0, B_MUL_LO = B_NONE, B_MUL_HI,
    B_LAYERS = 0x0a / 2, B_PAL = 0x04 / 2,
};
#define B_FRONTS {0x0c / 2, 0x0e / 2, 0x00 / 2, 0x02 / 2}
#define LAYER_ON {0x16, 0x16, 0x16}

/* PAL CD63B: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */
#define GAME_TILE8(n) ((n) <= 0xffff ? (n) : GFX_NONE)
#define GAME_TILE16(n) ((n) <= 0xffff ? (n) : GFX_NONE)
#define GAME_TILE32(n) ((n) <= 0xffff ? (n) : GFX_NONE)
#define GAME_CELL(n) ((n) <= 0xffff ? (n) : GFX_NONE)
