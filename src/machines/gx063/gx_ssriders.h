/*
 * frank-arcade — Sunset Riders (Konami, 1991), GX064
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "ssriders"
#define GAME_TITLE "Sunset Riders"
#define GAME_MAKER "Konami, 1991"
#define GAME_ACCENT {0xe0, 0x78, 0x20}
#define GAME_BUTTON_NAMES {"Shoot", "Jump"}
#define GX_SETS 13
#define GX_W 288
#define GX_LEFT 16                 /* the picture's first column of the chips' 320 */
#define MAIN_SIZE 0xc0000u
#define SPRITES_SIZE 0x200000u
#define SAMPLES_SIZE 0x100000u
#define MIX_K053260 70            /* of 100: the YM2151 */
#define PROT_SSRIDERS 1
#define STATE_MAGIC 0x44495253u   /* "SRID" */
