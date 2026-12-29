/*
 * frank-arcade — the T-Unit's and the Wolf Unit's two sound boards under one
 * set of names: DCS (src/cores/dcs), or SOUND_ADPCM, Williams's older one
 * (adpcm.c). `now`: 10 ns units, as the main CPU's sixteenths of a cycle are.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "wolf.h"

#ifdef SOUND_ADPCM
#define SND_RATE 55930               /* the YM2151's: 3579545 / 64 */
void adpcm_init(const uint8_t *program, const uint8_t *samples);
void adpcm_reset(void);
void adpcm_reset_line(bool on);
void adpcm_sync(int64_t now);
void adpcm_write(int64_t now, uint32_t v);
bool adpcm_audio_begin(void);
int adpcm_audio(int16_t *lr, int max);
void adpcm_set_voices(uint32_t on);
int adpcm_blocks(machine_block_t *b);
void adpcm_saving(void);             /* before the blocks are read */
void adpcm_restored(void);
#define SND(name) adpcm_##name
extern uint8_t adpcm_ram[0x2000];
#define SND_SRAM adpcm_ram           /* 4 KB of SRAM that is free until the board runs */
#else
#include "cores/dcs/adsp2105.h"
#include "cores/dcs/dcs.h"
#define SND_RATE 31250
#define SND(name) dcs_##name
#define SND_SRAM adsp_pgm
#endif
