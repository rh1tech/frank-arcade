/*
 * frank-arcade — Capcom's boards of two Z80s: 1942 (1984), 1943 (1987).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include CAP8_GAME
#include "machines/machine.h"

enum { R_MAIN, R_SOUND, R_CHARS, R_TILES, R_OBJ, R_PROMS,
#if !GAME_1942
       R_TILES2, R_MAPS, R_MCU,
#endif
       R_COUNT };

extern const rom_region_t cap8_regions[R_COUNT];
extern const rom_set_t cap8_sets[];
extern const machine_dip_t cap8_dips[];
extern uint8_t *cap8_rom[R_COUNT];

/* the picture, upright: the board's 256 x 224, a quarter turned */
#define CAP8_W 224u
#define CAP8_H 256u
/* in machine_fast behind the two frame buffers: what the CPUs run from and their memory */
#define CAP8_FB (2u * CAP8_W * CAP8_H * 2u)
typedef struct {
    uint8_t rom[0x8000];         /* the main CPU's, as far as it is not switched */
    uint8_t sound_rom[0x8000];
    uint8_t ram[0x1000];
    uint8_t sprites[0x1000];
    uint8_t video[0x800];        /* the characters' codes and colours */
    uint8_t sound_ram[0x800];
} cap8_fast_t;
#define cap8_f ((cap8_fast_t *)(machine_fast + CAP8_FB))
_Static_assert(CAP8_FB + sizeof(cap8_fast_t) <= MACHINE_FAST, "the board's memory");

/* ---- the picture's registers ---- */
typedef struct {
#if GAME_1942
    uint8_t bg[0x400];
    uint8_t scroll[2], bank;
#else
    uint8_t drawn[0x200];        /* the sprites as last copied: 4 bytes of each 32 */
    uint8_t scroll[8];           /* d800: x, x, y, the back's x, x */
    uint8_t layers, chars;
#endif
} cap8_video_t;
extern cap8_video_t cap8_v;
bool cap8_video_init(void);
void cap8_video_draw(uint16_t *fb);

/* ---- the sound's Z80 (cap8_sound.c): `at`, its clocks since the frame's start ---- */
void cap8_sound_init(void);
void cap8_sound_reset(void);
void cap8_sound_latch(uint32_t at, int n, uint8_t v);
void cap8_sound_irq(uint32_t at);
void cap8_sound_hold(uint32_t at, bool on);          /* its reset */
void cap8_sound_frame(uint32_t clocks);
bool cap8_audio_begin(void);
int cap8_audio(int16_t *lr, int max);
void cap8_set_voices(uint32_t on);
int cap8_sound_blocks(machine_block_t *b);
void cap8_sound_saving(void);
void cap8_sound_loaded(void);

/* the two Z80s take turns: whose pages and callbacks they are */
extern bool cap8_sounding;
uint8_t cap8_sound_read(uint16_t a);
void cap8_sound_write(uint16_t a, uint8_t v);
