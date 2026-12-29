/*
 * frank-arcade — Konami's TMNT board (GX963): what its files share.
 *
 * After MAME's tmnt.cpp, k052109.cpp and k051960.cpp (Nicola Salmoria,
 * Fabio Priuli, Acho A. Tang, R. Belmont; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "machines/machine.h"

#define TMNT_W 320
#define TMNT_H 224

enum { R_MAIN, R_Z80, R_TILES, R_SPRITES, R_PROMS, R_K007232, R_UPD, R_TITLE, R_COUNT };
extern uint8_t *tmnt_rom[R_COUNT];

extern const rom_set_t tmnt_sets[];
extern const int tmnt_n_sets;
extern const rom_region_t tmnt_regions[R_COUNT];

/* the video chips' state, as the 68000 leaves it */
typedef struct {
    uint8_t tile_ram[0x4000];     /* the 052109's: colours, codes, registers */
    uint8_t scroll[2][0x240];     /* its scroll registers latched at the end of the vertical blank */
    uint8_t scroll_ctrl_now, scroll_ctrl;
    uint8_t char_bank[4], rom_subbank, addr_map, tile_flip, rmrd;
    uint8_t sprite_ram[0x400], sprite_buf[0x400];
    uint8_t spr_ctrl, spr_shadow, spr_bank[3], spr_offset;   /* the 051937's */
    uint8_t priority;
    uint8_t pal_ram[0x800];
    uint16_t pal[0x400];          /* the same, BGR555 */
} tmnt_video_t;
extern tmnt_video_t tmnt_v;

void tmnt_video_init(void);                 /* unpacks the graphics ROMs in place */
void tmnt_video_reset(void);
uint8_t tmnt_k052109_read(unsigned offset);
void tmnt_k052109_write(unsigned offset, uint8_t v);
uint8_t tmnt_k051937_read(unsigned offset, uint32_t since_vblank);
void tmnt_k051937_write(unsigned offset, uint8_t v);
uint8_t tmnt_k051960_read(unsigned offset);
void tmnt_video_vblank(void);               /* its start: the sprites' DMA */
void tmnt_video_vblank_end(void);           /* the scroll registers */
void tmnt_video_draw(uint16_t *fb);

/* ---- sound: the Z80 a frame behind the 68000's writes to it ---- */
void tmnt_sound_init(void);
void tmnt_sound_reset(void);
void tmnt_sound_latch(uint32_t at, uint8_t v);   /* at: 68000 cycles into the frame */
void tmnt_sound_irq(uint32_t at);
void tmnt_sound_frame(uint32_t cycles);          /* the Z80 through a frame of 68000 cycles */
bool tmnt_audio_begin(void);
int tmnt_audio(int16_t *lr, int max);
void tmnt_set_voices(uint32_t on);
int tmnt_sound_blocks(machine_block_t *b);       /* save states */
void tmnt_sound_saving(void);
void tmnt_sound_loaded(void);
