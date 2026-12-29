/*
 * frank-arcade — Marvel vs. Capcom on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t mvsc_files[] = {
    {"mvce.03a", 0x80000, 0x824e4a90, R_MAIN, 0, 1, 0, 0x0},
    {"mvce.04a", 0x80000, 0x436c5a4e, R_MAIN, 0, 1, 0, 0x80000},
    {"mvc.05a", 0x80000, 0x2d8c8e86, R_MAIN, 0, 1, 0, 0x100000},
    {"mvc.06a", 0x80000, 0x8528e1f5, R_MAIN, 0, 1, 0, 0x180000},
    {"mvc.07", 0x80000, 0xc3baa32b, R_MAIN, 0, 1, 0, 0x200000},
    {"mvc.08", 0x80000, 0xbc002fcd, R_MAIN, 0, 1, 0, 0x280000},
    {"mvc.09", 0x80000, 0xc67b26df, R_MAIN, 0, 1, 0, 0x300000},
    {"mvc.10", 0x80000, 0x0fdd1e26, R_MAIN, 0, 1, 0, 0x380000},
    {"mvc.13m", 0x400000, 0xfa5f74bc, R_GFX, 0, 2, 6, 0x0},
    {"mvc.15m", 0x400000, 0x71938a8f, R_GFX, 0, 2, 6, 0x2},
    {"mvc.17m", 0x400000, 0x92741d07, R_GFX, 0, 2, 6, 0x4},
    {"mvc.19m", 0x400000, 0xbcb72fc6, R_GFX, 0, 2, 6, 0x6},
    {"mvc.14m", 0x400000, 0x7f1df4e4, R_GFX, 0, 2, 6, 0x1000000},
    {"mvc.16m", 0x400000, 0x90bd3203, R_GFX, 0, 2, 6, 0x1000002},
    {"mvc.18m", 0x400000, 0x67aaf727, R_GFX, 0, 2, 6, 0x1000004},
    {"mvc.20m", 0x400000, 0x8b0bade8, R_GFX, 0, 2, 6, 0x1000006},
    {"mvc.01", 0x20000, 0x41629e95, R_Z80, 0, 1, 0, 0x0},
    {"mvc.02", 0x20000, 0x963abf6b, R_Z80, 0, 1, 0, 0x20000},
    {"mvc.11m", 0x400000, 0x850fe663, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"mvc.12m", 0x400000, 0x7ccb1896, R_GFX, 0, 1, 0, TILES_SIZE + 0x400000},
    {"mvsc.key", 0x14, 0x7e101e09, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"mvsc", GAME_TITLE, "Europe, 23 January 1998", mvsc_files, sizeof mvsc_files / sizeof *mvsc_files},
};
