/*
 * frank-arcade — Street Fighter II' Champion Edition on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t sf2ceua_files[] = {
    {"s92u_23a.8f", 0x80000, 0xac44415b, R_MAIN, 0, 1, 0, 0x0},
    {"s92_22a.7f", 0x80000, 0x99f1cca4, R_MAIN, 0, 1, 0, 0x80000},
    {"s92_21a.6f", 0x80000, 0x925a7877, R_MAIN, 0, 1, 0, 0x100000},
    {"s92-1m.3a", 0x80000, 0x03b0d852, R_GFX, 0, 2, 6, 0x0},
    {"s92-3m.5a", 0x80000, 0x840289ec, R_GFX, 0, 2, 6, 0x2},
    {"s92-2m.4a", 0x80000, 0xcdb5f027, R_GFX, 0, 2, 6, 0x4},
    {"s92-4m.6a", 0x80000, 0xe2799472, R_GFX, 0, 2, 6, 0x6},
    {"s92-5m.7a", 0x80000, 0xba8a2761, R_GFX, 0, 2, 6, 0x200000},
    {"s92-7m.9a", 0x80000, 0xe584bfb5, R_GFX, 0, 2, 6, 0x200002},
    {"s92-6m.8a", 0x80000, 0x21e3f87d, R_GFX, 0, 2, 6, 0x200004},
    {"s92-8m.10a", 0x80000, 0xbefc47df, R_GFX, 0, 2, 6, 0x200006},
    {"s92-10m.3c", 0x80000, 0x960687d5, R_GFX, 0, 2, 6, 0x400000},
    {"s92-12m.5c", 0x80000, 0x978ecd18, R_GFX, 0, 2, 6, 0x400002},
    {"s92-11m.4c", 0x80000, 0xd6ec9a0a, R_GFX, 0, 2, 6, 0x400004},
    {"s92-13m.6c", 0x80000, 0xed2c67f6, R_GFX, 0, 2, 6, 0x400006},
    {"s92_09.11a", 0x10000, 0x08f6b60e, R_Z80, 0, 1, 0, 0x0},
    {"s92_18.11c", 0x20000, 0x7f162009, R_OKI, 0, 1, 0, 0x0},
    {"s92_19.12c", 0x20000, 0xbeade53f, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"sf2ceua", GAME_TITLE, "USA, 13 March 1992", sf2ceua_files, sizeof sf2ceua_files / sizeof *sf2ceua_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const coin_opt[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits",
                                       "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t coin_a[] = {7, 6, 5, 4, 3, 2, 1, 0}, coin_b[] = {0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 0x08, 0};
static const char *const diff_opt[] = {"0, easiest", "1", "2", "3, normal", "4", "5", "6", "7, hardest"};
static const uint16_t diff_val[] = {7, 6, 5, 4, 3, 2, 1, 0};
static const char *const onoff[] = {"Off", "On"};
static const uint16_t demo_val[] = {0x20, 0}, cont_val[] = {0x40, 0}, two_val[] = {0x40, 0}, free_val[] = {4, 0}, test_val[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the computer's fighters are.", 1, 3, 8, 0x07, diff_opt, diff_val},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, onoff, demo_val},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, onoff, cont_val},
    {"Free play", "No coins needed.", 2, 0, 2, 0x04, onoff, free_val},
    {"Coin slot 1", "Credits a coin gives.", 0, 0, 8, 0x07, coin_opt, coin_a},
    {"Coin slot 2", "Credits a coin gives.", 0, 0, 8, 0x38, coin_opt, coin_b},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, onoff, two_val},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, onoff, test_val},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
