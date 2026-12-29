/*
 * frank-arcade — 19XX: The War Against Destiny on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t g19xx_files[] = {
    {"19xe.03b", 0x80000, 0x9bf9d9b1, R_MAIN, 0, 1, 0, 0x0},
    {"19xe.04b", 0x80000, 0x9aa46476, R_MAIN, 0, 1, 0, 0x80000},
    {"19xe.05b", 0x80000, 0xa04a2c5e, R_MAIN, 0, 1, 0, 0x100000},
    {"19xe.06b", 0x80000, 0xf0a81c33, R_MAIN, 0, 1, 0, 0x180000},
    {"19x.07", 0x80000, 0x61c0296c, R_MAIN, 0, 1, 0, 0x200000},
    {"19x.13m", 0x80000, 0x427aeb18, R_GFX, 0, 2, 6, 0x0},
    {"19x.15m", 0x80000, 0x63bdbf54, R_GFX, 0, 2, 6, 0x2},
    {"19x.17m", 0x80000, 0x2dfe18b5, R_GFX, 0, 2, 6, 0x4},
    {"19x.19m", 0x80000, 0xcbef9579, R_GFX, 0, 2, 6, 0x6},
    {"19x.14m", 0x200000, 0xe916967c, R_GFX, 0, 2, 6, 0x800000},
    {"19x.16m", 0x200000, 0x6e75f3db, R_GFX, 0, 2, 6, 0x800002},
    {"19x.18m", 0x200000, 0x2213e798, R_GFX, 0, 2, 6, 0x800004},
    {"19x.20m", 0x200000, 0xab9d5b96, R_GFX, 0, 2, 6, 0x800006},
    {"19x.01", 0x20000, 0xef55195e, R_Z80, 0, 1, 0, 0x0},
    {"19x.11m", 0x200000, 0xd38beef3, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"19x.12m", 0x200000, 0xd47c96e2, R_GFX, 0, 1, 0, TILES_SIZE + 0x200000},
    {"19xx.key", 0x14, 0x6f5d6406, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"19xx", GAME_TITLE, "Europe, 4 January 1996", g19xx_files, sizeof g19xx_files / sizeof *g19xx_files},
};
