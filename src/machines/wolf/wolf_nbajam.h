/*
 * frank-arcade — NBA Jam (Midway, 1993), on the T-Unit with an ADPCM sound board
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#define GAME_ID "nbajam"
#define GAME_TITLE "NBA Jam"
#define GAME_MAKER "Midway, 1993"
#define GAME_ACCENT {0xe0, 0x70, 0x20}
#define GAME_HARDWARE "TMS34010 50 MHz, DMA blitter, 6809, YM2151, MSM6295"
#define GAME_PLAYERS 4
#define GAME_BUTTONS 3
#define GAME_BUTTON_NAMES {"Shoot / block", "Pass / steal", "Turbo"}
#define TUNIT 1
#define PROT_NBAJAM 1
#define TUNIT_CONTROL_1F 1        /* (the other is by its protection's) */
#define INPUT_NBAJAM 1
#define SOUND_ADPCM 1
#define OKI_A14732 1
#define GFX_SMALL 1
#define GFX_SIZE 0x800000u
#define SND_SIZE 0x20000u
#define OKI_CHIP 0x80000u
#define HIDDEN_AT 0xfbaa          /* the sound program's 43 bytes of RAM within it */
#define STATE_MAGIC 0x4a41424eu   /* "NBAJ" */
#define KEEP_PAGES {0x08, 0x0b, 0x0a, 0x07, 0x06, 0x04, 0x05}   /* what a game looks at the most */
#define GAME_DIPS 9
#define TMS_ROM_AT 0x4000u     /* where the program is most of the time: 4 KB of it in SRAM */
