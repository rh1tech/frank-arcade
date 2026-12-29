/*
 * frank-arcade — Knights of the Round on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t knights_files[] = {
    {"kr_23e.8f", 0x80000, 0x1b3997eb, R_MAIN, 0, 1, 0, 0x0},
    {"kr_22.7f", 0x80000, 0xd0b671a9, R_MAIN, 0, 1, 0, 0x80000},
    {"kr-5m.3a", 0x80000, 0x9e36c1a4, R_GFX, 0, 2, 6, 0x0},
    {"kr-7m.5a", 0x80000, 0xc5832cae, R_GFX, 0, 2, 6, 0x2},
    {"kr-1m.4a", 0x80000, 0xf095be2d, R_GFX, 0, 2, 6, 0x4},
    {"kr-3m.6a", 0x80000, 0x179dfd96, R_GFX, 0, 2, 6, 0x6},
    {"kr-6m.7a", 0x80000, 0x1f4298d2, R_GFX, 0, 2, 6, 0x200000},
    {"kr-8m.9a", 0x80000, 0x37fa8751, R_GFX, 0, 2, 6, 0x200002},
    {"kr-2m.8a", 0x80000, 0x0200bc3d, R_GFX, 0, 2, 6, 0x200004},
    {"kr-4m.10a", 0x80000, 0x0bb2b4e7, R_GFX, 0, 2, 6, 0x200006},
    {"kr_09.11a", 0x10000, 0x5e44d9ee, R_Z80, 0, 1, 0, 0x0},
    {"kr_18.11c", 0x20000, 0xda69d15f, R_OKI, 0, 1, 0, 0x0},
    {"kr_19.12c", 0x20000, 0xbfc654e9, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"knights", GAME_TITLE, "World, 27 November 1991", knights_files, sizeof knights_files / sizeof *knights_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const opt_0[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t val_0[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const uint16_t val_1[] = {0, 0x8, 0x10, 0x38, 0x30, 0x28, 0x20, 0x18};
static const char *const opt_1[] = {"1", "2", "3", "4"};
static const uint16_t val_2[] = {0, 0x3, 0x2, 0x1};
static const char *const opt_2[] = {"2", "3"};
static const uint16_t val_3[] = {0, 0x80};
static const char *const opt_3[] = {"Off", "On"};
static const uint16_t val_4[] = {0x20, 0};
static const uint16_t val_5[] = {0x40, 0};
static const uint16_t val_6[] = {0x4, 0};
static const char *const opt_4[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits", "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t val_7[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const char *const opt_5[] = {"1", "3"};
static const uint16_t val_8[] = {0, 0x40};
static const uint16_t val_9[] = {0x40, 0};
static const uint16_t val_10[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Enemy attacks", "How often the enemies attack.", 1, 3, 8, 0x07, opt_0, val_0},
    {"Enemy power", "How hard they hit.", 1, 3, 8, 0x38, opt_0, val_1},
    {"Lives", "Lives a credit gives.", 2, 1, 4, 0x03, opt_1, val_2},
    {"Players", "How many can play at once.", 1, 1, 2, 0x80, opt_2, val_3},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, opt_3, val_4},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, opt_3, val_5},
    {"Free play", "No coins needed.", 2, 0, 2, 0x04, opt_3, val_6},
    {"Coins", "Credits a coin gives.", 0, 0, 8, 0x07, opt_4, val_7},
    {"Coin slots", "One for all, or each player their own.", 1, 1, 2, 0x40, opt_5, val_8},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, opt_3, val_9},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, opt_3, val_10},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
