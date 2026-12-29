/*
 * frank-arcade — 1942: its ROMs and switches.
 *
 * After MAME's 1942.cpp (BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cap8.h"

const rom_region_t cap8_regions[R_COUNT] = {
    [R_MAIN] = {"program", 0x20000},
    [R_SOUND] = {"sound program", 0x4000},
    [R_CHARS] = {"characters", 0x2000},
    [R_TILES] = {"background", 0xc000},
    [R_OBJ] = {"sprites", 0x10000},
    [R_PROMS] = {"PROMs", 0x700},
};

static const rom_file_t g1942_files[] = {
    {"srb-03.m3", 0x4000, 0xd9dafcc3, R_MAIN, 0, 1, 0, 0x0},
    {"srb-04.m4", 0x4000, 0xda0cf924, R_MAIN, 0, 1, 0, 0x4000},
    {"srb-05.m5", 0x4000, 0xd102911c, R_MAIN, 0, 1, 0, 0x10000},
    {"srb-06.m6", 0x2000, 0x466f8248, R_MAIN, 0, 1, 0, 0x14000},
    {"srb-07.m7", 0x4000, 0x0d31038c, R_MAIN, 0, 1, 0, 0x18000},
    {"sr-01.c11", 0x4000, 0xbd87f06b, R_SOUND, 0, 1, 0, 0x0},
    {"sr-02.f2", 0x2000, 0x6ebca191, R_CHARS, 0, 1, 0, 0x0},
    {"sr-08.a1", 0x2000, 0x3884d9eb, R_TILES, 0, 1, 0, 0x0},
    {"sr-09.a2", 0x2000, 0x999cf6e0, R_TILES, 0, 1, 0, 0x2000},
    {"sr-10.a3", 0x2000, 0x8edb273a, R_TILES, 0, 1, 0, 0x4000},
    {"sr-11.a4", 0x2000, 0x3a2726c3, R_TILES, 0, 1, 0, 0x6000},
    {"sr-12.a5", 0x2000, 0x1bd3d8bb, R_TILES, 0, 1, 0, 0x8000},
    {"sr-13.a6", 0x2000, 0x658f02c4, R_TILES, 0, 1, 0, 0xa000},
    {"sr-14.l1", 0x4000, 0x2528bec6, R_OBJ, 0, 1, 0, 0x0},
    {"sr-15.l2", 0x4000, 0xf89287aa, R_OBJ, 0, 1, 0, 0x4000},
    {"sr-16.n1", 0x4000, 0x024418f8, R_OBJ, 0, 1, 0, 0x8000},
    {"sr-17.n2", 0x4000, 0xe2c7e489, R_OBJ, 0, 1, 0, 0xc000},
    {"sb-5.e8", 0x100, 0x93ab8153, R_PROMS, 0, 1, 0, 0x0},
    {"sb-6.e9", 0x100, 0x8ab44f7d, R_PROMS, 0, 1, 0, 0x100},
    {"sb-7.e10", 0x100, 0xf4ade9a4, R_PROMS, 0, 1, 0, 0x200},
    {"sb-0.f1", 0x100, 0x6047d91b, R_PROMS, 0, 1, 0, 0x300},
    {"sb-4.d6", 0x100, 0x4858968d, R_PROMS, 0, 1, 0, 0x400},
    {"sb-8.k3", 0x100, 0xf6fad943, R_PROMS, 0, 1, 0, 0x500},
    {"sb-1.k6", 0x100, 0x712ac508, R_PROMS, 0, 1, 0, 0x600},
};

static const rom_file_t g1942a_files[] = {
    {"sra-03.m3", 0x4000, 0x40201bab, R_MAIN, 0, 1, 0, 0x0},
    {"sr-04.m4", 0x4000, 0xa60ac644, R_MAIN, 0, 1, 0, 0x4000},
    {"sr-05.m5", 0x4000, 0x835f7b24, R_MAIN, 0, 1, 0, 0x10000},
    {"sr-06.m6", 0x2000, 0x821c6481, R_MAIN, 0, 1, 0, 0x14000},
    {"sr-07.m7", 0x4000, 0x5df525e1, R_MAIN, 0, 1, 0, 0x18000},
    {"sr-01.c11", 0x4000, 0xbd87f06b, R_SOUND, 0, 1, 0, 0x0},
    {"sr-02.f2", 0x2000, 0x6ebca191, R_CHARS, 0, 1, 0, 0x0},
    {"sr-08.a1", 0x2000, 0x3884d9eb, R_TILES, 0, 1, 0, 0x0},
    {"sr-09.a2", 0x2000, 0x999cf6e0, R_TILES, 0, 1, 0, 0x2000},
    {"sr-10.a3", 0x2000, 0x8edb273a, R_TILES, 0, 1, 0, 0x4000},
    {"sr-11.a4", 0x2000, 0x3a2726c3, R_TILES, 0, 1, 0, 0x6000},
    {"sr-12.a5", 0x2000, 0x1bd3d8bb, R_TILES, 0, 1, 0, 0x8000},
    {"sr-13.a6", 0x2000, 0x658f02c4, R_TILES, 0, 1, 0, 0xa000},
    {"sr-14.l1", 0x4000, 0x2528bec6, R_OBJ, 0, 1, 0, 0x0},
    {"sr-15.l2", 0x4000, 0xf89287aa, R_OBJ, 0, 1, 0, 0x4000},
    {"sr-16.n1", 0x4000, 0x024418f8, R_OBJ, 0, 1, 0, 0x8000},
    {"sr-17.n2", 0x4000, 0xe2c7e489, R_OBJ, 0, 1, 0, 0xc000},
    {"sb-5.e8", 0x100, 0x93ab8153, R_PROMS, 0, 1, 0, 0x0},
    {"sb-6.e9", 0x100, 0x8ab44f7d, R_PROMS, 0, 1, 0, 0x100},
    {"sb-7.e10", 0x100, 0xf4ade9a4, R_PROMS, 0, 1, 0, 0x200},
    {"sb-0.f1", 0x100, 0x6047d91b, R_PROMS, 0, 1, 0, 0x300},
    {"sb-4.d6", 0x100, 0x4858968d, R_PROMS, 0, 1, 0, 0x400},
    {"sb-8.k3", 0x100, 0xf6fad943, R_PROMS, 0, 1, 0, 0x500},
    {"sb-1.k6", 0x100, 0x712ac508, R_PROMS, 0, 1, 0, 0x600},
};

static const rom_file_t g1942b_files[] = {
    {"sr-03.m3", 0x4000, 0x612975f2, R_MAIN, 0, 1, 0, 0x0},
    {"sr-04.m4", 0x4000, 0xa60ac644, R_MAIN, 0, 1, 0, 0x4000},
    {"sr-05.m5", 0x4000, 0x835f7b24, R_MAIN, 0, 1, 0, 0x10000},
    {"sr-06.m6", 0x2000, 0x821c6481, R_MAIN, 0, 1, 0, 0x14000},
    {"sr-07.m7", 0x4000, 0x5df525e1, R_MAIN, 0, 1, 0, 0x18000},
    {"sr-01.c11", 0x4000, 0xbd87f06b, R_SOUND, 0, 1, 0, 0x0},
    {"sr-02.f2", 0x2000, 0x6ebca191, R_CHARS, 0, 1, 0, 0x0},
    {"sr-08.a1", 0x2000, 0x3884d9eb, R_TILES, 0, 1, 0, 0x0},
    {"sr-09.a2", 0x2000, 0x999cf6e0, R_TILES, 0, 1, 0, 0x2000},
    {"sr-10.a3", 0x2000, 0x8edb273a, R_TILES, 0, 1, 0, 0x4000},
    {"sr-11.a4", 0x2000, 0x3a2726c3, R_TILES, 0, 1, 0, 0x6000},
    {"sr-12.a5", 0x2000, 0x1bd3d8bb, R_TILES, 0, 1, 0, 0x8000},
    {"sr-13.a6", 0x2000, 0x658f02c4, R_TILES, 0, 1, 0, 0xa000},
    {"sr-14.l1", 0x4000, 0x2528bec6, R_OBJ, 0, 1, 0, 0x0},
    {"sr-15.l2", 0x4000, 0xf89287aa, R_OBJ, 0, 1, 0, 0x4000},
    {"sr-16.n1", 0x4000, 0x024418f8, R_OBJ, 0, 1, 0, 0x8000},
    {"sr-17.n2", 0x4000, 0xe2c7e489, R_OBJ, 0, 1, 0, 0xc000},
    {"sb-5.e8", 0x100, 0x93ab8153, R_PROMS, 0, 1, 0, 0x0},
    {"sb-6.e9", 0x100, 0x8ab44f7d, R_PROMS, 0, 1, 0, 0x100},
    {"sb-7.e10", 0x100, 0xf4ade9a4, R_PROMS, 0, 1, 0, 0x200},
    {"sb-0.f1", 0x100, 0x6047d91b, R_PROMS, 0, 1, 0, 0x300},
    {"sb-4.d6", 0x100, 0x4858968d, R_PROMS, 0, 1, 0, 0x400},
    {"sb-8.k3", 0x100, 0xf6fad943, R_PROMS, 0, 1, 0, 0x500},
    {"sb-1.k6", 0x100, 0x712ac508, R_PROMS, 0, 1, 0, 0x600},
};

static const rom_file_t g1942w_files[] = {
    {"sw-03.m3", 0x4000, 0xafd79770, R_MAIN, 0, 1, 0, 0x0},
    {"sw-04.m4", 0x4000, 0x933d9910, R_MAIN, 0, 1, 0, 0x4000},
    {"sw-05.m5", 0x4000, 0xe9a71bb6, R_MAIN, 0, 1, 0, 0x10000},
    {"sw-06.m6", 0x2000, 0x466f8248, R_MAIN, 0, 1, 0, 0x14000},
    {"sw-07.m7", 0x4000, 0xec41655e, R_MAIN, 0, 1, 0, 0x18000},
    {"sr-01.c11", 0x4000, 0xbd87f06b, R_SOUND, 0, 1, 0, 0x0},
    {"sw-02.f2", 0x2000, 0xf8e9ada2, R_CHARS, 0, 1, 0, 0x0},
    {"sr-08.a1", 0x2000, 0x3884d9eb, R_TILES, 0, 1, 0, 0x0},
    {"sr-09.a2", 0x2000, 0x999cf6e0, R_TILES, 0, 1, 0, 0x2000},
    {"sr-10.a3", 0x2000, 0x8edb273a, R_TILES, 0, 1, 0, 0x4000},
    {"sr-11.a4", 0x2000, 0x3a2726c3, R_TILES, 0, 1, 0, 0x6000},
    {"sr-12.a5", 0x2000, 0x1bd3d8bb, R_TILES, 0, 1, 0, 0x8000},
    {"sr-13.a6", 0x2000, 0x658f02c4, R_TILES, 0, 1, 0, 0xa000},
    {"sr-14.l1", 0x4000, 0x2528bec6, R_OBJ, 0, 1, 0, 0x0},
    {"sr-15.l2", 0x4000, 0xf89287aa, R_OBJ, 0, 1, 0, 0x4000},
    {"sr-16.n1", 0x4000, 0x024418f8, R_OBJ, 0, 1, 0, 0x8000},
    {"sr-17.n2", 0x4000, 0xe2c7e489, R_OBJ, 0, 1, 0, 0xc000},
    {"sb-5.e8", 0x100, 0x93ab8153, R_PROMS, 0, 1, 0, 0x0},
    {"sb-6.e9", 0x100, 0x8ab44f7d, R_PROMS, 0, 1, 0, 0x100},
    {"sb-7.e10", 0x100, 0xf4ade9a4, R_PROMS, 0, 1, 0, 0x200},
    {"sb-0.f1", 0x100, 0x6047d91b, R_PROMS, 0, 1, 0, 0x300},
    {"sb-4.d6", 0x100, 0x4858968d, R_PROMS, 0, 1, 0, 0x400},
    {"sb-8.k3", 0x100, 0xf6fad943, R_PROMS, 0, 1, 0, 0x500},
    {"sb-1.k6", 0x100, 0x712ac508, R_PROMS, 0, 1, 0, 0x600},
};

const rom_set_t cap8_sets[] = {
    {"1942", GAME_TITLE, "World, revision B", g1942_files, sizeof g1942_files / sizeof *g1942_files},
    {"1942a", GAME_TITLE, "Revision A", g1942a_files, sizeof g1942a_files / sizeof *g1942a_files},
    {"1942b", GAME_TITLE, "First version", g1942b_files, sizeof g1942b_files / sizeof *g1942b_files},
    {"1942w", GAME_TITLE, "Williams, revision B", g1942w_files, sizeof g1942w_files / sizeof *g1942w_files},
};
_Static_assert(sizeof cap8_sets / sizeof *cap8_sets == GAME_SETS, "GAME_SETS");

static const char *const onoff[] = {"Off", "On"};
static const char *const lives_opt[] = {"1", "2", "3", "5"};
static const uint16_t lives_val[] = {0x80, 0x40, 0xc0, 0x00};
static const char *const bonus_opt[] = {"20K, each 80K", "20K, each 100K", "30K, each 80K", "30K, each 100K"};
static const uint16_t bonus_val[] = {0x30, 0x20, 0x10, 0x00};
static const char *const diff_opt[] = {"Easy", "Normal", "Difficult", "Very difficult"};
static const uint16_t diff_val[] = {0x40, 0x60, 0x20, 0x00};
static const char *const coin_opt[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 4 credits", "2 coins 1 credit", "2 coins 3 credits", "3 coins 1 credit", "4 coins 1 credit", "Free play"};
static const uint16_t coin_val[] = {7, 6, 5, 4, 3, 2, 1, 0};
static const uint16_t test_val[] = {0x08, 0x00};

const machine_dip_t cap8_dips[] = {
    {"Lives", "Planes to a credit.", 0, 2, 4, 0xc0, lives_opt, lives_val},
    {"Extra lives", "The points that give one.", 0, 0, 4, 0x30, bonus_opt, bonus_val},
    {"Difficulty", "How hard the game is.", 1, 1, 4, 0x60, diff_opt, diff_val},
    {"Coin slot 1", "Credits a coin gives.", 0, 0, 8, 0x07, coin_opt, coin_val},
    {"Coin slot 2", "Credits a coin gives.", 1, 0, 8, 0x07, coin_opt, coin_val},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 1, 0, 2, 0x08, onoff, test_val},
};
_Static_assert(sizeof cap8_dips / sizeof *cap8_dips == GAME_DIPS, "GAME_DIPS");
