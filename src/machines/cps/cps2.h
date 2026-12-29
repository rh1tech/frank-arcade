/*
 * frank-arcade — a CPS-2 board's own: its ROMs, its key, its sound.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "cps.h"

/* R_GFX: the graphics, then the samples: both go into the flash */
enum { R_GFX, R_MAIN, R_Z80, R_KEY, R_DSP, R_COUNT };
extern const rom_set_t cps2_sets[CPS2_SETS];
extern const rom_region_t cps2_regions[R_COUNT];

/* the first 8 MB of graphics are objects only, in 16x16; the layers have the next 8; what is past those is objects' again */
#define CELLS 0x10000u
#define LAYERS_SIZE ((TILES_SIZE < 0x1000000u ? TILES_SIZE : 0x1000000u) - CELLS * 128)
#ifdef LAYER_CELLS
#define FOUR 128u
#else
#define FOUR 512u                  /* their biggest tiles: these are kept in one piece */
#endif
#define FOURS (LAYERS_SIZE / FOUR)
#define MORE (TILES_SIZE > 0x1000000u ? (TILES_SIZE - 0x1000000u) / 128 : 0u)

/* Graphics that no flash holds (32 MB): PACKED_CELLS (8, 16) of 128 bytes together, deflated, and unpacked into a cache in
 * PSRAM when a picture has them: all of that on core 0, as it writes the picture down */
#ifdef PACKED_CELLS
#include "cores/inflate/inflate.h"
#define GROUP (PACKED_CELLS * 128u)
#define GROUPS (TILES_SIZE / GROUP)
uint32_t cps2_packed(uint32_t n, uint32_t pic);   /* the 64 bytes `n` of them all: where in cps_gfx they are, kept until picture `pic` is drawn; ~0: nothing to see */
uint32_t cps2_unpacked(uint32_t n);               /* the same, of a picture's: they are there */
void cps2_cache_empty(void);
bool cps2_cache_init(void);                       /* (after all else has its memory) */
#define UNPACK_BYTES (sizeof(inflate_t) + GROUP + 8)
void cps2_cache_sram(void *work);                 /* UNPACK_BYTES of it, wanted during a picture only */
void cps2_cache_stat(void);
#endif

#ifdef LAYER_CELLS
#define PAUSE_ASIDE 1               /* little memory is left: the menus put aside the work RAM only (cps2_pause) */
#endif

/* the encrypted program (cps2crypt.c) */
#define CPS2_BLOCK 1024u
uint32_t cps2_encrypted(const uint8_t *key);
bool cps2_decrypt(const uint8_t *rom, uint8_t *const *dec, uint32_t n, const uint8_t *key, uint32_t from, uint32_t to);

#include "cps_qsound.h"
