/*
 * frank-arcade — Saturday Night Slam Masters on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t slammast_files[] = {
    {"mbe_23e.8f", 0x80000, 0x5394057a, R_MAIN, 0, 1, 0, 0x0},
    {"mbe_24b.9e", 0x20000, 0x95d5e729, R_MAIN, 0, 1, 1, 0x80001},
    {"mbe_28b.9f", 0x20000, 0xb1c7cbcb, R_MAIN, 0, 1, 1, 0x80000},
    {"mbe_25b.10e", 0x20000, 0xa50d3fd4, R_MAIN, 0, 1, 1, 0xc0001},
    {"mbe_29b.10f", 0x20000, 0x08e32e56, R_MAIN, 0, 1, 1, 0xc0000},
    {"mbe_21a.6f", 0x80000, 0xd5007b05, R_MAIN, 0, 1, 0, 0x100000},
    {"mbe_20a.5f", 0x80000, 0xaeb557b0, R_MAIN, 0, 1, 0, 0x180000},
    {"mb-1m.3a", 0x80000, 0x41468e06, R_GFX, 0, 2, 6, 0x0},
    {"mb-3m.5a", 0x80000, 0xf453aa9e, R_GFX, 0, 2, 6, 0x2},
    {"mb-2m.4a", 0x80000, 0x2ffbfea8, R_GFX, 0, 2, 6, 0x4},
    {"mb-4m.6a", 0x80000, 0x1eb9841d, R_GFX, 0, 2, 6, 0x6},
    {"mb-5m.7a", 0x80000, 0x506b9dc9, R_GFX, 0, 2, 6, 0x200000},
    {"mb-7m.9a", 0x80000, 0xaff8c2fb, R_GFX, 0, 2, 6, 0x200002},
    {"mb-6m.8a", 0x80000, 0xb76c70e9, R_GFX, 0, 2, 6, 0x200004},
    {"mb-8m.10a", 0x80000, 0xe60c9556, R_GFX, 0, 2, 6, 0x200006},
    {"mb-10m.3c", 0x80000, 0x97976ff5, R_GFX, 0, 2, 6, 0x400000},
    {"mb-12m.5c", 0x80000, 0xb350a840, R_GFX, 0, 2, 6, 0x400002},
    {"mb-11m.4c", 0x80000, 0x8fb94743, R_GFX, 0, 2, 6, 0x400004},
    {"mb-13m.6c", 0x80000, 0xda810d5f, R_GFX, 0, 2, 6, 0x400006},
    {"mb_qa.5k", 0x20000, 0xe21a03c4, R_Z80, 0, 1, 0, 0x0},
    {"mb-q1.1k", 0x80000, 0x0630c3ce, R_OKI, 0, 1, 0, 0x0},
    {"mb-q2.2k", 0x80000, 0x354f9c21, R_OKI, 0, 1, 0, 0x80000},
    {"mb-q3.3k", 0x80000, 0x7838487c, R_OKI, 0, 1, 0, 0x100000},
    {"mb-q4.4k", 0x80000, 0xab66e087, R_OKI, 0, 1, 0, 0x180000},
    {"mb-q5.1m", 0x80000, 0xc789fef2, R_OKI, 0, 1, 0, 0x200000},
    {"mb-q6.2m", 0x80000, 0xecb81b61, R_OKI, 0, 1, 0, 0x280000},
    {"mb-q7.3m", 0x80000, 0x041e49ba, R_OKI, 0, 1, 0, 0x300000},
    {"mb-q8.4m", 0x80000, 0x59fe702a, R_OKI, 0, 1, 0, 0x380000},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps1_sets[] = {
    {"slammast", GAME_TITLE, "World, 13 July 1993", slammast_files, sizeof slammast_files / sizeof *slammast_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

/* its settings are in the EEPROM: the game's own test menu has them */
const machine_dip_t cps1_dips[1] = {{0}};
