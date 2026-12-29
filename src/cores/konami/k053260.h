/*
 * frank-arcade — Konami's 053260: four voices of PCM or ADPCM, and two bytes
 * each way between the CPUs. After MAME's k053260.cpp (Ernesto Corvi,
 * Alex W. Jackson).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t start, position;
    uint16_t counter, length, pitch;
    uint8_t volume, pan, playing, loop, adpcm, reverse;
    int8_t output;
    int32_t mul[2];
} k053260_voice_t;

typedef struct {
    const uint8_t *rom;
    uint32_t mask;                   /* the ROM's bytes - 1 */
    uint8_t port[4];                 /* 0, 1: to the sound's CPU; 2, 3: from it */
    uint8_t keyon, mode;
    k053260_voice_t v[4];
} k053260_t;

void k053260_reset(k053260_t *k, const uint8_t *rom, uint32_t size);
void k053260_write(k053260_t *k, unsigned reg, uint8_t v);
uint8_t k053260_read(k053260_t *k, unsigned reg);
/* n samples (clock / 64) go by unheard: what a CPU sees of them */
void k053260_pass(k053260_t *k, uint32_t n);
/* the next sample, added to lr[0..1] */
void k053260_sample(k053260_t *k, int32_t *lr);
