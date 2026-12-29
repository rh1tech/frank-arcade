/*
 * frank-arcade — Mortal Kombat II (Midway, 1993), on the T-Unit with a DCS sound board
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "mk2"
#define GAME_TITLE "Mortal Kombat II"
#define GAME_MAKER "Midway, 1993"
#define GAME_ACCENT {0xc8, 0x28, 0x18}
#define GAME_HARDWARE "TMS34010 50 MHz, DMA blitter, DCS sound"
#define GAME_PLAYERS 2
#define GAME_BUTTONS 5
#define GAME_BUTTON_NAMES {"High punch", "Low punch", "High kick", "Low kick", "Block"}
#define TUNIT 1
#define MK2 1                     /* its protection chip, its inputs */
#define GFX_SIZE 0xc00000u
#define DCS_SIZE 0x300000u
#define DCS_2K 1                  /* the sound program of the first DCS boards */
#define DCS_CHIP 0x80000u         /* six sound ROMs of half a bank's room: each is there twice */
#define STATE_MAGIC 0x5f324b4du   /* "MK2_" */
#define KEEP_PAGES {0x7f, 0x1a, 0x0e, 0x2e, 0x1c, 0x0f, 0x19}   /* what a fight looks at the most */
#define GAME_DIPS 10
#define GAME_DSW 0xfeffu            /* the switches with no choice: one circuit board */
