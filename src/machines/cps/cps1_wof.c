/*
 * frank-arcade — Warriors of Fate on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t wof_files[] = {
    {"tk2e_23c.8f", 0x80000, 0x0d708505, R_MAIN, 0, 1, 0, 0x0},
    {"tk2e_22c.7f", 0x80000, 0x608c17e3, R_MAIN, 0, 1, 0, 0x80000},
    {"tk2-1m.3a", 0x80000, 0x0d9cb9bf, R_GFX, 0, 2, 6, 0x0},
    {"tk2-3m.5a", 0x80000, 0x45227027, R_GFX, 0, 2, 6, 0x2},
    {"tk2-2m.4a", 0x80000, 0xc5ca2460, R_GFX, 0, 2, 6, 0x4},
    {"tk2-4m.6a", 0x80000, 0xe349551c, R_GFX, 0, 2, 6, 0x6},
    {"tk2-5m.7a", 0x80000, 0x291f0f0b, R_GFX, 0, 2, 6, 0x200000},
    {"tk2-7m.9a", 0x80000, 0x3edeb949, R_GFX, 0, 2, 6, 0x200002},
    {"tk2-6m.8a", 0x80000, 0x1abd14d6, R_GFX, 0, 2, 6, 0x200004},
    {"tk2-8m.10a", 0x80000, 0xb27948e3, R_GFX, 0, 2, 6, 0x200006},
    {"tk2_qa.5k", 0x20000, 0xc9183a0d, R_Z80, 0, 1, 0, 0x0},
    {"tk2-q1.1k", 0x80000, 0x611268cf, R_OKI, 0, 1, 0, 0x0},
    {"tk2-q2.2k", 0x80000, 0x20f55ca9, R_OKI, 0, 1, 0, 0x80000},
    {"tk2-q3.3k", 0x80000, 0xbfcf6f52, R_OKI, 0, 1, 0, 0x100000},
    {"tk2-q4.4k", 0x80000, 0x36642e88, R_OKI, 0, 1, 0, 0x180000},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps1_sets[] = {
    {"wof", GAME_TITLE, "World, 31 October 1992", wof_files, sizeof wof_files / sizeof *wof_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

/* its settings are in the EEPROM: the game's own test menu has them */
const machine_dip_t cps1_dips[1] = {{0}};
