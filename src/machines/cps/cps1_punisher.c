/*
 * frank-arcade — The Punisher on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t punisher_files[] = {
    {"pse_26.11e", 0x20000, 0x389a99d2, R_MAIN, 0, 1, 1, 0x1},
    {"pse_30.11f", 0x20000, 0x68fb06ac, R_MAIN, 0, 1, 1, 0x0},
    {"pse_27.12e", 0x20000, 0x3eb181c3, R_MAIN, 0, 1, 1, 0x40001},
    {"pse_31.12f", 0x20000, 0x37108e7b, R_MAIN, 0, 1, 1, 0x40000},
    {"pse_24.9e", 0x20000, 0x0f434414, R_MAIN, 0, 1, 1, 0x80001},
    {"pse_28.9f", 0x20000, 0xb732345d, R_MAIN, 0, 1, 1, 0x80000},
    {"pse_25.10e", 0x20000, 0xb77102e2, R_MAIN, 0, 1, 1, 0xc0001},
    {"pse_29.10f", 0x20000, 0xec037bce, R_MAIN, 0, 1, 1, 0xc0000},
    {"ps_21.6f", 0x80000, 0x8affa5a9, R_MAIN, 0, 1, 0, 0x100000},
    {"ps-1m.3a", 0x80000, 0x77b7ccab, R_GFX, 0, 2, 6, 0x0},
    {"ps-3m.5a", 0x80000, 0x0122720b, R_GFX, 0, 2, 6, 0x2},
    {"ps-2m.4a", 0x80000, 0x64fa58d4, R_GFX, 0, 2, 6, 0x4},
    {"ps-4m.6a", 0x80000, 0x60da42c8, R_GFX, 0, 2, 6, 0x6},
    {"ps-5m.7a", 0x80000, 0xc54ea839, R_GFX, 0, 2, 6, 0x200000},
    {"ps-7m.9a", 0x80000, 0x04c5acbd, R_GFX, 0, 2, 6, 0x200002},
    {"ps-6m.8a", 0x80000, 0xa544f4cc, R_GFX, 0, 2, 6, 0x200004},
    {"ps-8m.10a", 0x80000, 0x8f02f436, R_GFX, 0, 2, 6, 0x200006},
    {"ps_q.5k", 0x20000, 0x49ff4446, R_Z80, 0, 1, 0, 0x0},
    {"ps-q1.1k", 0x80000, 0x31fd8726, R_OKI, 0, 1, 0, 0x0},
    {"ps-q2.2k", 0x80000, 0x980a9eef, R_OKI, 0, 1, 0, 0x80000},
    {"ps-q3.3k", 0x80000, 0x0dd44491, R_OKI, 0, 1, 0, 0x100000},
    {"ps-q4.4k", 0x80000, 0xbed42f03, R_OKI, 0, 1, 0, 0x180000},
    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t cps1_sets[] = {
    {"punisher", GAME_TITLE, "World, 22 April 1993", punisher_files, sizeof punisher_files / sizeof *punisher_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

/* its settings are in the EEPROM: the game's own test menu has them */
const machine_dip_t cps1_dips[1] = {{0}};
