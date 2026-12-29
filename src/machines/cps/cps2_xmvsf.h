/*
 * frank-arcade — X-Men vs. Street Fighter on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "xmvsf"
#define GAME_TITLE "X-Men vs. Street Fighter"
#define GAME_MAKER "Capcom, 1996"
#define GAME_ACCENT {0xe0, 0xb0, 0x20}
#define GAME_PLAYERS 2
#define GAME_BUTTONS 6
#define GAME_BUTTON {"Light punch", "Medium punch", "Heavy punch", "Light kick", "Medium kick", "Heavy kick"}

#define CPS2_SETS 1
#define MAIN_SIZE 0x380000u
#define TILES_SIZE 0x2000000u
#define SAMPLES_SIZE 0x400000u
#define Z80_SIZE 0x40000u
#define PACKED_CELLS 8               /* its graphics are deflated by so many cells, and unpacked as they come */
