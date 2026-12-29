/*
 * frank-arcade — NBA Jam's ROMs and switches, after MAME's midtunit.cpp (BSD-3-Clause)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wolf.h"

const rom_region_t wolf_regions[R_COUNT] = {
    [R_MAIN] = {"program", 0x100000}, [R_GFX] = {"graphics", GFX_SIZE}, [R_SND] = {"sound program", SND_SIZE}, [R_OKI] = {"samples", 0x100000} };

static const rom_file_t files[] = {
    {"l2_nba_jam_u3_sound_rom.u3", 0x20000, 0x3a3ea480, R_SND, 0, 1, 0, 0x0},
    {"l1_nba_jam_u12_sound_rom.u12", 0x80000, 0xb94847f1, R_OKI, 0, 1, 0, 0x0},
    {"l1_nba_jam_u13_sound_rom.u13", 0x80000, 0xb6fe24bd, R_OKI, 0, 1, 0, 0x80000},
    {"l3_nba_jam_game_rom_uj12.uj12", 0x80000, 0xb93e271c, R_MAIN, 0, 1, 1, 0x0},
    {"l3_nba_jam_game_rom_ug12.ug12", 0x80000, 0x407d3390, R_MAIN, 0, 1, 1, 0x1},
    {"l1_nba_jam_game_rom_ug14.ug14", 0x80000, 0x04bb9f64, R_GFX, 0, 1, 3, 0x0},
    {"l1_nba_jam_game_rom_uj14.uj14", 0x80000, 0xb34b7af3, R_GFX, 0, 1, 3, 0x1},
    {"l1_nba_jam_game_rom_ug19.ug19", 0x80000, 0xa8f22fbb, R_GFX, 0, 1, 3, 0x2},
    {"l1_nba_jam_game_rom_uj19.uj19", 0x80000, 0x8130a8a2, R_GFX, 0, 1, 3, 0x3},
    {"l1_nba_jam_game_rom_ug16.ug16", 0x80000, 0x8591c572, R_GFX, 0, 1, 3, 0x200000},
    {"l1_nba_jam_game_rom_uj16.uj16", 0x80000, 0xd2e554f1, R_GFX, 0, 1, 3, 0x200001},
    {"l1_nba_jam_game_rom_ug20.ug20", 0x80000, 0x44fd6221, R_GFX, 0, 1, 3, 0x200002},
    {"l1_nba_jam_game_rom_uj20.uj20", 0x80000, 0xf9cebbb6, R_GFX, 0, 1, 3, 0x200003},
    {"l1_nba_jam_game_rom_ug17.ug17", 0x80000, 0x6f921886, R_GFX, 0, 1, 3, 0x400000},
    {"l1_nba_jam_game_rom_uj17.uj17", 0x80000, 0xb2e14981, R_GFX, 0, 1, 3, 0x400001},
    {"l1_nba_jam_game_rom_ug22.ug22", 0x80000, 0xab05ed89, R_GFX, 0, 1, 3, 0x400002},
    {"l1_nba_jam_game_rom_uj22.uj22", 0x80000, 0x59a95878, R_GFX, 0, 1, 3, 0x400003},
    {"l1_nba_jam_game_rom_ug18.ug18", 0x80000, 0x5162d3d6, R_GFX, 0, 1, 3, 0x600000},
    {"l1_nba_jam_game_rom_uj18.uj18", 0x80000, 0xfdee0037, R_GFX, 0, 1, 3, 0x600001},
    {"l1_nba_jam_game_rom_ug23.ug23", 0x80000, 0x7b934c7a, R_GFX, 0, 1, 3, 0x600002},
    {"l1_nba_jam_game_rom_uj23.uj23", 0x80000, 0x427d2eee, R_GFX, 0, 1, 3, 0x600003},
};

const rom_set_t wolf_sets[WOLF_SETS] = {
    {"nbajam", "NBA Jam", "rev 3.01", files, sizeof files / sizeof *files},
};

static const char *const onoff[] = {"Off", "On"};
static const uint16_t clip_v[] = {0, 0x20}, test_v[] = {1, 0}, post_v[] = {0, 2}, src_v[] = {0x8000, 0}, pl_v[] = {0, 0x80},
                      count_v[] = {0x300, 0x200, 0x100}, lang_v[] = {0xc00, 0x800, 0x400}, bill_v[] = {0x40, 0},
                      coin_v[] = {0x7000, 0x3000, 0x5000, 0x1000, 0x6000, 0};
static const char *const pl_o[] = {"2", "4"}, *const src_o[] = {"Switches", "Game settings"};
static const char *const count_o[] = {"One", "One, totalizing", "Two"}, *const lang_o[] = {"USA", "French", "German"};
static const char *const coin_o[] = {"1", "2", "3", "4", "ECA", "Free play"};
const machine_dip_t wolf_dips[GAME_DIPS] = {
    {"Players", "The cabinet's places.", 0, 1, 2, 0x80, pl_o, pl_v},
    {"Video clips", "", 0, 1, 2, 0x20, onoff, clip_v},
    {"Coinage from", "Where the price of a game is set: the switches below, or the game's own menu.", 0, 1, 2, 0x8000, src_o, src_v},
    {"Coinage", "What a coin gives, when the switches set it.", 0, 0, 6, 0x7000, coin_o, coin_v},
    {"Coins of", "", 0, 0, 3, 0xc00, lang_o, lang_v},
    {"Coin counters", "", 0, 0, 3, 0x300, count_o, count_v},
    {"Bill validator", "", 0, 0, 2, 0x40, onoff, bill_v},
    {"Power-up test", "The board checks its memory at each start.", 0, 0, 2, 2, onoff, post_v},
    {"Test switch", "The board's own menu: settings, tests, records.", 0, 0, 2, 1, onoff, test_v},
};
