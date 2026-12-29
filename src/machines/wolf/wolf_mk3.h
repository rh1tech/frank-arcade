/*
 * frank-arcade — Mortal Kombat 3 (Midway, 1995), on the Wolf Unit
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "mk3"
#define GAME_TITLE "Mortal Kombat 3"
#define GAME_MAKER "Midway, 1995"
#define GAME_ACCENT {0xd8, 0x50, 0x20}
#define GAME_HARDWARE "TMS34010 50 MHz, DMA blitter, DCS sound"
#define GAME_PLAYERS 2
#define GAME_BUTTONS 6
#define GAME_BUTTON_NAMES {"High punch", "Low punch", "High kick", "Low kick", "Block", "Run"}
#define GFX_SIZE 0x1200000u
#define DCS_SIZE 0x400000u
#define STATE_MAGIC 0x5f334b4du   /* "MK3_" */
#define KEEP_PAGES {0x7f, 0x19, 0x2e, 0x0e, 0x0d, 0x0f, 0x1a}   /* what a fight looks at the most */
#define GAME_DIPS 8
