/*
 * frank-arcade — Cadillacs and Dinosaurs on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t dino_files[] = {
    {"cde_23a.8f", 0x80000, 0x8f4e585e, R_MAIN, 0, 1, 0, 0x0},
    {"cde_22a.7f", 0x80000, 0x9278aa12, R_MAIN, 0, 1, 0, 0x80000},
    {"cde_21a.6f", 0x80000, 0x66d23de2, R_MAIN, 0, 1, 0, 0x100000},
    {"cd-1m.3a", 0x80000, 0x8da4f917, R_GFX, 0, 2, 6, 0x0},
    {"cd-3m.5a", 0x80000, 0x6c40f603, R_GFX, 0, 2, 6, 0x2},
    {"cd-2m.4a", 0x80000, 0x09c8fc2d, R_GFX, 0, 2, 6, 0x4},
    {"cd-4m.6a", 0x80000, 0x637ff38f, R_GFX, 0, 2, 6, 0x6},
    {"cd-5m.7a", 0x80000, 0x470befee, R_GFX, 0, 2, 6, 0x200000},
    {"cd-7m.9a", 0x80000, 0x22bfb7a3, R_GFX, 0, 2, 6, 0x200002},
    {"cd-6m.8a", 0x80000, 0xe7599ac4, R_GFX, 0, 2, 6, 0x200004},
    {"cd-8m.10a", 0x80000, 0x211b4b15, R_GFX, 0, 2, 6, 0x200006},
    {"cd_q.5k", 0x20000, 0x605fdb0b, R_Z80, 0, 1, 0, 0x0},
    {"cd-q1.1k", 0x80000, 0x60927775, R_OKI, 0, 1, 0, 0x0},
    {"cd-q2.2k", 0x80000, 0x770f4c47, R_OKI, 0, 1, 0, 0x80000},
    {"cd-q3.3k", 0x80000, 0x2f273ffc, R_OKI, 0, 1, 0, 0x100000},
    {"cd-q4.4k", 0x80000, 0x2c67821d, R_OKI, 0, 1, 0, 0x180000},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps1_sets[] = {
    {"dino", GAME_TITLE, "World, 1 February 1993", dino_files, sizeof dino_files / sizeof *dino_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

/* its settings are in the EEPROM: the game's own test menu has them */
const machine_dip_t cps1_dips[1] = {{0}};
