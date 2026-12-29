/*
 * frank-arcade — Super Street Fighter II on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "ssf2"
#define GAME_TITLE "Super Street Fighter II"
#define GAME_MAKER "Capcom, 1993"
#define GAME_ACCENT {0xd0, 0x40, 0x30}
#define GAME_PLAYERS 2
#define GAME_BUTTONS 6
#define GAME_BUTTON {"Jab punch", "Strong punch", "Fierce punch", "Short kick", "Forward kick", "Roundhouse kick"}
#define SAMPLES_PLAIN 1            /* its samples are bytes in their order, not words */

#define CPS2_SETS 1
#define MAIN_SIZE 0x280000u
#define TILES_SIZE 0xc00000u
#define SAMPLES_SIZE 0x400000u
#define Z80_SIZE 0x20000u
