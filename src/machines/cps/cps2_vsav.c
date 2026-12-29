/*
 * frank-arcade — Vampire Savior on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t vsav_files[] = {
    {"vm3e.03d", 0x80000, 0xf5962a8c, R_MAIN, 0, 1, 0, 0x0},
    {"vm3e.04d", 0x80000, 0x21b40ea2, R_MAIN, 0, 1, 0, 0x80000},
    {"vm3.05a", 0x80000, 0x4118e00f, R_MAIN, 0, 1, 0, 0x100000},
    {"vm3.06a", 0x80000, 0x2f4fd3a9, R_MAIN, 0, 1, 0, 0x180000},
    {"vm3.07b", 0x80000, 0xcbda91b8, R_MAIN, 0, 1, 0, 0x200000},
    {"vm3.08a", 0x80000, 0x6ca47259, R_MAIN, 0, 1, 0, 0x280000},
    {"vm3.09b", 0x80000, 0xf4a339e3, R_MAIN, 0, 1, 0, 0x300000},
    {"vm3.10b", 0x80000, 0xfffbb5b8, R_MAIN, 0, 1, 0, 0x380000},
    {"vm3.13m", 0x400000, 0xfd8a11eb, R_GFX, 0, 2, 6, 0x0},
    {"vm3.15m", 0x400000, 0xdd1e7d4e, R_GFX, 0, 2, 6, 0x2},
    {"vm3.17m", 0x400000, 0x6b89445e, R_GFX, 0, 2, 6, 0x4},
    {"vm3.19m", 0x400000, 0x3830fdc7, R_GFX, 0, 2, 6, 0x6},
    {"vm3.14m", 0x400000, 0xc1a28e6c, R_GFX, 0, 2, 6, 0x1000000},
    {"vm3.16m", 0x400000, 0x194a7304, R_GFX, 0, 2, 6, 0x1000002},
    {"vm3.18m", 0x400000, 0xdf9a9f47, R_GFX, 0, 2, 6, 0x1000004},
    {"vm3.20m", 0x400000, 0xc22fc3d9, R_GFX, 0, 2, 6, 0x1000006},
    {"vm3.01", 0x20000, 0xf778769b, R_Z80, 0, 1, 0, 0x0},
    {"vm3.02", 0x20000, 0xcc09faa1, R_Z80, 0, 1, 0, 0x20000},
    {"vm3.11m", 0x400000, 0xe80e956e, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"vm3.12m", 0x400000, 0x9cd71557, R_GFX, 0, 1, 0, TILES_SIZE + 0x400000},
    {"vsav.key", 0x14, 0xa6e3b164, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"vsav", GAME_TITLE, "Europe, 19 May 1997", vsav_files, sizeof vsav_files / sizeof *vsav_files},
};
