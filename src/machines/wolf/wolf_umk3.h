/*
 * frank-arcade — Ultimate Mortal Kombat 3 (Midway, 1995), on the Wolf Unit
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "umk3"
#define GAME_TITLE "Ultimate Mortal Kombat 3"
#define GAME_MAKER "Midway, 1995"
#define GAME_ACCENT {0xe0, 0x9a, 0x20}
#define GAME_HARDWARE "TMS34010 50 MHz, DMA blitter, DCS sound"
#define GAME_PLAYERS 2
#define GAME_BUTTONS 6
#define GAME_BUTTON_NAMES {"High punch", "Low punch", "High kick", "Low kick", "Block", "Run"}
#define GFX_SIZE 0x1800000u
#define DCS_SIZE 0x400000u
#define STATE_MAGIC 0x334b4d55u   /* "UMK3" */
/* the RAM pages in SRAM: the stack, and what a fight looks at the most */
#define KEEP_PAGES {0x7f, 0x17, 0x18, 0x2e, 0x19, 0x1a, 0x35}
/* the list of palette changes, which MAME slows down */
#define SLOW_WORDS 0x0106a060u
#define GAME_DIPS 8
