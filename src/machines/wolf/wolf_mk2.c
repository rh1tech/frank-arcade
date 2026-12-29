/*
 * frank-arcade — Mortal Kombat II's ROMs and switches, after MAME's midtunit.cpp (BSD-3-Clause)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wolf.h"

const rom_region_t wolf_regions[R_COUNT] = {
    [R_MAIN] = {"program", 0x100000}, [R_GFX] = {"graphics", GFX_SIZE}, [R_DCS] = {"sound", DCS_SIZE} };

static const rom_file_t files[] = {
    {"l1_mortal_kombat_ii_sound_rom_u2.u2", 0x80000, 0x5f23d71d, R_DCS, 0, 1, 0, 0x0},
    {"l1_mortal_kombat_ii_sound_rom_u3.u3", 0x80000, 0xd6d92bf9, R_DCS, 0, 1, 0, 0x80000},
    {"l1_mortal_kombat_ii_sound_rom_u4.u4", 0x80000, 0xeebc8e0f, R_DCS, 0, 1, 0, 0x100000},
    {"l1_mortal_kombat_ii_sound_rom_u5.u5", 0x80000, 0x2b0b7961, R_DCS, 0, 1, 0, 0x180000},
    {"l1_mortal_kombat_ii_sound_rom_u6.u6", 0x80000, 0xf694b27f, R_DCS, 0, 1, 0, 0x200000},
    {"l1_mortal_kombat_ii_sound_rom_u7.u7", 0x80000, 0x20387e0a, R_DCS, 0, 1, 0, 0x280000},
    {"l3.1_mortal_kombat_ii_game_rom_uj12.uj12", 0x80000, 0xcf100a75, R_MAIN, 0, 1, 1, 0x0},
    {"l3.1_mortal_kombat_ii_game_rom_ug12.ug12", 0x80000, 0x582c7dfd, R_MAIN, 0, 1, 1, 0x1},
    {"l1_mortal_kombat_ii_game_rom_ug14.ug14", 0x100000, 0x01e73af6, R_GFX, 0, 1, 3, 0x0},
    {"l1_mortal_kombat_ii_game_rom_uj14.uj14", 0x100000, 0xd4985cbb, R_GFX, 0, 1, 3, 0x1},
    {"l1_mortal_kombat_ii_game_rom_ug19.ug19", 0x100000, 0xfec137be, R_GFX, 0, 1, 3, 0x2},
    {"l1_mortal_kombat_ii_game_rom_uj19.uj19", 0x100000, 0x2d763156, R_GFX, 0, 1, 3, 0x3},
    {"l1_mortal_kombat_ii_game_rom_ug16.ug16", 0x100000, 0x8ba6ae18, R_GFX, 0, 1, 3, 0x400000},
    {"l1_mortal_kombat_ii_game_rom_uj16.uj16", 0x100000, 0x39d885b4, R_GFX, 0, 1, 3, 0x400001},
    {"l1_mortal_kombat_ii_game_rom_ug20.ug20", 0x100000, 0x809118c1, R_GFX, 0, 1, 3, 0x400002},
    {"l1_mortal_kombat_ii_game_rom_uj20.uj20", 0x100000, 0xb96824f0, R_GFX, 0, 1, 3, 0x400003},
    {"l1_mortal_kombat_ii_game_rom_ug17.ug17", 0x100000, 0x937d8620, R_GFX, 0, 1, 3, 0x800000},
    {"l1_mortal_kombat_ii_game_rom_uj17.uj17", 0x100000, 0x218de160, R_GFX, 0, 1, 3, 0x800001},
    {"l1_mortal_kombat_ii_game_rom_ug22.ug22", 0x100000, 0x154d53b1, R_GFX, 0, 1, 3, 0x800002},
    {"l1_mortal_kombat_ii_game_rom_uj22.uj22", 0x100000, 0x8891d785, R_GFX, 0, 1, 3, 0x800003},
};

const rom_set_t wolf_sets[WOLF_SETS] = {
    {"mk2", "Mortal Kombat II", "rev L3.1", files, sizeof files / sizeof *files},
};

static const char *const onoff[] = {"Off", "On"};
static const uint16_t blood_v[] = {0, 0x4000}, viol_v[] = {0, 0x8000}, snd_v[] = {0, 0x1000}, test_v[] = {1, 0},
                      count_v[] = {2, 0}, src_v[] = {0x80, 0}, post_v[] = {0, 0x200},
                      low_v[] = {0, 0x2000}, book_v[] = {0, 0x800};
static const char *const count_o[] = {"One", "Two"}, *const src_o[] = {"Switches", "Game settings"};
static const char *const coin_o[] = {"USA 1", "USA 2", "USA 3", "USA 4", "USA ECA", "Free play", "German 1", "German 2",
                                     "German 3", "French 1", "French 2", "French 3"};
static const uint16_t coin_v[] = {0x7c, 0x3c, 0x5c, 0x1c, 0x6c, 0x0c, 0x74, 0x34, 0x54, 0x78, 0x38, 0x58};
const machine_dip_t wolf_dips[GAME_DIPS] = {
    {"Blood", "Off: no blood.", 0, 1, 2, 0x4000, onoff, blood_v},
    {"Violence", "Off: no fatalities.", 0, 1, 2, 0x8000, onoff, viol_v},
    {"Attract sound", "Sound while nobody plays.", 0, 1, 2, 0x1000, onoff, snd_v},
    {"Low blows", "", 0, 1, 2, 0x2000, onoff, low_v},
    {"Comic book offer", "", 0, 1, 2, 0x800, onoff, book_v},
    {"Coinage from", "Where the price of a game is set: the switches below, or the game's own menu.", 0, 1, 2, 0x80, src_o, src_v},
    {"Coinage", "What a coin gives, when the switches set it.", 0, 0, 12, 0x7c, coin_o, coin_v},
    {"Coin counters", "", 0, 1, 2, 0x02, count_o, count_v},
    {"Power-up test", "The board checks its memory at each start.", 0, 0, 2, 0x200, onoff, post_v},
    {"Test switch", "The board's own menu: settings, tests, records.", 0, 0, 2, 0x01, onoff, test_v},
};
