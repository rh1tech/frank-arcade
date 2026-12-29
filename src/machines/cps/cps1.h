/*
 * frank-arcade — a CPS-1 board's own: its ROMs, its sound.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "cps.h"

/* a game is its header (CPS1_GAME, by way of cps.h), its ROMs and switches (cps1_<game>.c) */
#ifdef KABUKI_KEYS                 /* the last ones: the QSound for the YM2151 and the MSM6295, an EEPROM for the switches */
#include "cps_qsound.h"
enum { R_GFX, R_MAIN, R_Z80, R_OKI, R_DSP, R_COUNT };
/* the Z80's 0000-7fff: `rom` made what it reads there, `op` what it runs */
void cps1_kabuki(uint8_t *rom, uint8_t *op);
#else
enum { R_GFX, R_MAIN, R_Z80, R_OKI, R_COUNT };
#endif
extern const rom_set_t cps1_sets[];
extern const machine_dip_t cps1_dips[];

/* the Z80, a YM2151 and an MSM6295: a frame behind the 68000's writes to them */
void cps1_sound_init(const uint8_t *z80_rom, const uint8_t *oki_rom);
void cps1_sound_reset(void);
void cps1_sound_latch(uint32_t at, int which, uint8_t v);   /* at: 68000 cycles into the frame */
void cps1_sound_frame(uint32_t cycles);
bool cps1_audio_begin(void);
int cps1_audio(int16_t *lr, int max);
void cps1_set_voices(uint32_t on);
int cps1_sound_blocks(machine_block_t *b);
void cps1_sound_saving(void);
void cps1_sound_loaded(void);
