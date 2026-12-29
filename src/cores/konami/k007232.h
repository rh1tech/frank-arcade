/*
 * frank-arcade — Konami's 007232, two channels of PCM. After MAME's
 * k007232.cpp (Nicola Salmoria, Hiromitsu Shioya).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#pragma once
#include <stdint.h>

typedef struct {
    uint32_t addr, start, counter, step;
    uint16_t vol;
    uint8_t play;
} k007232_ch_t;

typedef struct {
    const uint8_t *rom;
    uint32_t limit;      /* the ROM's bytes, at most 128 KB */
    k007232_ch_t ch[2];
    uint8_t reg[14];
} k007232_t;

void k007232_reset(k007232_t *k, const uint8_t *rom, uint32_t size);
void k007232_write(k007232_t *k, unsigned reg, uint8_t v);   /* 12 (the volumes' port) is the board's */
void k007232_start(k007232_t *k, int ch);                    /* a read of 5 or 11, too */
/* the next sample (clock / 128): both channels, -64..63 times their volume times 2 */
int k007232_sample(k007232_t *k);
