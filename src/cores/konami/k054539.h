/*
 * frank-arcade — Konami's 054539: eight voices of 8 or 16 bit PCM or 4 bit
 * DPCM, each panned and with an echo. After MAME's k054539.cpp (Olivier
 * Galibert).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define K054539_ECHO 0x2000u         /* samples of its RAM the echo goes round in */

typedef struct {
    uint32_t pos;                    /* where the voice was left; its fraction and last two samples */
    int32_t pfrac, val, pval;
    int32_t lvol, rvol, evol;        /* from the registers (dirty), 14 fraction bits */
} k054539_voice_t;

typedef struct {
    uint32_t mask;                   /* the ROM's bytes - 1 */
    uint32_t ptr;                    /* the data port's */
    uint16_t echo_at;
    uint8_t bank, dirty;             /* dirty: a bit for each voice whose volumes are to be worked out */
    uint8_t regs[0x230], latch[8][3];
    k054539_voice_t v[8];
} k054539_t;

void k054539_reset(k054539_t *k, uint32_t size);
void k054539_write(k054539_t *k, unsigned reg, uint8_t v);
/* `ram`: its 32 KB for the data port, or NULL */
uint8_t k054539_read(k054539_t *k, unsigned reg, const uint8_t *rom, const uint8_t *ram);
/* n samples (clock / 384) go by unheard: which voices play on */
void k054539_pass(k054539_t *k, uint32_t n, const uint8_t *rom);
/* the next sample to lr[0..1], a voice at its loudest a quarter of 16 bits */
void k054539_sample(k054539_t *k, const uint8_t *rom, int16_t *echo, int32_t *lr);
