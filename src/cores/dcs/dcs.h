/*
 * frank-arcade — Williams' and Midway's DCS sound board, the 8 K version of
 * the Wolf Unit: an ADSP-2105 at 10 MHz that makes 31250 samples a second.
 * After MAME's dcs.cpp (Aaron Giles, BSD-3-Clause).
 *
 * Times are the main CPU's, in sixteenths of its 160 ns cycles (100 MHz).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "machines/machine.h"

void dcs_init(const uint8_t *rom, uint32_t size);
void dcs_reset(void);
void dcs_reset_line(bool on);          /* on: the DSP is held in reset */
void dcs_write(int64_t now, uint32_t v);
uint32_t dcs_read(int64_t now, bool *empty);
uint32_t dcs_control(void);            /* bit 11: it took our byte; bit 10: it has none for us */
void dcs_sync(int64_t now);            /* the DSP runs up to here */

bool dcs_audio_begin(void);
int dcs_audio(int16_t *lr, int max);
void dcs_set_voices(uint32_t on);

int dcs_blocks(machine_block_t *b);
void dcs_restored(void);
