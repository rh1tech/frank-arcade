/*
 * frank-arcade — Dungeons & Dragons: Tower of Doom on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t ddtod_files[] = {
    {"dade.03c", 0x80000, 0x8e73533d, R_MAIN, 0, 1, 0, 0x0},
    {"dade.04c", 0x80000, 0x00c2e82e, R_MAIN, 0, 1, 0, 0x80000},
    {"dade.05c", 0x80000, 0xea996008, R_MAIN, 0, 1, 0, 0x100000},
    {"dad.06a", 0x80000, 0x6225495a, R_MAIN, 0, 1, 0, 0x180000},
    {"dad.07a", 0x80000, 0xb3480ec3, R_MAIN, 0, 1, 0, 0x200000},
    {"dad.13m", 0x200000, 0xda3cb7d6, R_GFX, 0, 2, 6, 0x0},
    {"dad.15m", 0x200000, 0x92b63172, R_GFX, 0, 2, 6, 0x2},
    {"dad.17m", 0x200000, 0xb98757f5, R_GFX, 0, 2, 6, 0x4},
    {"dad.19m", 0x200000, 0x8121ce46, R_GFX, 0, 2, 6, 0x6},
    {"dad.14m", 0x100000, 0x837e6f3f, R_GFX, 0, 2, 6, 0x800000},
    {"dad.16m", 0x100000, 0xf0916bdb, R_GFX, 0, 2, 6, 0x800002},
    {"dad.18m", 0x100000, 0xcef393ef, R_GFX, 0, 2, 6, 0x800004},
    {"dad.20m", 0x100000, 0x8953fe9e, R_GFX, 0, 2, 6, 0x800006},
    {"dad.01", 0x20000, 0x3f5e2424, R_Z80, 0, 1, 0, 0x0},
    {"dad.11m", 0x200000, 0x0c499b67, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"dad.12m", 0x200000, 0x2f0b5a4e, R_GFX, 0, 1, 0, TILES_SIZE + 0x200000},
    {"ddtod.key", 0x14, 0x41dfca41, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"ddtod", GAME_TITLE, "Europe, 12 April 1994", ddtod_files, sizeof ddtod_files / sizeof *ddtod_files},
};
