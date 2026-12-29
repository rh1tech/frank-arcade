/*
 * frank-arcade — 1941: Counter Attack on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t g1941_files[] = {
    {"41em_30.11f", 0x20000, 0x4249ec61, R_MAIN, 0, 1, 1, 0x1},
    {"41em_35.11h", 0x20000, 0xddbee5eb, R_MAIN, 0, 1, 1, 0x0},
    {"41em_31.12f", 0x20000, 0x584e88e5, R_MAIN, 0, 1, 1, 0x40001},
    {"41em_36.12h", 0x20000, 0x3cfc31d0, R_MAIN, 0, 1, 1, 0x40000},
    {"41-32m.8h", 0x80000, 0x4e9648ca, R_MAIN, 0, 1, 0, 0x80000},
    {"41-5m.7a", 0x80000, 0x01d1cb11, R_GFX, 0, 2, 6, 0x0},
    {"41-7m.9a", 0x80000, 0xaeaa3509, R_GFX, 0, 2, 6, 0x2},
    {"41-1m.3a", 0x80000, 0xff77985a, R_GFX, 0, 2, 6, 0x4},
    {"41-3m.5a", 0x80000, 0x983be58f, R_GFX, 0, 2, 6, 0x6},
    {"41_9.12b", 0x10000, 0x0f9d8527, R_Z80, 0, 1, 0, 0x0},
    {"41_18.11c", 0x20000, 0xd1f15aeb, R_OKI, 0, 1, 0, 0x0},
    {"41_19.12c", 0x20000, 0x15aec3a6, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"1941", GAME_TITLE, "World, 27 February 1990", g1941_files, sizeof g1941_files / sizeof *g1941_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const opt_0[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t val_0[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const char *const opt_1[] = {"3 Bars", "4 Bars"};
static const uint16_t val_1[] = {0x80, 0};
static const char *const opt_2[] = {"More Slowly", "Slowly", "Quickly", "More Quickly"};
static const uint16_t val_2[] = {0x18, 0x10, 0x8, 0};
static const char *const opt_3[] = {"Very Slow", "Slow", "Fast", "Very Fast"};
static const uint16_t val_3[] = {0x60, 0x40, 0x20, 0};
static const char *const opt_4[] = {"Off", "On"};
static const uint16_t val_4[] = {0x20, 0};
static const uint16_t val_5[] = {0x40, 0};
static const uint16_t val_6[] = {0x4, 0};
static const char *const opt_5[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits", "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t val_7[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const uint16_t val_8[] = {0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 0x8, 0};
static const uint16_t val_9[] = {0x40, 0};
static const uint16_t val_10[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the game is.", 1, 3, 8, 0x07, opt_0, val_0},
    {"Vitality", "What a plane starts with.", 1, 0, 2, 0x80, opt_1, val_1},
    {"Level timer", "How soon the game gets harder.", 1, 0, 4, 0x18, opt_2, val_2},
    {"Bullet speed", "The enemies' bullets.", 1, 0, 4, 0x60, opt_3, val_3},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, opt_4, val_4},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, opt_4, val_5},
    {"Free play", "No coins needed.", 2, 0, 2, 0x04, opt_4, val_6},
    {"Coin slot 1", "Credits a coin gives.", 0, 0, 8, 0x07, opt_5, val_7},
    {"Coin slot 2", "Credits a coin gives.", 0, 0, 8, 0x38, opt_5, val_8},
    {"2 coins to start", "Two for a new game, one to continue.", 0, 0, 2, 0x40, opt_4, val_9},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, opt_4, val_10},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
