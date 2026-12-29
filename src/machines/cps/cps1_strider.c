/*
 * frank-arcade — Strider on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t strider_files[] = {
    {"30.11f", 0x20000, 0xda997474, R_MAIN, 0, 1, 1, 0x1},
    {"35.11h", 0x20000, 0x5463aaa3, R_MAIN, 0, 1, 1, 0x0},
    {"31.12f", 0x20000, 0xd20786db, R_MAIN, 0, 1, 1, 0x40001},
    {"36.12h", 0x20000, 0x21aa2863, R_MAIN, 0, 1, 1, 0x40000},
    {"st-14.8h", 0x80000, 0x9b3cfc08, R_MAIN, 0, 1, 0, 0x80000},
    {"st-2.8a", 0x80000, 0x4eee9aea, R_GFX, 0, 2, 6, 0x0},
    {"st-11.10a", 0x80000, 0x2d7f21e4, R_GFX, 0, 2, 6, 0x2},
    {"st-5.4a", 0x80000, 0x7705aa46, R_GFX, 0, 2, 6, 0x4},
    {"st-9.6a", 0x80000, 0x5b18b722, R_GFX, 0, 2, 6, 0x6},
    {"st-1.7a", 0x80000, 0x005f000b, R_GFX, 0, 2, 6, 0x200000},
    {"st-10.9a", 0x80000, 0xb9441519, R_GFX, 0, 2, 6, 0x200002},
    {"st-4.3a", 0x80000, 0xb7d04e8b, R_GFX, 0, 2, 6, 0x200004},
    {"st-8.5a", 0x80000, 0x6b4713b4, R_GFX, 0, 2, 6, 0x200006},
    {"09.12b", 0x10000, 0x2ed403bc, R_Z80, 0, 1, 0, 0x0},
    {"18.11c", 0x20000, 0x4386bc80, R_OKI, 0, 1, 0, 0x0},
    {"19.12c", 0x20000, 0x444536d7, R_OKI, 0, 1, 0, 0x20000},
};

const rom_set_t cps1_sets[] = {
    {"strider", GAME_TITLE, "USA, B-Board 89624B-2", strider_files, sizeof strider_files / sizeof *strider_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const opt_0[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t val_0[] = {0x4, 0x5, 0x6, 0x7, 0x3, 0x2, 0x1, 0};
static const char *const opt_1[] = {"2", "3", "4", "5"};
static const uint16_t val_1[] = {0, 0x3, 0x2, 0x1};
static const char *const opt_2[] = {"20,000, 40,000 then every 60,000", "30,000, 50,000 then every 70,000", "20,000 & 60,000 only", "30,000 & 60,000 only"};
static const uint16_t val_2[] = {0x30, 0x20, 0x10, 0};
static const char *const opt_3[] = {"-3", "-1", "None"};
static const uint16_t val_3[] = {0xc0, 0, 0x80};
static const char *const opt_4[] = {"Off", "On"};
static const uint16_t val_4[] = {0, 0x20};
static const uint16_t val_5[] = {0, 0x40};
static const uint16_t val_6[] = {0x8, 0};
static const char *const opt_5[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits", "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t val_7[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const uint16_t val_8[] = {0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 0x8, 0};
static const uint16_t val_9[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the game is.", 1, 1, 8, 0x07, opt_0, val_0},
    {"Lives", "Lives a credit gives.", 2, 1, 4, 0x03, opt_1, val_1},
    {"Bonus life", "Points a life is given for.", 1, 3, 4, 0x30, opt_2, val_2},
    {"After a lost life", "How much easier it gets.", 1, 2, 3, 0xc0, opt_3, val_3},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, opt_4, val_4},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, opt_4, val_5},
    {"Free play", "No coins needed.", 2, 0, 2, 0x08, opt_4, val_6},
    {"Coin slot 1", "Credits a coin gives.", 0, 0, 8, 0x07, opt_5, val_7},
    {"Coin slot 2", "Credits a coin gives.", 0, 0, 8, 0x38, opt_5, val_8},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, opt_4, val_9},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
