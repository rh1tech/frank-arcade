/*
 * frank-arcade — Dungeons & Dragons: Tower of Doom on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "ddtod"
#define GAME_TITLE "Dungeons & Dragons: Tower of Doom"
#define GAME_MAKER "Capcom, 1993"
#define GAME_ACCENT {0xb0, 0x50, 0x20}
#define GAME_PLAYERS 4
#define GAME_BUTTONS 4
#define GAME_BUTTON {"Attack", "Jump", "Choose", "Use"}

#define CPS2_SETS 1
#define MAIN_SIZE 0x280000u
#define TILES_SIZE 0xc00000u
#define SAMPLES_SIZE 0x400000u
#define Z80_SIZE 0x20000u
