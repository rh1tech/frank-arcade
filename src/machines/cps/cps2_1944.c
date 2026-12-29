/*
 * frank-arcade — 1944: The Loop Master on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t g1944_files[] = {
    {"nffu.03", 0x80000, 0x9693cf8f, R_MAIN, 0, 1, 0, 0x0},
    {"nff.04", 0x80000, 0xdba1c66e, R_MAIN, 0, 1, 0, 0x80000},
    {"nffu.05", 0x80000, 0xea813eb7, R_MAIN, 0, 1, 0, 0x100000},
    {"nff.13m", 0x400000, 0xc9fca741, R_GFX, 0, 2, 6, 0x0},
    {"nff.15m", 0x400000, 0xf809d898, R_GFX, 0, 2, 6, 0x2},
    {"nff.17m", 0x400000, 0x15ba4507, R_GFX, 0, 2, 6, 0x4},
    {"nff.19m", 0x400000, 0x3dd41b8c, R_GFX, 0, 2, 6, 0x6},
    {"nff.14m", 0x100000, 0x3fe3a54b, R_GFX, 0, 2, 6, 0x1000000},
    {"nff.16m", 0x100000, 0x565cd231, R_GFX, 0, 2, 6, 0x1000002},
    {"nff.18m", 0x100000, 0x63ca5988, R_GFX, 0, 2, 6, 0x1000004},
    {"nff.20m", 0x100000, 0x21eb8f3b, R_GFX, 0, 2, 6, 0x1000006},
    {"nff.01", 0x20000, 0xd2e44318, R_Z80, 0, 1, 0, 0x0},
    {"nff.11m", 0x400000, 0x243e4e05, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"nff.12m", 0x400000, 0x4fcf1600, R_GFX, 0, 1, 0, TILES_SIZE + 0x400000},
    {"1944u.key", 0x14, 0x61734f5b, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"1944", GAME_TITLE, "USA, 20 June 2000", g1944_files, sizeof g1944_files / sizeof *g1944_files},
};
