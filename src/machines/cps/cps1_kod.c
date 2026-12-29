/*
 * frank-arcade — The King of Dragons on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t kod_files[] = {
    {"kde_30a.11e", 0x20000, 0xfcb5efe2, R_MAIN, 0, 1, 1, 0x1},
    {"kde_37a.11f", 0x20000, 0xf22e5266, R_MAIN, 0, 1, 1, 0x0},
    {"kde_31a.12e", 0x20000, 0xc710d722, R_MAIN, 0, 1, 1, 0x40001},
    {"kde_38a.12f", 0x20000, 0x57d6ed3a, R_MAIN, 0, 1, 1, 0x40000},
    {"kd_28.9e", 0x20000, 0x9367bcd9, R_MAIN, 0, 1, 1, 0x80001},
    {"kd_35.9f", 0x20000, 0x4ca6a48a, R_MAIN, 0, 1, 1, 0x80000},
    {"kd_29.10e", 0x20000, 0x0360fa72, R_MAIN, 0, 1, 1, 0xc0001},
    {"kd_36a.10f", 0x20000, 0x95a3cef8, R_MAIN, 0, 1, 1, 0xc0000},
    {"kd-5m.4a", 0x80000, 0xe45b8701, R_GFX, 0, 2, 6, 0x0},
    {"kd-7m.6a", 0x80000, 0xa7750322, R_GFX, 0, 2, 6, 0x2},
    {"kd-1m.3a", 0x80000, 0x5f74bf78, R_GFX, 0, 2, 6, 0x4},
    {"kd-3m.5a", 0x80000, 0x5e5303bf, R_GFX, 0, 2, 6, 0x6},
    {"kd-6m.4c", 0x80000, 0x113358f3, R_GFX, 0, 2, 6, 0x200000},
    {"kd-8m.6c", 0x80000, 0x38853c44, R_GFX, 0, 2, 6, 0x200002},
    {"kd-2m.3c", 0x80000, 0x9ef36604, R_GFX, 0, 2, 6, 0x200004},
    {"kd-4m.5c", 0x80000, 0x402b9b4f, R_GFX, 0, 2, 6, 0x200006},
    {"kd_9.12a", 0x10000, 0xbac6ec26, R_Z80, 0, 1, 0, 0x0},
    {"kd_18.11c", 0x20000, 0x4c63181d, R_OKI, 0, 1, 0, 0x0},
    {"kd_19.12c", 0x20000, 0x92941b80, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"kod", GAME_TITLE, "World, 5 August 1991", kod_files, sizeof kod_files / sizeof *kod_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const opt_0[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t val_0[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const char *const opt_1[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
static const uint16_t val_1[] = {0x30, 0x38, 0x28, 0x20, 0x18, 0x10, 0x8, 0};
static const char *const opt_2[] = {"80,000 and every 400,000", "160,000 and every 450,000", "200,000 and every 450,000", "None"};
static const uint16_t val_2[] = {0x80, 0x40, 0xc0, 0};
static const char *const opt_3[] = {"2", "3"};
static const uint16_t val_3[] = {0, 0x10};
static const char *const opt_4[] = {"Off", "On"};
static const uint16_t val_4[] = {0x20, 0};
static const uint16_t val_5[] = {0x40, 0};
static const uint16_t val_6[] = {0x4, 0};
static const char *const opt_5[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits", "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t val_7[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const char *const opt_6[] = {"1", "3"};
static const uint16_t val_8[] = {0, 0x8};
static const uint16_t val_9[] = {0x40, 0};
static const uint16_t val_10[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the game is.", 1, 3, 8, 0x07, opt_0, val_0},
    {"Lives", "Lives a credit gives.", 1, 1, 8, 0x38, opt_1, val_1},
    {"Bonus life", "Points a life is given for.", 1, 2, 4, 0xc0, opt_2, val_2},
    {"Players", "How many can play at once.", 0, 1, 2, 0x10, opt_3, val_3},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, opt_4, val_4},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, opt_4, val_5},
    {"Free play", "No coins needed.", 2, 0, 2, 0x04, opt_4, val_6},
    {"Coins", "Credits a coin gives.", 0, 0, 8, 0x07, opt_5, val_7},
    {"Coin slots", "One for all, or each player their own.", 0, 1, 2, 0x08, opt_6, val_8},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, opt_4, val_9},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, opt_4, val_10},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
