/*
 * frank-arcade — 19XX: The War Against Destiny on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "19xx"
#define GAME_TITLE "19XX: The War Against Destiny"
#define GAME_MAKER "Capcom, 1996"
#define GAME_ACCENT {0x30, 0x70, 0xc0}
#define GAME_PLAYERS 2
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Shot", "Bomb"}
#define GAME_UPRIGHT 1              /* the monitor stands on its side */

#define CPS2_SETS 1
#define MAIN_SIZE 0x280000u
#define TILES_SIZE 0x1000000u
#define SAMPLES_SIZE 0x400000u
#define Z80_SIZE 0x20000u
#define SOUND_CORE0 1               /* core 1 has all it can do with the picture */
