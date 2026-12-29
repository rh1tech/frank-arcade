/*
 * frank-arcade — Sunset Riders (Konami, 1991), GX064: its ROM sets, after MAME's tmnt2.cpp (BSD-3-Clause)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "gx063.h"

const rom_region_t gx_regions[R_COUNT] = {
    [R_MAIN] = {"program", MAIN_SIZE}, [R_Z80] = {"sound program", 0x10000}, [R_TILES] = {"tiles", 0x100000},
    [R_SPRITES] = {"sprites", SPRITES_SIZE}, [R_SAMPLES] = {"samples", SAMPLES_SIZE}, [R_EEPROM] = {"settings", 0x80} };

static const rom_file_t ssriders_files[] = {
    {"064eac02.8e", 0x40000, 0x5a5425f4, R_MAIN, 0, 1, 1, 0x0},
    {"064eac03.8g", 0x40000, 0x093c00fb, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_eac.nv", 0x080, 0xf6d641a7, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssriderseaa_files[] = {
    {"064eaa02.8e", 0x40000, 0x4844660f, R_MAIN, 0, 1, 1, 0x0},
    {"064eaa03.8g", 0x40000, 0x0b9bcc7c, R_MAIN, 0, 1, 1, 0x1},
    {"064eaa04.10e", 0x20000, 0x5d917c1c, R_MAIN, 0, 1, 1, 0x80000},
    {"064eaa05.10g", 0x20000, 0xf4647b74, R_MAIN, 0, 1, 1, 0x80001},
    {"064eaa01.2f", 0x10000, 0xbce45d82, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_eaa.nv", 0x080, 0x74a45ef5, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersebd_files[] = {
    {"064ebd02.8e", 0x40000, 0x8deef9ac, R_MAIN, 0, 1, 1, 0x0},
    {"064ebd03.8g", 0x40000, 0x2370c107, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_ebd.nv", 0x080, 0xcbc903f6, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersebc_files[] = {
    {"064ebc02.8e", 0x40000, 0x9bd7d164, R_MAIN, 0, 1, 1, 0x0},
    {"064ebc03.8g", 0x40000, 0x40fd4165, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_ebc.nv", 0x080, 0x1918e90f, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersuda_files[] = {
    {"064uda02.8e", 0x40000, 0x5129a6b7, R_MAIN, 0, 1, 1, 0x0},
    {"064uda03.8g", 0x40000, 0x9f887214, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_uda.nv", 0x080, 0x148c6d64, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersuac_files[] = {
    {"064uac02.8e", 0x40000, 0x870473b6, R_MAIN, 0, 1, 1, 0x0},
    {"064uac03.8g", 0x40000, 0xeadf289a, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_uac.nv", 0x080, 0x26c8f1a0, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersuab_files[] = {
    {"064uab02.8e", 0x40000, 0xf1a3c548, R_MAIN, 0, 1, 1, 0x0},
    {"064uab03.8g", 0x40000, 0x66a61287, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_uab.nv", 0x080, 0xfe08b210, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersubc_files[] = {
    {"064ubc02.8e", 0x40000, 0xaca7fda5, R_MAIN, 0, 1, 1, 0x0},
    {"064ubc03.8g", 0x40000, 0xbb1fdeff, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_ubc.nv", 0x080, 0x31c5504f, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersadd_files[] = {
    {"064add02.8e", 0x40000, 0x06b0138e, R_MAIN, 0, 1, 1, 0x0},
    {"064add03.8g", 0x40000, 0x03eb8b91, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_add.nv", 0x080, 0xf06242d5, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersabd_files[] = {
    {"064abd02.8e", 0x40000, 0x713406cb, R_MAIN, 0, 1, 1, 0x0},
    {"064abd03.8g", 0x40000, 0x680feb3c, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_abd.nv", 0x080, 0xbfdafedf, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersjad_files[] = {
    {"064jad02.8e", 0x40000, 0x13709ee6, R_MAIN, 0, 1, 1, 0x0},
    {"064jad03.8g", 0x40000, 0x2fa32229, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_jad.nv", 0x080, 0x8962058c, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersjac_files[] = {
    {"064jac02.8e", 0x40000, 0x64a35f6f, R_MAIN, 0, 1, 1, 0x0},
    {"064jac03.8g", 0x40000, 0xb5957946, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_jac.nv", 0x080, 0xeeb0c55f, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

static const rom_file_t ssridersjbd_files[] = {
    {"064jbd02.8e", 0x40000, 0x7acdc1e3, R_MAIN, 0, 1, 1, 0x0},
    {"064jbd03.8g", 0x40000, 0x6a424918, R_MAIN, 0, 1, 1, 0x1},
    {"064eab04.10e", 0x20000, 0xef2315bd, R_MAIN, 0, 1, 1, 0x80000},
    {"064eab05.10g", 0x20000, 0x51d6fbc4, R_MAIN, 0, 1, 1, 0x80001},
    {"064e01.2f", 0x10000, 0x44b9bc52, R_Z80, 0, 1, 0, 0x0},
    {"064e12.16k", 0x080000, 0xe2bdc619, R_TILES, 0, 2, 2, 0x0},
    {"064e11.12k", 0x080000, 0x2d8ca8b0, R_TILES, 0, 2, 2, 0x2},
    {"064e09.7l", 0x100000, 0x4160c372, R_SPRITES, 0, 2, 2, 0x0},
    {"064e07.3l", 0x100000, 0x64dd673c, R_SPRITES, 0, 2, 2, 0x2},
    {"064e06.1d", 0x100000, 0x59810df9, R_SAMPLES, 0, 1, 0, 0x0},
    {"ssriders_jbd.nv", 0x080, 0x006200e3, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0},
};

const rom_set_t gx_sets[GX_SETS] = {
    {"ssriders", "Sunset Riders", "4 Players version EAC", ssriders_files, sizeof ssriders_files / sizeof *ssriders_files},
    {"ssriderseaa", "Sunset Riders", "4 Players version EAA", ssriderseaa_files, sizeof ssriderseaa_files / sizeof *ssriderseaa_files},
    {"ssridersebd", "Sunset Riders", "2 Players version EBD", ssridersebd_files, sizeof ssridersebd_files / sizeof *ssridersebd_files},
    {"ssridersebc", "Sunset Riders", "2 Players version EBC", ssridersebc_files, sizeof ssridersebc_files / sizeof *ssridersebc_files},
    {"ssridersuda", "Sunset Riders", "4 Players version UDA", ssridersuda_files, sizeof ssridersuda_files / sizeof *ssridersuda_files},
    {"ssridersuac", "Sunset Riders", "4 Players version UAC", ssridersuac_files, sizeof ssridersuac_files / sizeof *ssridersuac_files},
    {"ssridersuab", "Sunset Riders", "4 Players version UAB", ssridersuab_files, sizeof ssridersuab_files / sizeof *ssridersuab_files},
    {"ssridersubc", "Sunset Riders", "2 Players version UBC", ssridersubc_files, sizeof ssridersubc_files / sizeof *ssridersubc_files},
    {"ssridersadd", "Sunset Riders", "4 Players version ADD", ssridersadd_files, sizeof ssridersadd_files / sizeof *ssridersadd_files},
    {"ssridersabd", "Sunset Riders", "2 Players version ABD", ssridersabd_files, sizeof ssridersabd_files / sizeof *ssridersabd_files},
    {"ssridersjad", "Sunset Riders", "4 Players version JAD", ssridersjad_files, sizeof ssridersjad_files / sizeof *ssridersjad_files},
    {"ssridersjac", "Sunset Riders", "4 Players version JAC", ssridersjac_files, sizeof ssridersjac_files / sizeof *ssridersjac_files},
    {"ssridersjbd", "Sunset Riders", "2 Players version JBD", ssridersjbd_files, sizeof ssridersjbd_files / sizeof *ssridersjbd_files},
};

/* the set has start buttons; without them the attack starts */
const uint8_t gx_starts[GX_SETS] = {0, 0, 1, 1, 1, 0, 0, 1, 1, 1, 0, 0, 1};
