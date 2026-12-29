/*
 * frank-arcade — OKI's MSM6295, four voices of ADPCM. After MAME's
 * okim6295.cpp and okiadpcm.cpp (Mirko Buffoni, Aaron Giles, Andrew Gardner).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#pragma once
#include <stdint.h>

typedef struct {
    uint32_t at, n, count;   /* the sample's start; nibbles played, of */
    int16_t signal;
    int8_t step;
    uint8_t volume, playing;
} okim6295_ch_t;

typedef struct {
    const uint8_t *rom;      /* 256 KB */
#ifdef OKI_BANKED
    const uint8_t *half[2];  /* or two of 128 KB: the machine's to set, after a reset */
    uint8_t bank;            /* (the machine's note) */
#endif
    okim6295_ch_t ch[4];
    int16_t command;         /* a sample chosen, its voices to come; -1: none */
} okim6295_t;

void okim6295_reset(okim6295_t *o, const uint8_t *rom);
void okim6295_write(okim6295_t *o, uint8_t v);
/* the next sample (clock / 132 or 165), +-2047 * 32 a voice */
int okim6295_sample(okim6295_t *o);
/* a CPU's side: `n` samples pass, nothing is made */
void okim6295_pass(okim6295_t *o, uint32_t n);
uint8_t okim6295_status(const okim6295_t *o);
