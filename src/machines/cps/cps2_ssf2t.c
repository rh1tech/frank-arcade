/*
 * frank-arcade — Super Street Fighter II Turbo on the CPS-2 board: its ROMs.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps2.h"

/* (the programs and the samples are little-endian words: turned round as they are put in place) */
static const rom_file_t ssf2t_files[] = {
    {"sfxe.03c", 0x80000, 0x2fa1f396, R_MAIN, 0, 1, 0, 0x0},
    {"sfxe.04a", 0x80000, 0xd0bc29c6, R_MAIN, 0, 1, 0, 0x80000},
    {"sfxe.05", 0x80000, 0x65222964, R_MAIN, 0, 1, 0, 0x100000},
    {"sfxe.06a", 0x80000, 0x8fe9f531, R_MAIN, 0, 1, 0, 0x180000},
    {"sfxe.07", 0x80000, 0x8a7d0cb6, R_MAIN, 0, 1, 0, 0x200000},
    {"sfxe.08", 0x80000, 0x74c24062, R_MAIN, 0, 1, 0, 0x280000},
    {"sfx.09", 0x80000, 0x642fae3f, R_MAIN, 0, 1, 0, 0x300000},
    {"sfx.13m", 0x200000, 0xcf94d275, R_GFX, 0, 2, 6, 0x0},
    {"sfx.15m", 0x200000, 0x5eb703af, R_GFX, 0, 2, 6, 0x2},
    {"sfx.17m", 0x200000, 0xffa60e0f, R_GFX, 0, 2, 6, 0x4},
    {"sfx.19m", 0x200000, 0x34e825c5, R_GFX, 0, 2, 6, 0x6},
    {"sfx.14m", 0x100000, 0xb7cc32e7, R_GFX, 0, 2, 6, 0x800000},
    {"sfx.16m", 0x100000, 0x8376ad18, R_GFX, 0, 2, 6, 0x800002},
    {"sfx.18m", 0x100000, 0xf5b1b336, R_GFX, 0, 2, 6, 0x800004},
    {"sfx.20m", 0x100000, 0x459d5c6b, R_GFX, 0, 2, 6, 0x800006},
    {"sfx.21m", 0x100000, 0xe32854af, R_GFX, 0, 2, 6, 0xc00000},
    {"sfx.23m", 0x100000, 0x760f2927, R_GFX, 0, 2, 6, 0xc00002},
    {"sfx.25m", 0x100000, 0x1ee90208, R_GFX, 0, 2, 6, 0xc00004},
    {"sfx.27m", 0x100000, 0xf814400f, R_GFX, 0, 2, 6, 0xc00006},
    {"sfx.01", 0x20000, 0xb47b8835, R_Z80, 0, 1, 0, 0x0},
    {"sfx.02", 0x20000, 0x0022633f, R_Z80, 0, 1, 0, 0x20000},
    {"sfx.11m", 0x200000, 0x9bdbd476, R_GFX, 0, 1, 0, TILES_SIZE + 0x0},
    {"sfx.12m", 0x200000, 0xa05e3aab, R_GFX, 0, 1, 0, TILES_SIZE + 0x200000},
    {"ssf2t.key", 0x14, 0x524d608e, R_KEY, 0, 1, 0, 0x0},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps2_sets[CPS2_SETS] = {
    {"ssf2t", GAME_TITLE, "World, 23 February 1994", ssf2t_files, sizeof ssf2t_files / sizeof *ssf2t_files},
};
