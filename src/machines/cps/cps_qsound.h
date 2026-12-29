/*
 * frank-arcade — the CPS boards' Z80 with a QSound (cps2_sound.c): CPS-2's, and
 * the last CPS-1 games'.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "cps.h"

#define DSP_CRC 0xd6cf5ef5u        /* dl-1425.bin, the QSound's own ROM */
#ifndef CPS2
#define Z80_SIZE 0x20000u
#endif
/* 68000 cycles to the Z80's 8 MHz */
#ifdef CPS2
#define Z80_AT(at) ((at) / 2)          /* 16 MHz */
#else
#define Z80_AT(at) ((at) * 2 / 3)      /* 12 MHz */
#endif

/* the Z80 and the QSound: beside the 68000, which reads what the Z80 answers */
extern uint8_t cps2_shared[0x1000], cps2_z_ram[0x1000];   /* the Z80's c000-cfff, f000-ffff (CPS-1 has the 68000 see that, too) */
void cps2_sound_init(const uint8_t *z80_rom, const uint8_t *samples, uint32_t samples_size, uint16_t *dsp, bool have_dsp);   /* (samples: CPS-2 has its own, qsound_packed()) */
#ifdef ARC_Z80_SPLIT
void cps2_sound_opcodes(const uint8_t *op);       /* 0000-7fff as it runs */
#endif
void cps2_sound_reset(void);
void cps2_sound_hold(uint32_t at, bool reset);   /* the 68000 has the Z80 stand still */
void cps2_sound_to(uint32_t at);                 /* the Z80 up to `at`, 68000 cycles into the frame */
void cps2_sound_frame(uint32_t cycles);          /* the frame's end */
bool cps2_audio_begin(void);
int cps2_audio(int16_t *lr, int max);
void cps2_set_voices(uint32_t on);
int cps2_sound_blocks(machine_block_t *b);
void cps2_sound_loaded(void);
