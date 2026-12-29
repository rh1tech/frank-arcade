/*
 * frank-arcade — Super Street Fighter II on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t ssf2_files[] = {
    {"ssfe-03b", 0x80000, 0xaf654792, R_MAIN, 0, 1, 0, 0x0},
    {"ssfe.04", 0x80000, 0xb082aa67, R_MAIN, 0, 1, 0, 0x80000},
    {"ssfe.05", 0x80000, 0x02b9c137, R_MAIN, 0, 1, 0, 0x100000},
    {"ssfe-06b", 0x80000, 0x1c8e44a8, R_MAIN, 0, 1, 0, 0x180000},
    {"ssfe.07", 0x80000, 0x2409001d, R_MAIN, 0, 1, 0, 0x200000},
    {"ssf.13m", 0x200000, 0xcf94d275, R_GFX, 0, 2, 6, 0x0},
    {"ssf.15m", 0x200000, 0x5eb703af, R_GFX, 0, 2, 6, 0x2},
    {"ssf.17m", 0x200000, 0xffa60e0f, R_GFX, 0, 2, 6, 0x4},
    {"ssf.19m", 0x200000, 0x34e825c5, R_GFX, 0, 2, 6, 0x6},
    {"ssf.14m", 0x100000, 0xb7cc32e7, R_GFX, 0, 2, 6, 0x800000},
    {"ssf.16m", 0x100000, 0x8376ad18, R_GFX, 0, 2, 6, 0x800002},
    {"ssf.18m", 0x100000, 0xf5b1b336, R_GFX, 0, 2, 6, 0x800004},
    {"ssf.20m", 0x100000, 0x459d5c6b, R_GFX, 0, 2, 6, 0x800006},
    {"ssf-01a", 0x20000, 0x71fcdfc9, R_Z80, 0, 1, 0, 0x0},
    {"ssf.q01", 0x80000, 0xa6f9da5c, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"ssf.q02", 0x80000, 0x8c66ae26, R_GFX, 0, 1, 0, TILES_SIZE + 0x80000},
    {"ssf.q03", 0x80000, 0x695cc2ca, R_GFX, 0, 1, 0, TILES_SIZE + 0x100000},
    {"ssf.q04", 0x80000, 0x9d9ebe32, R_GFX, 0, 1, 0, TILES_SIZE + 0x180000},
    {"ssf.q05", 0x80000, 0x4770e7b7, R_GFX, 0, 1, 0, TILES_SIZE + 0x200000},
    {"ssf.q06", 0x80000, 0x4e79c951, R_GFX, 0, 1, 0, TILES_SIZE + 0x280000},
    {"ssf.q07", 0x80000, 0xcdd14313, R_GFX, 0, 1, 0, TILES_SIZE + 0x300000},
    {"ssf.q08", 0x80000, 0x6f5a088c, R_GFX, 0, 1, 0, TILES_SIZE + 0x380000},
    {"ssf2.key", 0x14, 0xe469ccbb, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"ssf2", GAME_TITLE, "World, 5 October 1993", ssf2_files, sizeof ssf2_files / sizeof *ssf2_files},
};
