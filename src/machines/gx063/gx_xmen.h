/*
 * frank-arcade — X-Men (Konami, 1992), GX065
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GX065 1
#define GAME_ID "xmen"
#define GAME_TITLE "X-Men"
#define GAME_MAKER "Konami, 1992"
#define GAME_ACCENT {0xe8, 0xb0, 0x20}
#define GAME_BUTTON_NAMES {"Attack", "Jump", "Mutant power"}
#define GX_SETS 11
#define GX_W 304
#define GX_LEFT 8                 /* the picture's first column of the chips' 320 */
#define MAIN_SIZE 0x100000u
#define SPRITES_SIZE 0x400000u
#define SAMPLES_SIZE 0x200000u
#define STATE_MAGIC 0x4e454d58u   /* "XMEN" */
