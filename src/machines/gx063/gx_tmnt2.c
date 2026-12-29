/*
 * frank-arcade — TMNT: Turtles in Time (Konami, 1991), GX063: its ROM sets, after MAME's tmnt2.cpp (BSD-3-Clause)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "gx063.h"

const rom_region_t gx_regions[R_COUNT] = {
    [R_MAIN] = {"program", MAIN_SIZE}, [R_Z80] = {"sound program", 0x10000}, [R_TILES] = {"tiles", 0x100000},
    [R_SPRITES] = {"sprites", SPRITES_SIZE}, [R_SAMPLES] = {"samples", SAMPLES_SIZE}, [R_EEPROM] = {"settings", 0x80} };

static const rom_file_t tmnt2_files[] = {
    {"063uaa02.8e", 0x20000, 0x58d5c93d, R_MAIN, 0, 1, 1, 0x0},
    {"063uaa03.8g", 0x20000, 0x0541fec9, R_MAIN, 0, 1, 1, 0x1},
    {"063uaa04.10e", 0x20000, 0x1d441a7d, R_MAIN, 0, 1, 1, 0x40000},
    {"063uaa05.10g", 0x20000, 0x9c428273, R_MAIN, 0, 1, 1, 0x40001},
    {"063b01.2f", 0x10000, 0x364f548a, R_Z80, 0, 1, 0, 0x0},
    {"063b12.16k", 0x080000, 0xd3283d19, R_TILES, 0, 2, 2, 0x0},
    {"063b11.12k", 0x080000, 0x6ebc0c15, R_TILES, 0, 2, 2, 0x2},
    {"063b09.7l", 0x100000, 0x2d7a9d2a, R_SPRITES, 0, 2, 2, 0x0},
    {"063b07.3l", 0x100000, 0xd9bee7bf, R_SPRITES, 0, 2, 2, 0x2},
    {"063b10.7k", 0x080000, 0xf2dd296e, R_SPRITES, 0, 2, 2, 0x200000},
    {"063b08.3k", 0x080000, 0x3b1ae36f, R_SPRITES, 0, 2, 2, 0x200002},
    {"063b06.1d", 0x200000, 0x1e510aa5, R_SAMPLES, 0, 1, 0, 0x0},
    {"tmnt2_uaa.nv", 0x080, 0x284357bd, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t tmnt2a_files[] = {
    {"063ada02.8e", 0x20000, 0x4f11b587, R_MAIN, 0, 1, 1, 0x0},
    {"063ada03.8g", 0x20000, 0x82a1b9ac, R_MAIN, 0, 1, 1, 0x1},
    {"063ada04.10e", 0x20000, 0x05ad187a, R_MAIN, 0, 1, 1, 0x40000},
    {"063ada05.10g", 0x20000, 0xd4826547, R_MAIN, 0, 1, 1, 0x40001},
    {"063b01.2f", 0x10000, 0x364f548a, R_Z80, 0, 1, 0, 0x0},
    {"063b12.16k", 0x080000, 0xd3283d19, R_TILES, 0, 2, 2, 0x0},
    {"063b11.12k", 0x080000, 0x6ebc0c15, R_TILES, 0, 2, 2, 0x2},
    {"063b09.7l", 0x100000, 0x2d7a9d2a, R_SPRITES, 0, 2, 2, 0x0},
    {"063b07.3l", 0x100000, 0xd9bee7bf, R_SPRITES, 0, 2, 2, 0x2},
    {"063b10.7k", 0x080000, 0xf2dd296e, R_SPRITES, 0, 2, 2, 0x200000},
    {"063b08.3k", 0x080000, 0x3b1ae36f, R_SPRITES, 0, 2, 2, 0x200002},
    {"063b06.1d", 0x200000, 0x1e510aa5, R_SAMPLES, 0, 1, 0, 0x0},
    {"tmnt2_ada.nv", 0x080, 0x063068a0, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t tmnt2o_files[] = {
    {"063oaa02.8e", 0x20000, 0x07067dbf, R_MAIN, 0, 1, 1, 0x0},
    {"063oaa03.8g", 0x20000, 0xb0fadf6b, R_MAIN, 0, 1, 1, 0x1},
    {"063oaa04.10e", 0x20000, 0xb5eb7c49, R_MAIN, 0, 1, 1, 0x40000},
    {"063oaa05.10g", 0x20000, 0xbd4dcca4, R_MAIN, 0, 1, 1, 0x40001},
    {"063b01.2f", 0x10000, 0x364f548a, R_Z80, 0, 1, 0, 0x0},
    {"063b12.16k", 0x080000, 0xd3283d19, R_TILES, 0, 2, 2, 0x0},
    {"063b11.12k", 0x080000, 0x6ebc0c15, R_TILES, 0, 2, 2, 0x2},
    {"063b09.7l", 0x100000, 0x2d7a9d2a, R_SPRITES, 0, 2, 2, 0x0},
    {"063b07.3l", 0x100000, 0xd9bee7bf, R_SPRITES, 0, 2, 2, 0x2},
    {"063b10.7k", 0x080000, 0xf2dd296e, R_SPRITES, 0, 2, 2, 0x200000},
    {"063b08.3k", 0x080000, 0x3b1ae36f, R_SPRITES, 0, 2, 2, 0x200002},
    {"063b06.1d", 0x200000, 0x1e510aa5, R_SAMPLES, 0, 1, 0, 0x0},
    {"tmnt2_oaa.nv", 0x080, 0xe3858340, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t tmht22pe_files[] = {
    {"063eba02.8e", 0x20000, 0x99409094, R_MAIN, 0, 1, 1, 0x0},
    {"063eba03.8g", 0x20000, 0x4d65650f, R_MAIN, 0, 1, 1, 0x1},
    {"063eba04.10e", 0x20000, 0xf6e3b9c7, R_MAIN, 0, 1, 1, 0x40000},
    {"063eba05.10g", 0x20000, 0x1bad6696, R_MAIN, 0, 1, 1, 0x40001},
    {"063b01.2f", 0x10000, 0x364f548a, R_Z80, 0, 1, 0, 0x0},
    {"063b12.16k", 0x080000, 0xd3283d19, R_TILES, 0, 2, 2, 0x0},
    {"063b11.12k", 0x080000, 0x6ebc0c15, R_TILES, 0, 2, 2, 0x2},
    {"063b09.7l", 0x100000, 0x2d7a9d2a, R_SPRITES, 0, 2, 2, 0x0},
    {"063b07.3l", 0x100000, 0xd9bee7bf, R_SPRITES, 0, 2, 2, 0x2},
    {"063b10.7k", 0x080000, 0xf2dd296e, R_SPRITES, 0, 2, 2, 0x200000},
    {"063b08.3k", 0x080000, 0x3b1ae36f, R_SPRITES, 0, 2, 2, 0x200002},
    {"063b06.1d", 0x200000, 0x1e510aa5, R_SAMPLES, 0, 1, 0, 0x0},
    {"tmnt2_eba.nv", 0x080, 0xc0a3ed50, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t tmht24pe_files[] = {
    {"063eaa02.8e", 0x20000, 0x665a68de, R_MAIN, 0, 1, 1, 0x0},
    {"063eaa03.8g", 0x20000, 0x7b7fb3af, R_MAIN, 0, 1, 1, 0x1},
    {"063eaa04.10e", 0x20000, 0x69f38e1d, R_MAIN, 0, 1, 1, 0x40000},
    {"063eaa05.10g", 0x20000, 0x818032af, R_MAIN, 0, 1, 1, 0x40001},
    {"063b01.2f", 0x10000, 0x364f548a, R_Z80, 0, 1, 0, 0x0},
    {"063b12.16k", 0x080000, 0xd3283d19, R_TILES, 0, 2, 2, 0x0},
    {"063b11.12k", 0x080000, 0x6ebc0c15, R_TILES, 0, 2, 2, 0x2},
    {"063b09.7l", 0x100000, 0x2d7a9d2a, R_SPRITES, 0, 2, 2, 0x0},
    {"063b07.3l", 0x100000, 0xd9bee7bf, R_SPRITES, 0, 2, 2, 0x2},
    {"063b10.7k", 0x080000, 0xf2dd296e, R_SPRITES, 0, 2, 2, 0x200000},
    {"063b08.3k", 0x080000, 0x3b1ae36f, R_SPRITES, 0, 2, 2, 0x200002},
    {"063b06.1d", 0x200000, 0x1e510aa5, R_SAMPLES, 0, 1, 0, 0x0},
    {"tmnt2_eaa.nv", 0x080, 0x124af18f, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t tmnt22pu_files[] = {
    {"063uda02.8e", 0x20000, 0xaadffe3a, R_MAIN, 0, 1, 1, 0x0},
    {"063uda03.8g", 0x20000, 0x125687a8, R_MAIN, 0, 1, 1, 0x1},
    {"063uda04.10e", 0x20000, 0xfb5c7ded, R_MAIN, 0, 1, 1, 0x40000},
    {"063uda05.10g", 0x20000, 0x3c40fe66, R_MAIN, 0, 1, 1, 0x40001},
    {"063b01.2f", 0x10000, 0x364f548a, R_Z80, 0, 1, 0, 0x0},
    {"063b12.16k", 0x080000, 0xd3283d19, R_TILES, 0, 2, 2, 0x0},
    {"063b11.12k", 0x080000, 0x6ebc0c15, R_TILES, 0, 2, 2, 0x2},
    {"063b09.7l", 0x100000, 0x2d7a9d2a, R_SPRITES, 0, 2, 2, 0x0},
    {"063b07.3l", 0x100000, 0xd9bee7bf, R_SPRITES, 0, 2, 2, 0x2},
    {"063b10.7k", 0x080000, 0xf2dd296e, R_SPRITES, 0, 2, 2, 0x200000},
    {"063b08.3k", 0x080000, 0x3b1ae36f, R_SPRITES, 0, 2, 2, 0x200002},
    {"063b06.1d", 0x200000, 0x1e510aa5, R_SAMPLES, 0, 1, 0, 0x0},
    {"tmnt2_uda.nv", 0x080, 0x44928d33, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t tmnt24pu_files[] = {
    {"063uea02.8e", 0x20000, 0x5eebc67f, R_MAIN, 0, 1, 1, 0x0},
    {"063uea03.8g", 0x20000, 0x1b956869, R_MAIN, 0, 1, 1, 0x1},
    {"063uea04.10e", 0x20000, 0xe13d93a6, R_MAIN, 0, 1, 1, 0x40000},
    {"063uea05.10g", 0x20000, 0xa3a1f5ea, R_MAIN, 0, 1, 1, 0x40001},
    {"063b01.2f", 0x10000, 0x364f548a, R_Z80, 0, 1, 0, 0x0},
    {"063b12.16k", 0x080000, 0xd3283d19, R_TILES, 0, 2, 2, 0x0},
    {"063b11.12k", 0x080000, 0x6ebc0c15, R_TILES, 0, 2, 2, 0x2},
    {"063b09.7l", 0x100000, 0x2d7a9d2a, R_SPRITES, 0, 2, 2, 0x0},
    {"063b07.3l", 0x100000, 0xd9bee7bf, R_SPRITES, 0, 2, 2, 0x2},
    {"063b10.7k", 0x080000, 0xf2dd296e, R_SPRITES, 0, 2, 2, 0x200000},
    {"063b08.3k", 0x080000, 0x3b1ae36f, R_SPRITES, 0, 2, 2, 0x200002},
    {"063b06.1d", 0x200000, 0x1e510aa5, R_SAMPLES, 0, 1, 0, 0x0},
    {"tmnt2_uea.nv", 0x080, 0x4f086faa, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t gx_sets[GX_SETS] = {
    {"tmnt2", "Teenage Mutant Ninja Turtles: Turtles in Time", "4 Players version UAA", tmnt2_files, sizeof tmnt2_files / sizeof *tmnt2_files},
    {"tmnt2a", "Teenage Mutant Ninja Turtles: Turtles in Time", "4 Players version ADA", tmnt2a_files, sizeof tmnt2a_files / sizeof *tmnt2a_files},
    {"tmnt2o", "Teenage Mutant Ninja Turtles: Turtles in Time", "4 Players version OAA", tmnt2o_files, sizeof tmnt2o_files / sizeof *tmnt2o_files},
    {"tmht22pe", "Teenage Mutant Hero Turtles: Turtles in Time", "2 Players version EBA", tmht22pe_files, sizeof tmht22pe_files / sizeof *tmht22pe_files},
    {"tmht24pe", "Teenage Mutant Hero Turtles: Turtles in Time", "4 Players version EAA", tmht24pe_files, sizeof tmht24pe_files / sizeof *tmht24pe_files},
    {"tmnt22pu", "Teenage Mutant Ninja Turtles: Turtles in Time", "2 Players version UDA", tmnt22pu_files, sizeof tmnt22pu_files / sizeof *tmnt22pu_files},
    {"tmnt24pu", "Teenage Mutant Ninja Turtles: Turtles in Time", "4 Players version UEA", tmnt24pu_files, sizeof tmnt24pu_files / sizeof *tmnt24pu_files},
};

/* the set has start buttons; without them the attack starts */
const uint8_t gx_starts[GX_SETS] = {0, 1, 1, 1, 0, 1, 1};
