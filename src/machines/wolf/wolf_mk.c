/*
 * frank-arcade — Mortal Kombat's ROMs and switches, after MAME's midtunit.cpp (BSD-3-Clause)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wolf.h"

const rom_region_t wolf_regions[R_COUNT] = {
    [R_MAIN] = {"program", 0x100000}, [R_GFX] = {"graphics", GFX_SIZE}, [R_SND] = {"sound program", SND_SIZE}, [R_OKI] = {"samples", 0x100000} };

static const rom_file_t files[] = {
    {"sl1_mortal_kombat_u3_sound_rom.u3", 0x40000, 0xc615844c, R_SND, 0, 1, 0, 0x0},
    {"sl1_mortal_kombat_u12_sound_rom.u12", 0x40000, 0x258bd7f9, R_OKI, 0, 1, 0, 0x0},
    {"sl1_mortal_kombat_u13_sound_rom.u13", 0x40000, 0x7b7ec3b6, R_OKI, 0, 1, 0, 0x80000},
    {"l5_mortal_kombat_t-unit_uj12_game_rom.uj12", 0x80000, 0xf4990bf2, R_MAIN, 0, 1, 1, 0x0},
    {"l5_mortal_kombat_t-unit_ug12_game_rom.ug12", 0x80000, 0xb06aeac1, R_MAIN, 0, 1, 1, 0x1},
    {"l1_mortal_kombat_t-unit_ug14_game_rom.ug14", 0x80000, 0x9e00834e, R_GFX, 0, 1, 3, 0x0},
    {"l1_mortal_kombat_t-unit_uj14_game_rom.uj14", 0x80000, 0xf4b0aaa7, R_GFX, 0, 1, 3, 0x1},
    {"l1_mortal_kombat_t-unit_ug19_game_rom.ug19", 0x80000, 0x2d8c7ba1, R_GFX, 0, 1, 3, 0x2},
    {"l1_mortal_kombat_t-unit_uj19_game_rom.uj19", 0x80000, 0x33b9b7a4, R_GFX, 0, 1, 3, 0x3},
    {"l1_mortal_kombat_t-unit_ug16_game_rom.ug16", 0x80000, 0x52c9d1e5, R_GFX, 0, 1, 3, 0x200000},
    {"l1_mortal_kombat_t-unit_uj16_game_rom.uj16", 0x80000, 0xc94c58cf, R_GFX, 0, 1, 3, 0x200001},
    {"l1_mortal_kombat_t-unit_ug20_game_rom.ug20", 0x80000, 0x2f7e55d3, R_GFX, 0, 1, 3, 0x200002},
    {"l1_mortal_kombat_t-unit_uj20_game_rom.uj20", 0x80000, 0xeae96df0, R_GFX, 0, 1, 3, 0x200003},
    {"l1_mortal_kombat_t-unit_ug17_game_rom.ug17", 0x80000, 0xe34fe253, R_GFX, 0, 1, 3, 0x400000},
    {"l1_mortal_kombat_t-unit_uj17_game_rom.uj17", 0x80000, 0xa56e12f5, R_GFX, 0, 1, 3, 0x400001},
    {"l1_mortal_kombat_t-unit_ug22_game_rom.ug22", 0x80000, 0xb537bb4e, R_GFX, 0, 1, 3, 0x400002},
    {"l1_mortal_kombat_t-unit_uj22_game_rom.uj22", 0x80000, 0x5e12523b, R_GFX, 0, 1, 3, 0x400003},
};

const rom_set_t wolf_sets[WOLF_SETS] = {
    {"mk", "Mortal Kombat", "rev 5.0, T-Unit", files, sizeof files / sizeof *files},
};

static const char *const onoff[] = {"Off", "On"};
static const uint16_t blood_v[] = {0, 0x4000}, viol_v[] = {0, 0x8000}, snd_v[] = {0, 0x1000}, test_v[] = {1, 0},
                      count_v[] = {2, 0}, src_v[] = {0x80, 0}, post_v[] = {0, 0x100},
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
    {"Power-up test", "The board checks its memory at each start.", 0, 0, 2, 0x100, onoff, post_v},
    {"Test switch", "The board's own menu: settings, tests, records.", 0, 0, 2, 0x01, onoff, test_v},
};
