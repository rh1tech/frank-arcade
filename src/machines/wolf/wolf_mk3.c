/*
 * frank-arcade — Mortal Kombat 3's ROMs and switches, after MAME's midwunit.cpp (BSD-3-Clause)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wolf.h"

const rom_region_t wolf_regions[R_COUNT] = {
    [R_MAIN] = {"program", 0x100000}, [R_GFX] = {"graphics", GFX_SIZE}, [R_DCS] = {"sound", DCS_SIZE} };

static const rom_file_t files[] = {
    {"l1_mortal_kombat_3_u2_music_spch.u2", 0x100000, 0x5273436f, R_DCS, 0, 1, 0, 0x0},
    {"l1_mortal_kombat_3_u3_music_spch.u3", 0x100000, 0x856fe411, R_DCS, 0, 1, 0, 0x100000},
    {"l1_mortal_kombat_3_u4_music_spch.u4", 0x100000, 0x428a406f, R_DCS, 0, 1, 0, 0x200000},
    {"l1_mortal_kombat_3_u5_music_spch.u5", 0x100000, 0x3b98a09f, R_DCS, 0, 1, 0, 0x300000},
    {"mk321u54.bin", 0x80000, 0x9e344401, R_MAIN, 0, 1, 1, 0x0},
    {"mk321u63.bin", 0x80000, 0x64d34776, R_MAIN, 0, 1, 1, 0x1},
    {"l1_mortal_kombat_3_u133_game_rom.u133", 0x100000, 0x79b94667, R_GFX, 0, 1, 3, 0x0},
    {"l1_mortal_kombat_3_u132_game_rom.u132", 0x100000, 0x13e95228, R_GFX, 0, 1, 3, 0x1},
    {"l1_mortal_kombat_3_u131_game_rom.u131", 0x100000, 0x41001e30, R_GFX, 0, 1, 3, 0x2},
    {"l1_mortal_kombat_3_u130_game_rom.u130", 0x100000, 0x49379dd7, R_GFX, 0, 1, 3, 0x3},
    {"l1_mortal_kombat_3_u129_game_rom.u129", 0x100000, 0xa8b41803, R_GFX, 0, 1, 3, 0x400000},
    {"l1_mortal_kombat_3_u128_game_rom.u128", 0x100000, 0xb410d72f, R_GFX, 0, 1, 3, 0x400001},
    {"l1_mortal_kombat_3_u127_game_rom.u127", 0x100000, 0xbd985be7, R_GFX, 0, 1, 3, 0x400002},
    {"l1_mortal_kombat_3_u126_game_rom.u126", 0x100000, 0xe7c32cf4, R_GFX, 0, 1, 3, 0x400003},
    {"l1_mortal_kombat_3_u125_game_rom.u125", 0x100000, 0x9a52227e, R_GFX, 0, 1, 3, 0x800000},
    {"l1_mortal_kombat_3_u124_game_rom.u124", 0x100000, 0x5c750ebc, R_GFX, 0, 1, 3, 0x800001},
    {"l1_mortal_kombat_3_u123_game_rom.u123", 0x100000, 0xf0ab88a8, R_GFX, 0, 1, 3, 0x800002},
    {"l1_mortal_kombat_3_u122_game_rom.u122", 0x100000, 0x9b87cdac, R_GFX, 0, 1, 3, 0x800003},
    {"l1_mortal_kombat_3_u121_game_rom.u121", 0x100000, 0xb6c6296a, R_GFX, 0, 1, 3, 0xc00000},
    {"l1_mortal_kombat_3_u120_game_rom.u120", 0x100000, 0x8d1ccc3b, R_GFX, 0, 1, 3, 0xc00001},
    {"l1_mortal_kombat_3_u119_game_rom.u119", 0x100000, 0x63215b59, R_GFX, 0, 1, 3, 0xc00002},
    {"l1_mortal_kombat_3_u118_game_rom.u118", 0x100000, 0x8b681e34, R_GFX, 0, 1, 3, 0xc00003},
    {"l1_mortal_kombat_3_u117_game_rom.u117", 0x080000, 0x1ab20377, R_GFX, 0, 1, 3, 0x1000000},
    {"l1_mortal_kombat_3_u116_game_rom.u116", 0x080000, 0xba246ad0, R_GFX, 0, 1, 3, 0x1000001},
    {"l1_mortal_kombat_3_u115_game_rom.u115", 0x080000, 0x3ee8b124, R_GFX, 0, 1, 3, 0x1000002},
    {"l1_mortal_kombat_3_u114_game_rom.u114", 0x080000, 0xa8d99922, R_GFX, 0, 1, 3, 0x1000003},
};

const rom_set_t wolf_sets[WOLF_SETS] = {
    {"mk3", "Mortal Kombat 3", "rev 2.1", files, sizeof files / sizeof *files},
};

static const char *const onoff[] = {"Off", "On"};
static const uint16_t blood_v[] = {0, 0x4000}, viol_v[] = {0, 0x8000}, snd_v[] = {0, 0x1000}, test_v[] = {1, 0},
                      count_v[] = {2, 0}, src_v[] = {0x80, 0}, post_v[] = {0, 0x200};
static const char *const count_o[] = {"One", "Two"}, *const src_o[] = {"Switches", "Game settings"};
static const char *const coin_o[] = {"USA 1", "USA 2", "USA 3", "USA 4", "USA ECA", "Free play", "German 1", "German 2",
                                     "German 3", "French 1", "French 2", "French 3"};
static const uint16_t coin_v[] = {0x7c, 0x3c, 0x5c, 0x1c, 0x6c, 0x0c, 0x74, 0x34, 0x54, 0x78, 0x38, 0x58};
const machine_dip_t wolf_dips[GAME_DIPS] = {
    {"Blood", "Off: no blood.", 0, 1, 2, 0x4000, onoff, blood_v},
    {"Violence", "Off: no fatalities.", 0, 1, 2, 0x8000, onoff, viol_v},
    {"Attract sound", "Sound while nobody plays.", 0, 1, 2, 0x1000, onoff, snd_v},
    {"Coinage from", "Where the price of a game is set: the switches below, or the game's own menu.", 0, 1, 2, 0x80, src_o, src_v},
    {"Coinage", "What a coin gives, when the switches set it.", 0, 0, 12, 0x7c, coin_o, coin_v},
    {"Coin counters", "", 0, 1, 2, 0x02, count_o, count_v},
    {"Power-up test", "The board checks its memory at each start.", 0, 0, 2, 0x200, onoff, post_v},
    {"Test switch", "The board's own menu: settings, tests, records.", 0, 0, 2, 0x01, onoff, test_v},
};
