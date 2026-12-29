/*
 * frank-arcade — X-Men vs. Street Fighter on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t xmvsf_files[] = {
    {"xvse.03f", 0x80000, 0xdb06413f, R_MAIN, 0, 1, 0, 0x0},
    {"xvse.04f", 0x80000, 0xef015aef, R_MAIN, 0, 1, 0, 0x80000},
    {"xvs.05a", 0x80000, 0x7db6025d, R_MAIN, 0, 1, 0, 0x100000},
    {"xvs.06a", 0x80000, 0xe8e2c75c, R_MAIN, 0, 1, 0, 0x180000},
    {"xvs.07", 0x80000, 0x08f0abed, R_MAIN, 0, 1, 0, 0x200000},
    {"xvs.08", 0x80000, 0x81929675, R_MAIN, 0, 1, 0, 0x280000},
    {"xvs.09", 0x80000, 0x9641f36b, R_MAIN, 0, 1, 0, 0x300000},
    {"xvs.13m", 0x400000, 0xf6684efd, R_GFX, 0, 2, 6, 0x0},
    {"xvs.15m", 0x400000, 0x29109221, R_GFX, 0, 2, 6, 0x2},
    {"xvs.17m", 0x400000, 0x92db3474, R_GFX, 0, 2, 6, 0x4},
    {"xvs.19m", 0x400000, 0x3733473c, R_GFX, 0, 2, 6, 0x6},
    {"xvs.14m", 0x400000, 0xbcac2e41, R_GFX, 0, 2, 6, 0x1000000},
    {"xvs.16m", 0x400000, 0xea04a272, R_GFX, 0, 2, 6, 0x1000002},
    {"xvs.18m", 0x400000, 0xb0def86a, R_GFX, 0, 2, 6, 0x1000004},
    {"xvs.20m", 0x400000, 0x4b40ff9f, R_GFX, 0, 2, 6, 0x1000006},
    {"xvs.01", 0x20000, 0x3999e93a, R_Z80, 0, 1, 0, 0x0},
    {"xvs.02", 0x20000, 0x101bdee9, R_Z80, 0, 1, 0, 0x20000},
    {"xvs.11m", 0x200000, 0x9cadcdbc, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"xvs.12m", 0x200000, 0x7b11e460, R_GFX, 0, 1, 0, TILES_SIZE + 0x200000},
    {"xmvsf.key", 0x14, 0xd5c07311, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"xmvsf", GAME_TITLE, "Europe, 4 October 1996", xmvsf_files, sizeof xmvsf_files / sizeof *xmvsf_files},
};
