/*
 * frank-arcade — Konami's boards of 1991 with the 053245 (GX063, GX064), and
 * X-Men's of 1992 with the 053247 (GX065): what their files share. A game is a header of its own (GX_GAME) and a file.
 *
 * After MAME's tmnt2.cpp, k052109.cpp, k053244_k053245.cpp and k053251.cpp
 * (Nicola Salmoria, Fabio Priuli, Acho A. Tang, R. Belmont; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "machines/machine.h"
#include GX_GAME

#define GX_H 224

enum { R_MAIN, R_Z80, R_TILES, R_SPRITES, R_SAMPLES, R_EEPROM, R_COUNT };
extern uint8_t *gx_rom[R_COUNT];
extern const rom_set_t gx_sets[GX_SETS];
extern const uint8_t gx_starts[GX_SETS];
extern const rom_region_t gx_regions[R_COUNT];

/* the 68000's 16 KB, and the 16 the sprites' chip sees an eighth of, behind the two frame buffers */
#define GX_FB (2u * GX_W * GX_H * 2u)
#define gx_ram (machine_fast + GX_FB)
#define gx_spr (machine_fast + GX_FB + 0x4000u)
#ifdef GX065                       /* its sprites are half of that, the Z80's 8 KB behind them */
#define gx_z80_ram (gx_spr + 0x2000u)
#define SPRITES 256
#define TILES_SIZE 0x200000u
#define TILE_RAM 0x6000u          /* the codes' high bytes too */
#else
#define SPRITES 128
#define TILES_SIZE 0x100000u
#define TILE_RAM 0x4000u
#endif
_Static_assert(GX_FB + 0x8000u <= MACHINE_FAST, "the machine's memory");

/* the video chips' state, as the 68000 leaves it */
typedef struct {
    uint8_t tile_ram[TILE_RAM];     /* the 052109's: colours, codes, registers */
    uint8_t scroll[2][0x240];     /* its scroll registers latched at the end of the vertical blank */
    uint8_t scroll_ctrl_now, scroll_ctrl;
    uint8_t char_bank[4], rom_subbank, addr_map, tile_flip, rmrd, irq_on;
#ifndef GX065
    uint16_t sprite[128][8];      /* the 053245's buffer */
#endif
    uint8_t sreg[16], sbank;      /* the 053244, 053246 */
    uint8_t pri[16];              /* the 053251 */
    uint8_t dim_c, dim_v;
#ifndef GX065
    uint8_t pal_ram[0x1000];
#endif
    uint32_t pal_new[4];          /* a bit for each 16 colours not yet in pal */
    uint16_t pal[0x800];          /* the same dimmed, BGR555 */
    uint16_t dim[8];              /* how much, of 256, by 256 colours */
} gx_video_t;
extern gx_video_t gx_v;
#ifdef GX065
extern uint8_t gx_pal_ram[0x1000];        /* seldom read */
#else
#define gx_pal_ram gx_v.pal_ram
#endif

#ifdef GX065
extern const machine_store_t gx_store;    /* the sprites are in the flash */
bool gx_sprites_init(int set);
#endif
void gx_video_init(void);                 /* unpacks the graphics ROMs in place */
void gx_video_reset(void);
uint8_t gx_k052109_read(unsigned offset);
void gx_k052109_write(unsigned offset, uint8_t v);
uint8_t gx_k053244_read(unsigned offset);
void gx_k053244_write(unsigned offset, uint8_t v);
void gx_video_vblank_end(void);           /* the scroll registers */
void gx_video_draw(uint16_t *fb);

/* ---- sound: `at`: Z80 cycles (half the 68000's) into the frame ---- */
void gx_sound_init(void);
void gx_sound_reset(void);
void gx_sound_port(uint32_t at, unsigned port, uint8_t v);
void gx_sound_volume(uint32_t at, unsigned on, unsigned v);   /* GX065's 054321: 0..64 */
uint8_t gx_sound_read(uint32_t at, unsigned port);
void gx_sound_irq(uint32_t at);
void gx_sound_frame(uint32_t cycles);     /* the frame is over */
bool gx_audio_begin(void);
int gx_audio(int16_t *lr, int max);
void gx_set_voices(uint32_t on);
int gx_sound_blocks(machine_block_t *b);  /* save states */
void gx_sound_saving(void);
void gx_sound_loaded(void);
