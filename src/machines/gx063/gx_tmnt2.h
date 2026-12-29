/*
 * frank-arcade — TMNT: Turtles in Time (Konami, 1991), GX063
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "tmnt2"
#define GAME_TITLE "TMNT: Turtles in Time"
#define GAME_MAKER "Konami, 1991"
#define GAME_ACCENT {0x3f, 0xc0, 0x4a}
#define GAME_BUTTON_NAMES {"Attack", "Jump"}
#define GX_SETS 7
#define GX_W 304
#define GX_LEFT 8                 /* the picture's first column of the chips' 320 */
#define MAIN_SIZE 0x100000u
#define SPRITES_SIZE 0x300000u
#define SAMPLES_SIZE 0x200000u
#define MIX_K053260 75            /* of 100: the YM2151 */
#define PROT_TMNT2 1
#define STATE_MAGIC 0x32544d54u   /* "TMT2" */
