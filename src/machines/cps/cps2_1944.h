/*
 * frank-arcade — 1944: The Loop Master on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "1944"
#define GAME_TITLE "1944: The Loop Master"
#define GAME_MAKER "Eighting/Raizing, 2000"
#define GAME_ACCENT {0x90, 0x80, 0x40}
#define GAME_PLAYERS 2
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Shot", "Bomb"}

#define CPS2_SETS 1
#define MAIN_SIZE 0x180000u
#define TILES_SIZE 0x1400000u
#define SAMPLES_SIZE 0x800000u
#define Z80_SIZE 0x20000u
#define LAYER_CELLS 43625u          /* or there is no room for it all: its layers are in pieces of 128 bytes, too, and so many of all are 96 */
