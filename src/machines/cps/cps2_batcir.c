/*
 * frank-arcade — Battle Circuit on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t batcir_files[] = {
    {"btce.03", 0x80000, 0xbc60484b, R_MAIN, 0, 1, 0, 0x0},
    {"btce.04", 0x80000, 0x457d55f6, R_MAIN, 0, 1, 0, 0x80000},
    {"btce.05", 0x80000, 0xe86560d7, R_MAIN, 0, 1, 0, 0x100000},
    {"btce.06", 0x80000, 0xf778e61b, R_MAIN, 0, 1, 0, 0x180000},
    {"btc.07", 0x80000, 0x7322d5db, R_MAIN, 0, 1, 0, 0x200000},
    {"btc.08", 0x80000, 0x6aac85ab, R_MAIN, 0, 1, 0, 0x280000},
    {"btc.09", 0x80000, 0x1203db08, R_MAIN, 0, 1, 0, 0x300000},
    {"btc.13m", 0x400000, 0xdc705bad, R_GFX, 0, 2, 6, 0x0},
    {"btc.15m", 0x400000, 0xe5779a3c, R_GFX, 0, 2, 6, 0x2},
    {"btc.17m", 0x400000, 0xb33f4112, R_GFX, 0, 2, 6, 0x4},
    {"btc.19m", 0x400000, 0xa6fcdb7e, R_GFX, 0, 2, 6, 0x6},
    {"btc.01", 0x20000, 0x1e194310, R_Z80, 0, 1, 0, 0x0},
    {"btc.02", 0x20000, 0x01aeb8e6, R_Z80, 0, 1, 0, 0x20000},
    {"btc.11m", 0x200000, 0xc27f2229, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"btc.12m", 0x200000, 0x418a2e33, R_GFX, 0, 1, 0, TILES_SIZE + 0x200000},
    {"batcir.key", 0x14, 0xe316ae67, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"batcir", GAME_TITLE, "Europe, 19 March 1997", batcir_files, sizeof batcir_files / sizeof *batcir_files},
};
