/*
 * frank-arcade — Alien vs. Predator on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t avsp_files[] = {
    {"avpe.03d", 0x80000, 0x774334a9, R_MAIN, 0, 1, 0, 0x0},
    {"avpe.04d", 0x80000, 0x7fa83769, R_MAIN, 0, 1, 0, 0x80000},
    {"avp.05d", 0x80000, 0xfbfb5d7a, R_MAIN, 0, 1, 0, 0x100000},
    {"avp.06", 0x80000, 0x190b817f, R_MAIN, 0, 1, 0, 0x180000},
    {"avp.13m", 0x200000, 0x8f8b5ae4, R_GFX, 0, 2, 6, 0x0},
    {"avp.15m", 0x200000, 0xb00280df, R_GFX, 0, 2, 6, 0x2},
    {"avp.17m", 0x200000, 0x94403195, R_GFX, 0, 2, 6, 0x4},
    {"avp.19m", 0x200000, 0xe1981245, R_GFX, 0, 2, 6, 0x6},
    {"avp.14m", 0x100000, 0x39933b1e, R_GFX, 0, 2, 6, 0x800000},
    {"avp.16m", 0x100000, 0x85412860, R_GFX, 0, 2, 6, 0x800002},
    {"avp.18m", 0x100000, 0x2e2beb06, R_GFX, 0, 2, 6, 0x800004},
    {"avp.20m", 0x100000, 0xe4798d1a, R_GFX, 0, 2, 6, 0x800006},
    {"avp.01", 0x20000, 0x2d3b4220, R_Z80, 0, 1, 0, 0x0},
    {"avp.11m", 0x200000, 0x83499817, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"avp.12m", 0x200000, 0xf4110d49, R_GFX, 0, 1, 0, TILES_SIZE + 0x200000},
    {"avsp.key", 0x14, 0xe69fa35b, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"avsp", GAME_TITLE, "Europe, 20 May 1994", avsp_files, sizeof avsp_files / sizeof *avsp_files},
};
