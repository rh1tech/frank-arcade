/*
 * frank-arcade — Battle Circuit on the CPS-2 board: what is its own.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "batcir"
#define GAME_TITLE "Battle Circuit"
#define GAME_MAKER "Capcom, 1997"
#define GAME_ACCENT {0x30, 0x90, 0xd0}
#define GAME_PLAYERS 4
#define GAME_BUTTONS 2
#define GAME_BUTTON {"Attack", "Jump"}

#define CPS2_SETS 1
#define MAIN_SIZE 0x380000u
#define TILES_SIZE 0x1000000u
#define SAMPLES_SIZE 0x400000u
#define Z80_SIZE 0x40000u
#define SOUND_CORE0 1               /* core 1 has all it can do with the picture */
#define LAYER_CELLS 29504u          /* or there is no memory for the samples left over (as 1944's) */
