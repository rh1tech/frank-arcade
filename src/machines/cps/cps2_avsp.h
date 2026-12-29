/*
 * frank-arcade — Alien vs. Predator on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "avsp"
#define GAME_TITLE "Alien vs. Predator"
#define GAME_MAKER "Capcom, 1994"
#define GAME_ACCENT {0x3a, 0xa0, 0x4a}
#define GAME_PLAYERS 3
#define GAME_BUTTONS 3
#define GAME_BUTTON {"Shot", "Attack", "Jump"}

#define CPS2_SETS 1
#define MAIN_SIZE 0x200000u
#define TILES_SIZE 0xc00000u
#define SAMPLES_SIZE 0x400000u
#define Z80_SIZE 0x20000u
