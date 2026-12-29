/*
 * frank-arcade — Mercs on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t mercs_files[] = {
    {"so2_30e.11f", 0x20000, 0xe17f9bf7, R_MAIN, 0, 1, 1, 0x1},
    {"so2_35e.11h", 0x20000, 0x78e63575, R_MAIN, 0, 1, 1, 0x0},
    {"so2_31e.12f", 0x20000, 0x51204d36, R_MAIN, 0, 1, 1, 0x40001},
    {"so2_36e.12h", 0x20000, 0x9cfba8b4, R_MAIN, 0, 1, 1, 0x40000},
    {"so2-32m.8h", 0x80000, 0x2eb5cf0c, R_MAIN, 0, 1, 0, 0x80000},
    {"so2-6m.8a", 0x80000, 0xaa6102af, R_GFX, 0, 2, 6, 0x0},
    {"so2-8m.10a", 0x80000, 0x839e6869, R_GFX, 0, 2, 6, 0x2},
    {"so2-2m.4a", 0x80000, 0x597c2875, R_GFX, 0, 2, 6, 0x4},
    {"so2-4m.6a", 0x80000, 0x912a9ca0, R_GFX, 0, 2, 6, 0x6},
    {"so2_24.7d", 0x20000, 0x3f254efe, R_GFX, 0, 1, 7, 0x200000},
    {"so2_14.7c", 0x20000, 0xf5a8905e, R_GFX, 0, 1, 7, 0x200001},
    {"so2_26.9d", 0x20000, 0xf3aa5a4a, R_GFX, 0, 1, 7, 0x200002},
    {"so2_16.9c", 0x20000, 0xb43cd1a8, R_GFX, 0, 1, 7, 0x200003},
    {"so2_20.3d", 0x20000, 0x8ca751a3, R_GFX, 0, 1, 7, 0x200004},
    {"so2_10.3c", 0x20000, 0xe9f569fd, R_GFX, 0, 1, 7, 0x200005},
    {"so2_22.5d", 0x20000, 0xfce9a377, R_GFX, 0, 1, 7, 0x200006},
    {"so2_12.5c", 0x20000, 0xb7df8a06, R_GFX, 0, 1, 7, 0x200007},
    {"so2_09.12b", 0x10000, 0xd09d7c7a, R_Z80, 0, 1, 0, 0x0},
    {"so2_18.11c", 0x20000, 0xbbea1643, R_OKI, 0, 1, 0, 0x0},
    {"so2_19.12c", 0x20000, 0xac58aa71, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"mercs", GAME_TITLE, "World, 2 March 1990", mercs_files, sizeof mercs_files / sizeof *mercs_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const opt_0[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t val_0[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const char *const opt_1[] = {"2", "3"};
static const uint16_t val_1[] = {0, 0x10};
static const char *const opt_2[] = {"Off", "On"};
static const uint16_t val_2[] = {0x20, 0};
static const uint16_t val_3[] = {0x40, 0};
static const char *const opt_3[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits", "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t val_4[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const char *const opt_4[] = {"1", "3"};
static const uint16_t val_5[] = {0, 0x8};
static const uint16_t val_6[] = {0x40, 0};
static const uint16_t val_7[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the game is.", 1, 3, 8, 0x07, opt_0, val_0},
    {"Players", "How many can play at once.", 1, 1, 2, 0x10, opt_1, val_1},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, opt_2, val_2},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, opt_2, val_3},
    {"Coins", "Credits a coin gives.", 0, 0, 8, 0x07, opt_3, val_4},
    {"Coin slots", "One for all, or each player their own.", 1, 1, 2, 0x08, opt_4, val_5},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, opt_2, val_6},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, opt_2, val_7},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
