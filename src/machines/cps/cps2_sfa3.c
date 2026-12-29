/*
 * frank-arcade — Street Fighter Alpha 3 on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t sfa3_files[] = {
    {"sz3e.03c", 0x80000, 0x9762b206, R_MAIN, 0, 1, 0, 0x0},
    {"sz3e.04c", 0x80000, 0x5ad3f721, R_MAIN, 0, 1, 0, 0x80000},
    {"sz3.05c", 0x80000, 0x57fd0a40, R_MAIN, 0, 1, 0, 0x100000},
    {"sz3.06c", 0x80000, 0xf6305f8b, R_MAIN, 0, 1, 0, 0x180000},
    {"sz3.07c", 0x80000, 0x6eab0f6f, R_MAIN, 0, 1, 0, 0x200000},
    {"sz3.08c", 0x80000, 0x910c4a3b, R_MAIN, 0, 1, 0, 0x280000},
    {"sz3.09c", 0x80000, 0xb29e5199, R_MAIN, 0, 1, 0, 0x300000},
    {"sz3.10b", 0x80000, 0xdeb2ff52, R_MAIN, 0, 1, 0, 0x380000},
    {"sz3.13m", 0x400000, 0x0f7a60d9, R_GFX, 0, 2, 6, 0x0},
    {"sz3.15m", 0x400000, 0x8e933741, R_GFX, 0, 2, 6, 0x2},
    {"sz3.17m", 0x400000, 0xd6e98147, R_GFX, 0, 2, 6, 0x4},
    {"sz3.19m", 0x400000, 0xf31a728a, R_GFX, 0, 2, 6, 0x6},
    {"sz3.14m", 0x400000, 0x5ff98297, R_GFX, 0, 2, 6, 0x1000000},
    {"sz3.16m", 0x400000, 0x52b5bdee, R_GFX, 0, 2, 6, 0x1000002},
    {"sz3.18m", 0x400000, 0x40631ed5, R_GFX, 0, 2, 6, 0x1000004},
    {"sz3.20m", 0x400000, 0x763409b4, R_GFX, 0, 2, 6, 0x1000006},
    {"sz3.01", 0x20000, 0xde810084, R_Z80, 0, 1, 0, 0x0},
    {"sz3.02", 0x20000, 0x72445dc4, R_Z80, 0, 1, 0, 0x20000},
    {"sz3.11m", 0x400000, 0x1c89eed1, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"sz3.12m", 0x400000, 0xf392b13a, R_GFX, 0, 1, 0, TILES_SIZE + 0x400000},
    {"sfa3.key", 0x14, 0x54fa39c6, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"sfa3", GAME_TITLE, "Europe, 4 September 1998", sfa3_files, sizeof sfa3_files / sizeof *sfa3_files},
};
