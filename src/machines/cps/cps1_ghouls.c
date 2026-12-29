/*
 * frank-arcade — Ghouls'n Ghosts on the CPS-1 board: its ROMs and switches.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* (the program is little-endian words: turned round in cps1_init) */
static const rom_file_t ghouls_files[] = {
    {"dme_29.10h", 0x20000, 0x166a58a2, R_MAIN, 0, 1, 1, 0x1},
    {"dme_30.10j", 0x20000, 0x7ac8407a, R_MAIN, 0, 1, 1, 0x0},
    {"dme_27.9h", 0x20000, 0xf734b2be, R_MAIN, 0, 1, 1, 0x40001},
    {"dme_28.9j", 0x20000, 0x03d3e714, R_MAIN, 0, 1, 1, 0x40000},
    {"dm-17.7j", 0x80000, 0x3ea1b0f2, R_MAIN, 0, 1, 0, 0x80000},
    {"dm-05.3a", 0x80000, 0x0ba9c0b0, R_GFX, 0, 2, 6, 0x0},
    {"dm-07.3f", 0x80000, 0x5d760ab9, R_GFX, 0, 2, 6, 0x2},
    {"dm-06.3c", 0x80000, 0x4ba90b59, R_GFX, 0, 2, 6, 0x4},
    {"dm-08.3g", 0x80000, 0x4bdee9de, R_GFX, 0, 2, 6, 0x6},
    {"09.4a", 0x10000, 0xae24bb19, R_GFX, 0, 1, 7, 0x200000},
    {"18.7a", 0x10000, 0xd34e271a, R_GFX, 0, 1, 7, 0x200001},
    {"13.4e", 0x10000, 0x3f70dd37, R_GFX, 0, 1, 7, 0x200002},
    {"22.7e", 0x10000, 0x7e69e2e6, R_GFX, 0, 1, 7, 0x200003},
    {"11.4c", 0x10000, 0x37c9b6c6, R_GFX, 0, 1, 7, 0x200004},
    {"20.7c", 0x10000, 0x2f1345b4, R_GFX, 0, 1, 7, 0x200005},
    {"15.4g", 0x10000, 0x3c2a212a, R_GFX, 0, 1, 7, 0x200006},
    {"24.7g", 0x10000, 0x889aac05, R_GFX, 0, 1, 7, 0x200007},
    {"10.4b", 0x10000, 0xbcc0f28c, R_GFX, 0, 1, 7, 0x280000},
    {"19.7b", 0x10000, 0x2a40166a, R_GFX, 0, 1, 7, 0x280001},
    {"14.4f", 0x10000, 0x20f85c03, R_GFX, 0, 1, 7, 0x280002},
    {"23.7f", 0x10000, 0x8426144b, R_GFX, 0, 1, 7, 0x280003},
    {"12.4d", 0x10000, 0xda088d61, R_GFX, 0, 1, 7, 0x280004},
    {"21.7d", 0x10000, 0x17e11df0, R_GFX, 0, 1, 7, 0x280005},
    {"16.4h", 0x10000, 0xf187ba1c, R_GFX, 0, 1, 7, 0x280006},
    {"25.7h", 0x10000, 0x29f79c78, R_GFX, 0, 1, 7, 0x280007},
    {"26.10a", 0x10000, 0x3692f6e5, R_Z80, 0, 1, 0, 0x0},
};

const rom_set_t cps1_sets[] = {
    {"ghouls", GAME_TITLE, "World", ghouls_files, sizeof ghouls_files / sizeof *ghouls_files},
};
_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");

static const char *const opt_0[] = {"1, easiest", "2", "3", "4, normal", "5", "6", "7", "8, hardest"};
static const uint16_t val_0[] = {0x4, 0x5, 0x6, 0x7, 0x3, 0x2, 0x1, 0};
static const char *const opt_1[] = {"3", "4", "5", "6"};
static const uint16_t val_1[] = {0x3, 0x2, 0x1, 0};
static const char *const opt_2[] = {"10,000, 30,000 and every 30,000", "20,000, 50,000 and every 70,000", "30,000, 60,000 and every 70,000", "40,000, 70,000 and every 80,000"};
static const uint16_t val_2[] = {0x20, 0x10, 0x30, 0};
static const char *const opt_3[] = {"Off", "On"};
static const uint16_t val_3[] = {0, 0x20};
static const uint16_t val_4[] = {0, 0x40};
static const char *const opt_4[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits", "1 coin 6 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t val_5[] = {0x7, 0x6, 0x5, 0x4, 0x3, 0x2, 0x1, 0};
static const uint16_t val_6[] = {0x38, 0x30, 0x28, 0x20, 0x18, 0x10, 0x8, 0};
static const uint16_t val_7[] = {0x80, 0};
const machine_dip_t cps1_dips[] = {
    {"Difficulty", "How hard the game is.", 1, 1, 8, 0x07, opt_0, val_0},
    {"Lives", "Lives a credit gives.", 2, 0, 4, 0x03, opt_1, val_1},
    {"Bonus life", "Points a life is given for.", 1, 2, 4, 0x30, opt_2, val_2},
    {"Demo sounds", "Sound while nobody plays.", 2, 1, 2, 0x20, opt_3, val_3},
    {"Continue", "A lost game can be gone on with, for a coin.", 2, 1, 2, 0x40, opt_3, val_4},
    {"Coin slot 1", "Credits a coin gives.", 0, 0, 8, 0x07, opt_4, val_5},
    {"Coin slot 2", "Credits a coin gives.", 0, 0, 8, 0x38, opt_4, val_6},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x80, opt_3, val_7},
};
_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");
