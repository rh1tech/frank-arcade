/*
 * frank-arcade — Ultimate Mortal Kombat 3's ROMs and switches, after MAME's midwunit.cpp (BSD-3-Clause).
 *
 * The security chip's dump (463_mk3_ultimate.u64) is not asked for: the chip
 * is simulated, as MAME can.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wolf.h"

const rom_region_t wolf_regions[R_COUNT] = {
    [R_MAIN] = {"program", 0x100000}, [R_GFX] = {"graphics", GFX_SIZE}, [R_DCS] = {"sound", 0x400000} };

#define GFX4(a, at, b, cb, c, cc, d, cd, e, ce) \
    {a b, 0x100000, cb, R_GFX, 0, 1, 3, at}, {a c, 0x100000, cc, R_GFX, 0, 1, 3, at + 1}, \
    {a d, 0x100000, cd, R_GFX, 0, 1, 3, at + 2}, {a e, 0x100000, ce, R_GFX, 0, 1, 3, at + 3}

static const rom_file_t umk3r10_files[] = {
    {"mortal_kombat_3_u54_ultimate.u54", 0x80000, 0xdfd735da, R_MAIN, 0, 1, 1, 0x0},
    {"mortal_kombat_3_u63_ultimate.u63", 0x80000, 0x2dff0c83, R_MAIN, 0, 1, 1, 0x1},
    {"mortal_kombat_3_u2_ultimate.u2", 0x100000, 0x3838cfe5, R_DCS, 0, 1, 0, 0x0},
    {"mortal_kombat_3_u3_music_spch.u3", 0x100000, 0x856fe411, R_DCS, 0, 1, 0, 0x100000},
    {"mortal_kombat_3_u4_music_spch.u4", 0x100000, 0x428a406f, R_DCS, 0, 1, 0, 0x200000},
    {"mortal_kombat_3_u5_music_spch.u5", 0x100000, 0x3b98a09f, R_DCS, 0, 1, 0, 0x300000},
    GFX4("mortal_kombat_3_", 0x0000000, "u133", 0x79b94667, "u132", 0x13e95228, "u131", 0x41001e30, "u130", 0x49379dd7),
    GFX4("mortal_kombat_3_", 0x0400000, "u129", 0xa8b41803, "u128", 0xb410d72f, "u127", 0xbd985be7, "u126", 0xe7c32cf4),
    GFX4("mortal_kombat_3_", 0x0800000, "u125", 0x9a52227e, "u124", 0x5c750ebc, "u123", 0xf0ab88a8, "u122", 0x9b87cdac),
    GFX4("ultimate_", 0x0c00000, "u121", 0xcc4b95db, "u120", 0x1c8144cd, "u119", 0x5f10c543, "u118", 0xde0c4488),
    GFX4("ultimate_", 0x1400000, "u113", 0x99d74a1e, "u112", 0xb5a46488, "u111", 0xa87523c8, "u110", 0x0038f205),
};

const rom_set_t wolf_sets[WOLF_SETS] = {
    {"umk3r10", "Ultimate Mortal Kombat 3", "rev 1.0", umk3r10_files, sizeof umk3r10_files / sizeof *umk3r10_files},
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
