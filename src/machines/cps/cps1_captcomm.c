/*
 * frank-arcade — Captain Commando on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t captcomm_files[] = {
    {"cce_23f.8f", 0x80000, 0x42c814c5, R_MAIN, 0, 1, 0, 0x0},
    {"cc_22f.7f", 0x80000, 0x0fd34195, R_MAIN, 0, 1, 0, 0x80000},
    {"cc_24f.9e", 0x20000, 0x3a794f25, R_MAIN, 0, 1, 1, 0x100001},
    {"cc_28f.9f", 0x20000, 0xfc3c2906, R_MAIN, 0, 1, 1, 0x100000},
    {"cc-5m.3a", 0x80000, 0x7261d8ba, R_GFX, 0, 2, 6, 0x0},
    {"cc-7m.5a", 0x80000, 0x6a60f949, R_GFX, 0, 2, 6, 0x2},
    {"cc-1m.4a", 0x80000, 0x00637302, R_GFX, 0, 2, 6, 0x4},
    {"cc-3m.6a", 0x80000, 0xcc87cf61, R_GFX, 0, 2, 6, 0x6},
    {"cc-6m.7a", 0x80000, 0x28718bed, R_GFX, 0, 2, 6, 0x200000},
    {"cc-8m.9a", 0x80000, 0xd4acc53a, R_GFX, 0, 2, 6, 0x200002},
    {"cc-2m.8a", 0x80000, 0x0c69f151, R_GFX, 0, 2, 6, 0x200004},
    {"cc-4m.10a", 0x80000, 0x1f9ebb97, R_GFX, 0, 2, 6, 0x200006},
    {"cc_09.11a", 0x10000, 0x698e8b58, R_Z80, 0, 1, 0, 0x0},
    {"cc_18.11c", 0x20000, 0x6de2c2db, R_OKI, 0, 1, 0, 0x0},
    {"cc_19.12c", 0x20000, 0xb99091ae, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"captcomm", GAME_TITLE, "World, 2 December 1991", captcomm_files, sizeof captcomm_files / sizeof *captcomm_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const coin_opt[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits",
                                       "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t coin_a[] = {7, 6, 5, 4, 3, 2, 1, 0};
static const char *const diff_opt[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t diff_val[] = {7, 6, 5, 4, 3, 2, 1, 0};
static const char *const hard_opt[] = {"Easy", "Normal", "Hard", "Hardest"};
static const uint16_t hard_val[] = {0x18, 0x10, 0x08, 0};
static const char *const lives_opt[] = {"1", "2", "3", "4"};
static const uint16_t lives_val[] = {0, 3, 2, 1};
static const char *const onoff[] = {"Off", "On"};
static const uint16_t demo_val[] = {0x20, 0}, cont_val[] = {0x40, 0}, two_val[] = {0x40, 0}, free_val[] = {4, 0}, test_val[] = {0x80, 0};
static const char *const play_opt[] = {"1", "2", "3", "4"};
static const uint16_t play_val[] = {0x40, 0xc0, 0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the enemies are.", 1, 3, 8, 0x07, diff_opt, diff_val},
    {"Difficulty 2", "A second scale beside the first.", 1, 1, 4, 0x18, hard_opt, hard_val},
    {"Lives", "Lives a credit gives.", 2, 1, 4, 0x03, lives_opt, lives_val},
    {"Players", "How many can play at once.", 1, 3, 4, 0xc0, play_opt, play_val},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, onoff, demo_val},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, onoff, cont_val},
    {"Free play", "No coins needed.", 2, 0, 2, 0x04, onoff, free_val},
    {"Coins", "Credits a coin gives.", 0, 0, 8, 0x07, coin_opt, coin_a},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, onoff, two_val},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, onoff, test_val},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
