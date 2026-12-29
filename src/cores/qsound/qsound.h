/*
 * frank-arcade — Capcom's QSound: a DSP16 with a program of its own, played
 * here as what that program does. After MAME's qsoundhle.cpp (superctr,
 * Valley Bell).
 *
 * The panning and filter tables are the DSP's ROM (dl-1425.bin). Without it
 * the voices are panned by the square root of the way and nothing is
 * filtered: the same music, less wide.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t bank, phase, rate;
    int16_t addr, loop_len, end, volume, echo;
} qs_voice_t;
typedef struct {
    uint16_t start, end, bank, flag, at;
    int16_t volume, now, step;
} qs_adpcm_t;
typedef struct {
    int16_t taps, pos;
    uint16_t table;
    int16_t tap[95], line[95];
} qs_fir_t;
typedef struct {
    int16_t delay, volume, wr, rd;
    int16_t line[51];
} qs_delay_t;

typedef struct {
    uint8_t mute;              /* 1: the voices, 2: the ADPCM */
    uint16_t pan[19], state, next, delay_update, echo_end;
    int16_t out[19], echo_back, echo_len, echo_last, echo_pos, count;
    qs_voice_t v[16];
    qs_adpcm_t a[3];
    qs_fir_t fir[2], alt[2];
    qs_delay_t wet[2], dry[2];
    int16_t echo[1024];
} qsound_t;

#define QSOUND_DSP_WORDS 4096
/* dsp: the ROM's words, or room for them to be made up (`have` false) */
void qsound_init(qsound_t *q, const uint8_t *rom, uint32_t size, uint16_t *dsp, bool have);
void qsound_reset(qsound_t *q);

/* The samples packed, nothing lost: 64 of them as they are or as the steps between them, in as many bits as the
 * widest needs. 16 such blocks (1 KB) stand in a row and have a head. (QSOUND_PACKED) */
#ifdef QSOUND_RICE
/* Tighter, and a little slower: a block is its samples, the steps between them (0x10) or those steps' own steps (0x30), in
 * `how` & 15 bits each or (0x40) as Rice codes with so many low bits. One of steps has its first sample before them */
typedef struct {
    uint32_t at;                                   /* bytes into the packed ones */
    uint8_t how[16], len[16];                      /* bytes */
} qs_kb_t;
#define QS_BEFORE(kb) 0
#else
typedef struct {
    uint32_t at;                                   /* bytes into the packed ones */
    uint8_t how[16];                               /* bits (0-8); 0x10: steps */
    int8_t before[16];                             /* the sample before the block */
} qs_kb_t;
#define QS_BEFORE(kb) ((kb).before[0])
#endif
uint32_t qsound_pack(const int8_t *s, int before, qs_kb_t *kb, uint8_t *to);   /* 1 KB: bytes of `to` (up to 1024) used */
/* those from `split` on are in `rest`, the others in `packed` */
void qsound_packed(const qs_kb_t *kb, const uint8_t *packed, uint32_t split, const uint8_t *rest);
void qsound_loaded(qsound_t *q);                   /* its state is another's */
void qsound_write(qsound_t *q, uint8_t reg, uint16_t v);
void qsound_sample(qsound_t *q, int16_t *lr);      /* 60 MHz / 2 / 1248: 24038 Hz */
