/*
 * frank-arcade — Magic Sword on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t msword_files[] = {
    {"mse_30.11f", 0x20000, 0x03fc8dbc, R_MAIN, 0, 1, 1, 0x1},
    {"mse_35.11h", 0x20000, 0xd5bf66cd, R_MAIN, 0, 1, 1, 0x0},
    {"mse_31.12f", 0x20000, 0x30332bcf, R_MAIN, 0, 1, 1, 0x40001},
    {"mse_36.12h", 0x20000, 0x8f7d6ce9, R_MAIN, 0, 1, 1, 0x40000},
    {"ms-32m.8h", 0x80000, 0x2475ddfc, R_MAIN, 0, 1, 0, 0x80000},
    {"ms-5m.7a", 0x80000, 0xc00fe7e2, R_GFX, 0, 2, 6, 0x0},
    {"ms-7m.9a", 0x80000, 0x4ccacac5, R_GFX, 0, 2, 6, 0x2},
    {"ms-1m.3a", 0x80000, 0x0d2bbe00, R_GFX, 0, 2, 6, 0x4},
    {"ms-3m.5a", 0x80000, 0x3a1a5bf4, R_GFX, 0, 2, 6, 0x6},
    {"ms_09.12b", 0x10000, 0x57b29519, R_Z80, 0, 1, 0, 0x0},
    {"ms_18.11c", 0x20000, 0xfb64e90d, R_OKI, 0, 1, 0, 0x0},
    {"ms_19.12c", 0x20000, 0x74f892b9, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"msword", GAME_TITLE, "World, 25 July 1990", msword_files, sizeof msword_files / sizeof *msword_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const opt_0[] = {"1, easiest", "2", "3", "Normal", "5", "6", "7", "8, hardest"};
static const uint16_t val_0[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const uint16_t val_1[] = {0x20, 0x28, 0x30, 0x38, 0x18, 0x10, 0x8, 0};
static const char *const opt_1[] = {"1", "2", "3 (2 when continue)", "4 (3 when continue)"};
static const uint16_t val_2[] = {0, 0x3, 0x2, 0x1};
static const char *const opt_2[] = {"Off", "On"};
static const uint16_t val_3[] = {0x40, 0};
static const uint16_t val_4[] = {0x20, 0};
static const uint16_t val_5[] = {0x40, 0};
static const uint16_t val_6[] = {0x4, 0};
static const char *const opt_3[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits", "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t val_7[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const uint16_t val_8[] = {0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 0x8, 0};
static const uint16_t val_9[] = {0x40, 0};
static const uint16_t val_10[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Vitality loss", "How fast it runs down by itself.", 1, 3, 8, 0x07, opt_0, val_0},
    {"Enemy power", "How hard they hit.", 1, 3, 8, 0x38, opt_0, val_1},
    {"Vitality packs", "What a credit gives.", 2, 1, 4, 0x03, opt_1, val_2},
    {"Stage select", "A stage to begin with can be chosen.", 1, 1, 2, 0x40, opt_2, val_3},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, opt_2, val_4},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, opt_2, val_5},
    {"Free play", "No coins needed.", 2, 0, 2, 0x04, opt_2, val_6},
    {"Coin slot 1", "Credits a coin gives.", 0, 0, 8, 0x07, opt_3, val_7},
    {"Coin slot 2", "Credits a coin gives.", 0, 0, 8, 0x38, opt_3, val_8},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, opt_2, val_9},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, opt_2, val_10},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
