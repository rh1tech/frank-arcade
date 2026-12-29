/*
 * frank-arcade — Street Fighter Alpha 3 on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "sfa3"
#define GAME_TITLE "Street Fighter Alpha 3"
#define GAME_MAKER "Capcom, 1998"
#define GAME_ACCENT {0x40, 0x60, 0xd0}
#define GAME_PLAYERS 2
#define GAME_BUTTONS 6
#define GAME_BUTTON {"Light punch", "Medium punch", "Heavy punch", "Light kick", "Medium kick", "Heavy kick"}

#define CPS2_SETS 1
#define MAIN_SIZE 0x400000u
#define TILES_SIZE 0x2000000u
#define SAMPLES_SIZE 0x800000u
#define Z80_SIZE 0x40000u
#define OP_SIZE 0xc0000u              /* its code: the rest it only reads (cps2.c) */
#define OP_MORE
#define PACKED_CELLS 16               /* its graphics are deflated by so many cells, and unpacked as they come */
#define PAUSE_ASIDE 1                /* little memory is left: the menus put aside the work RAM only */
