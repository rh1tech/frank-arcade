/*
 * frank-arcade — X-Men (Konami, 1992), GX065: its ROM sets, after MAME's xmen.cpp (BSD-3-Clause)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "gx063.h"

const rom_region_t gx_regions[R_COUNT] = {
    [R_MAIN] = {"program", MAIN_SIZE}, [R_Z80] = {"sound program", 0x20000}, [R_TILES] = {"tiles", TILES_SIZE},
    [R_SPRITES] = {"sprites", SPRITES_SIZE}, [R_SAMPLES] = {"samples", SAMPLES_SIZE}, [R_EEPROM] = {"settings", 0x80} };

static const rom_file_t xmen_files[] = {
    {"065-eba04.10d", 0x20000, 0x3588c5ec, R_MAIN, 0, 1, 1, 0x00000},
    {"065-eba05.10f", 0x20000, 0x79ce32f8, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_eba.nv", 0x0080, 0x37f8e77a, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmenu_files[] = {
    {"065-ubb04.10d", 0x20000, 0xf896c93b, R_MAIN, 0, 1, 1, 0x00000},
    {"065-ubb05.10f", 0x20000, 0xe02e5d64, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_ubb.nv", 0x0080, 0x52f334ba, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmenua_files[] = {
    {"065-ueb04.10d", 0x20000, 0xeee4e7ef, R_MAIN, 0, 1, 1, 0x00000},
    {"065-ueb05.10f", 0x20000, 0xc3b2ffde, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_ueb.nv", 0x0080, 0xdb85fef4, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmenj_files[] = {
    {"065-jba04.10d", 0x20000, 0xd86cf5eb, R_MAIN, 0, 1, 1, 0x00000},
    {"065-jba05.10f", 0x20000, 0xabbc8126, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_jba.nv", 0x0080, 0x7439cea7, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmenja_files[] = {
    {"065-jea04.10d", 0x20000, 0x655a61d6, R_MAIN, 0, 1, 1, 0x00000},
    {"065-jea05.10f", 0x20000, 0x7ea9fc84, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_jea.nv", 0x0080, 0xdf5b6bc6, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmena_files[] = {
    {"065-aea04.10d", 0x20000, 0x0e8d2e98, R_MAIN, 0, 1, 1, 0x00000},
    {"065-aea05.10f", 0x20000, 0x0b742a4e, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_aea.nv", 0x0080, 0xd73d4f20, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmenaa_files[] = {
    {"065-ada04.10d", 0x20000, 0xb8276624, R_MAIN, 0, 1, 1, 0x00000},
    {"065-ada05.10f", 0x20000, 0xc68582ad, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_ada.nv", 0x0080, 0xa77a3891, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmen2pe_files[] = {
    {"065-eaa04.10d", 0x20000, 0x502861e7, R_MAIN, 0, 1, 1, 0x00000},
    {"065-eaa05.10f", 0x20000, 0xca6071bf, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_eaa.nv", 0x0080, 0x1cbcb653, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmen2pu_files[] = {
    {"065-uab04.10d", 0x20000, 0xff003db1, R_MAIN, 0, 1, 1, 0x00000},
    {"065-uab05.10f", 0x20000, 0x4e99a943, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_uab.nv", 0x0080, 0x79b76593, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmen2pj_files[] = {
    {"065-jaa04.10d", 0x20000, 0x66746339, R_MAIN, 0, 1, 1, 0x00000},
    {"065-jaa05.10f", 0x20000, 0x1215b706, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_jaa.nv", 0x0080, 0x849a9e19, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

static const rom_file_t xmen2pa_files[] = {
    {"065-aaa04.10d", 0x20000, 0x7f8b27c2, R_MAIN, 0, 1, 1, 0x00000},
    {"065-aaa05.10f", 0x20000, 0x841ed636, R_MAIN, 0, 1, 1, 0x00001},
    {"065-a02.9d", 0x40000, 0xb31dc44c, R_MAIN, 0, 1, 1, 0x80000},
    {"065-a03.9f", 0x40000, 0x13842fe6, R_MAIN, 0, 1, 1, 0x80001},
    {"065-a01.6f", 0x20000, 0x147d3a4d, R_Z80, 0, 1, 0, 0x00000},
    {"065-a08.15l", 0x100000, 0x6b649aca, R_TILES, 0, 2, 2, 0x000000},
    {"065-a07.16l", 0x100000, 0xc5dc8fc4, R_TILES, 0, 2, 2, 0x000002},
    {"065-a09.2h", 0x100000, 0xea05d52f, R_SPRITES, 0, 2, 6, 0x000000},
    {"065-a10.2l", 0x100000, 0x96b91802, R_SPRITES, 0, 2, 6, 0x000002},
    {"065-a12.1h", 0x100000, 0x321ed07a, R_SPRITES, 0, 2, 6, 0x000004},
    {"065-a11.1l", 0x100000, 0x46da948e, R_SPRITES, 0, 2, 6, 0x000006},
    {"065-a06.1f", 0x200000, 0x5adbcee0, R_SAMPLES, 0, 1, 0, 0x000000},
    {"xmen_aaa.nv", 0x0080, 0x750fd447, R_EEPROM, ROM_OPTIONAL, 1, 0, 0x0000},
};

const rom_set_t gx_sets[GX_SETS] = {
    {"xmen", "X-Men", "4 Players version EBA", xmen_files, sizeof xmen_files / sizeof *xmen_files},
    {"xmenu", "X-Men", "4 Players version UBB", xmenu_files, sizeof xmenu_files / sizeof *xmenu_files},
    {"xmenua", "X-Men", "4 Players version UEB", xmenua_files, sizeof xmenua_files / sizeof *xmenua_files},
    {"xmenj", "X-Men", "4 Players version JBA", xmenj_files, sizeof xmenj_files / sizeof *xmenj_files},
    {"xmenja", "X-Men", "4 Players version JEA", xmenja_files, sizeof xmenja_files / sizeof *xmenja_files},
    {"xmena", "X-Men", "4 Players version AEA", xmena_files, sizeof xmena_files / sizeof *xmena_files},
    {"xmenaa", "X-Men", "4 Players version ADA", xmenaa_files, sizeof xmenaa_files / sizeof *xmenaa_files},
    {"xmen2pe", "X-Men", "2 Players version EAA", xmen2pe_files, sizeof xmen2pe_files / sizeof *xmen2pe_files},
    {"xmen2pu", "X-Men", "2 Players version UAB", xmen2pu_files, sizeof xmen2pu_files / sizeof *xmen2pu_files},
    {"xmen2pj", "X-Men", "2 Players version JAA", xmen2pj_files, sizeof xmen2pj_files / sizeof *xmen2pj_files},
    {"xmen2pa", "X-Men", "2 Players version AAA", xmen2pa_files, sizeof xmen2pa_files / sizeof *xmen2pa_files},
};
