/*
 * frank-arcade — Mortal Kombat (Midway, 1992), on the T-Unit with an ADPCM sound board
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "mk"
#define GAME_TITLE "Mortal Kombat"
#define GAME_MAKER "Midway, 1992"
#define GAME_ACCENT {0xd0, 0x90, 0x18}
#define GAME_HARDWARE "TMS34010 50 MHz, DMA blitter, 6809, YM2151, MSM6295"
#define GAME_PLAYERS 2
#define GAME_BUTTONS 5
#define GAME_BUTTON_NAMES {"High punch", "Low punch", "High kick", "Low kick", "Block"}
#define TUNIT 1
#define PROT_MK 1
#define TUNIT_CONTROL_1F 1        /* the control register only there: the protection chip is over the other */
#define INPUT_MK 1
#define SOUND_ADPCM 1
#define GFX_SMALL 1
#define GFX_SIZE 0x600000u
#define SND_SIZE 0x40000u
#define OKI_CHIP 0x40000u
#define HIDDEN_AT 0xfb9c          /* the sound program's 43 bytes of RAM within it */
#define STATE_MAGIC 0x5f314b4du   /* "MK1_" */
#define KEEP_PAGES {0x7f, 0x0c, 0x0d, 0x04, 0x05, 0x07, 0x06}   /* what a fight looks at the most */
#define GAME_DIPS 10
#define TMS_ROM_AT 0x8f000u     /* where the program is most of the time: 4 KB of it in SRAM */
