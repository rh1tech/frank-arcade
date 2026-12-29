/*
 * frank-arcade — the Wolf Unit's picture, without its video RAM where that can
 * be: the game clears a page, draws it with the DMA chip and shows it, so a page
 * is kept as the list of what was drawn (a log) and drawn from that straight
 * into the frame buffer in SRAM, in bands of rows behind the display's beam
 * (core 1). When the CPU reads or writes a page itself, or a log is full, the
 * page is drawn into the video RAM (PSRAM) and shown from there.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "wolf.h"

/* where the picture is taken from this frame */
typedef struct {
    bool on;
    int16_t row, col;          /* the video RAM's, at the picture's corner */
    int16_t x0, x1;            /* its columns outside of these are black */
} view_t;

extern uint16_t vram[];
extern uint16_t pal[32768];    /* xRGB555, the machine's */

uint32_t draw_fill(uint32_t w, uint32_t n, uint16_t v);
extern uint32_t draw_fill_next;
bool draw_idle(void);
bool draw_peek(uint32_t w, bool read);
void draw_poke(uint32_t w);
void draw_begin(uint16_t *fb, uint16_t *lut, uint16_t *band, void *ahead);   /* ahead: DRAW_AHEAD bytes */
#define DRAW_AHEAD 5648
void draw_reset(void);                        /* everything from the video RAM */
void draw_blit(const wolf_blit_t *b);
void draw_row_out(uint32_t row);              /* the CPU's row register is read from here: 2 rows */
void draw_row_in(uint32_t row, const uint16_t *two, bool uniform);
void draw_touch(uint32_t row);                /* the CPU is about to use this row itself */
void draw_flush(void);                        /* both pages into the video RAM */
void draw_palette(uint32_t i);                /* entry i has changed */
void draw_show(const view_t *v);              /* the frame is complete: to core 1 */
void draw_stop(void);                         /* nothing waits to be drawn (core 1 is not in draw_work) */
bool draw_work(uint32_t beam);                /* core 1 */

typedef struct { uint32_t shown, same, dropped, flushes, thinned, copied, bands, late; } draw_stat_t;
extern draw_stat_t draw_stat;
