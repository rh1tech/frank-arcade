/*
 * frank-arcade — Final Fight on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t ffight_files[] = {
    {"ff_36.11f", 0x20000, 0xf9a5ce83, R_MAIN, 0, 1, 1, 0x1},
    {"ff_42.11h", 0x20000, 0x65f11215, R_MAIN, 0, 1, 1, 0x0},
    {"ff_37.12f", 0x20000, 0xe1033784, R_MAIN, 0, 1, 1, 0x40001},
    {"ffe_43.12h", 0x20000, 0x995e968a, R_MAIN, 0, 1, 1, 0x40000},
    {"ff-32m.8h", 0x80000, 0xc747696e, R_MAIN, 0, 1, 0, 0x80000},
    {"ff-5m.7a", 0x80000, 0x9c284108, R_GFX, 0, 2, 6, 0x0},
    {"ff-7m.9a", 0x80000, 0xa7584dfb, R_GFX, 0, 2, 6, 0x2},
    {"ff-1m.3a", 0x80000, 0x0b605e44, R_GFX, 0, 2, 6, 0x4},
    {"ff-3m.5a", 0x80000, 0x52291cd2, R_GFX, 0, 2, 6, 0x6},
    {"ff_09.12b", 0x10000, 0xb8367eb5, R_Z80, 0, 1, 0, 0x0},
    {"ff_18.11c", 0x20000, 0x375c66e7, R_OKI, 0, 1, 0, 0x0},
    {"ff_19.12c", 0x20000, 0x1ef137f9, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"ffight", GAME_TITLE, "World", ffight_files, sizeof ffight_files / sizeof *ffight_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const coin_opt[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits",
                                       "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t coin_a[] = {7, 6, 5, 4, 3, 2, 1, 0}, coin_b[] = {0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 0x08, 0};
static const char *const diff_opt[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t diff_val[] = {7, 6, 5, 4, 3, 2, 1, 0};
static const char *const hard_opt[] = {"Easy", "Normal", "Hard", "Hardest"};
static const uint16_t hard_val[] = {0x18, 0x10, 0x08, 0};
static const char *const lives_opt[] = {"1", "2", "3", "4"};
static const uint16_t lives_val[] = {0, 3, 2, 1};
static const char *const onoff[] = {"Off", "On"};
static const uint16_t demo_val[] = {0x20, 0}, cont_val[] = {0x40, 0}, two_val[] = {0x40, 0}, free_val[] = {4, 0}, test_val[] = {0x80, 0};
static const char *const bonus_opt[] = {"100,000", "200,000", "100,000, then each 200,000", "None"};
static const uint16_t bonus_val[] = {0x60, 0x40, 0x20, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the enemies are.", 1, 3, 8, 0x07, diff_opt, diff_val},
    {"Difficulty 2", "A second scale beside the first.", 1, 1, 4, 0x18, hard_opt, hard_val},
    {"Lives", "Lives a credit gives.", 2, 1, 4, 0x03, lives_opt, lives_val},
    {"Bonus life", "Points a life is given for.", 1, 0, 4, 0x60, bonus_opt, bonus_val},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, onoff, demo_val},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, onoff, cont_val},
    {"Free play", "No coins needed.", 2, 0, 2, 0x04, onoff, free_val},
    {"Coin slot 1", "Credits a coin gives.", 0, 0, 8, 0x07, coin_opt, coin_a},
    {"Coin slot 2", "Credits a coin gives.", 0, 0, 8, 0x38, coin_opt, coin_b},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, onoff, two_val},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, onoff, test_val},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
