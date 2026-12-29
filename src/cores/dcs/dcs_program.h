/*
 * frank-arcade — where the DCS sound program keeps its variables and its
 * parts, for what runs natively of it (adsp2105_loops.inc, adsp2105_bands.inc):
 * Mortal Kombat 3's, on the board with 8 KB, and Mortal Kombat II's (DCS_2K),
 * the same program a little earlier.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#ifdef DCS_2K
#define V_END 0x611   /* where a frame's bands end */
#define V_BANK 0x390f   /* the bit stream's bank */
#define V_CODE_BANK 0x610   /* the bank of the bands' codes */
#define V_WIDE 0x612
#define V_CODING 0x390d
#define V_COUNTS 0x398c
#define V_NTH 0x684   /* the band */
#define V_VOICE 0x5fb
#define V_LEVELS 0x644
#define V_HOW 0x641
#define V_FIRST 0x3908
#define V_THREE 0x3905
#define V_LOW 0x39e9
#define V_SCALES 0x39f9
#define V_VALUES 0x396c
#define V_BITS 0x614
#define V_LEN 0x61b
#define V_HALF 0x61c
#define V_TABLES 0x39d9
#define V_TABLE 0x613
#define V_WORDS 0x643
#define V_SHIFT 0x640
#define V_FROM 0x39ff
#define V_TREE 0x399c
#define V_GROUPS 0x63f
#define AT_LONG 0x97a
#define AT_AFTER 0x9bf
#define AT_NEXT 0xa00
#define AT_LEVELS 0xa49
#define AT_LEVEL 0xa4f
#define GO_DONE 0xa04
#define GO_EXACT 0x9c7
#define GO_LONG 0x988
#define GO_MIX 0x9f9
#define GO_WORD 0xa2d
#define GO_LAST 0xa59
#define GO_HIGH 0xa61
#define AT_END 0xa7e
#define DECODE_LEN 53
#define SUM_PASS 0x00820fc9u
#define SUM_DECODE 0x1a301cc4u
#define SUM_DECODE2 0x01add5deu
#define BANDS_SUM 0x4b691de6u
#else
#define V_END 0x4cc   /* where a frame's bands end */
#define V_BANK 0x4af   /* the bit stream's bank */
#define V_CODE_BANK 0x4cb   /* the bank of the bands' codes */
#define V_WIDE 0x4cd
#define V_CODING 0x39ff
#define V_COUNTS 0x3992
#define V_NTH 0x55f   /* the band */
#define V_VOICE 0x4b4
#define V_LEVELS 0x4ff
#define V_HOW 0x4fc
#define V_FIRST 0x3909
#define V_THREE 0x3906
#define V_LOW 0x39ef
#define V_SCALES 0x3d0
#define V_VALUES 0x3972
#define V_BITS 0x4cf
#define V_LEN 0x4d6
#define V_HALF 0x4d7
#define V_TABLES 0x39df
#define V_TABLE 0x4ce
#define V_WORDS 0x4fe
#define V_SHIFT 0x4fb
#define V_FROM 0x4b0
#define V_TREE 0x39a2
#define V_GROUPS 0x4fa
#define AT_LONG 0x97b
#define AT_AFTER 0x9c1
#define AT_NEXT 0xa02
#define AT_LEVELS 0xa4b
#define AT_LEVEL 0xa51
#define GO_DONE 0xa06
#define GO_EXACT 0x9c9
#define GO_LONG 0x989
#define GO_MIX 0x9fb
#define GO_WORD 0xa2f
#define GO_LAST 0xa5b
#define GO_HIGH 0xa63
#define AT_END 0xa80
#define DECODE_LEN 54
#define SUM_PASS 0xd11c2ba9u
#define SUM_DECODE 0xbc7e6186u
#define SUM_DECODE2 0x9911f5ecu
#define BANDS_SUM 0x39b469c2u
#endif
