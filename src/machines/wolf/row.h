/*
 * frank-arcade — a row of a DMA chip's picture, for the two that draw it:
 * wolf_blit.c (into the video RAM) and draw.c (into what is shown). What it
 * draws is MAME's midtunit_v.cpp dma_draw (Alex Pasadyn, Zsolt Vasvari,
 * Ernesto Corvi, Aaron Giles; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <string.h>

#include "wolf.h"

#define ROW_INLINE static inline __attribute__((always_inline))

/* zero and nonzero pixels: skipped, the pixel (palette | pixel), the colour */
enum { SKIP, COPY, COLOR };

typedef struct {
    const uint8_t *src;    /* the row's bytes; */
    uint32_t bit;          /* the first pixel's bit in them */
    uint16_t *d;
    int n, step;           /* pixels, +1 or -1 */
    uint32_t bpp;
    uint16_t pal, color;
    uint32_t frac, xstep;  /* scaling: 8.8 from the first pixel */
} span_t;

ROW_INLINE uint32_t bits(const uint8_t *p, uint32_t bit) {
    uint32_t v;
    memcpy(&v, p + (bit >> 3), 4);
    return v >> (bit & 7);
}

typedef void (*span_fn)(const span_t *);
/* each run of a blit's pixels, given to fn; vram: where d counts from (wolf_blit.c) */
void wolf_blit_spans(const wolf_blit_t *b, uint16_t *vram, span_fn fn);

typedef struct {
    uint32_t bpp, rowbytes;   /* rowbytes: read of a row at most */
    int preskip, postskip;
    bool skip, xflip, yflip, scale;
} row_fmt_t;

ROW_INLINE row_fmt_t row_fmt(const wolf_blit_t *b) {
    const uint32_t cmd = b->command, bpp = ((cmd >> 12) & 7) ? (cmd >> 12) & 7 : 8;
    return (row_fmt_t){.bpp = bpp, .rowbytes = (uint32_t)(b->width * (int)bpp + 7) / 8 + 6,
                       .preskip = (cmd >> 8) & 3, .postskip = (cmd >> 10) & 3, .skip = cmd & 0x80,
                       .xflip = cmd & 0x10, .yflip = cmd & 0x20, .scale = b->xstep != 0x100 || b->ystep != 0x100};
}

/* the row whose bytes `src` points at (from bit `offset` & 7 on), seen between
 * the columns left and right of `row` */
ROW_INLINE void row_draw(const wolf_blit_t *b, const row_fmt_t *f, uint32_t offset, const uint8_t *src, uint16_t *row,
                         int left, int right, span_fn fn, span_t *s) {
    const uint32_t xstep = b->xstep, bpp = f->bpp;
    uint32_t bit0 = offset & 7;
    int ix = 0, width = b->width << 8, sx = b->xpos;
    if (f->skip) {
        const uint32_t v = bits(src, bit0);
        const int pre = (int)(v & 15) << f->preskip, post = (int)(v >> 4 & 15) << f->postskip;
        const int tx = xstep == 0x100 ? pre : (pre << 8) / (int)xstep;
        bit0 += 8;
        sx = (f->xflip ? sx - tx : sx + tx) & 0x3ff;
        ix = tx * (int)xstep;
        width -= post << 8;
    }
    if (ix < b->startskip << 8) {
        const int tx = ((b->startskip << 8) - ix) / (int)xstep * (int)xstep;
        ix += tx;
        bit0 += (uint32_t)(tx >> 8) * bpp;
    }
    if ((width >> 8) > b->width - b->endskip) width = (b->width - b->endskip) << 8;
    if (ix >= width) return;
    int n = xstep == 0x100 ? (width - ix + 255) >> 8 : (int)(((uint32_t)(width - ix) + xstep - 1) / xstep);
    while (n > 0) {   /* once, or again past the edge of the 1024 */
        int run = f->xflip ? sx + 1 : 0x400 - sx;
        if (run > n) run = n;
        int a, z;     /* the run's pixels shown: a to z */
        if (!f->xflip) a = left > sx ? left - sx : 0, z = right - sx + 1;
        else a = sx > right ? sx - right : 0, z = sx - left + 1;
        if (z > run) z = run;
        if (z > a) {
            s->n = z - a;
            s->d = row + (f->xflip ? sx - a : sx + a);
            s->src = src;
            if (xstep == 0x100) s->bit = bit0 + (uint32_t)a * bpp;
            else s->frac = ((uint32_t)ix & 255) + (uint32_t)a * xstep, s->bit = bit0;
            fn(s);
            STAT(pixels += (uint32_t)s->n);
            STAT(rows++);
            STAT(src_bytes += xstep == 0x100 ? ((uint32_t)s->n * bpp + 7) / 8 : (((uint32_t)s->n * xstep >> 8) * bpp + 7) / 8);
        }
        n -= run;
        if (n > 0) {
            if (xstep == 0x100) bit0 += (uint32_t)run * bpp;
            else {
                const uint32_t q = ((uint32_t)ix & 255) + (uint32_t)run * xstep;
                bit0 += (q >> 8) * bpp;
                ix = (int)(q & 255);
            }
            sx = f->xflip ? 0x3ff : 0;
        }
    }
}

/* the source's next row: its first bit, *iy (8.8 rows) moved on. first: the
 * row's first 8 bits; get: bits(...) at a place, for the rows passed over */
ROW_INLINE uint32_t row_len(const wolf_blit_t *b, const row_fmt_t *f, uint32_t first) {
    if (!f->skip) return (uint32_t)b->width * f->bpp;
    const int w = b->width - ((int)(first & 15) << f->preskip) - ((int)(first >> 4 & 15) << f->postskip);
    return 8 + (w > 0 ? (uint32_t)w * f->bpp : 0);
}
#define ROW_NEXT(b, f, offset, iy, first, get) do { \
    int k_ = (iy) >> 8; \
    (iy) += (f)->scale ? (int)(b)->ystep : 0x100; \
    k_ = ((iy) >> 8) - k_; \
    if (k_ > 0) (offset) += row_len(b, f, first); \
    for (k_--; k_ > 0; k_--) (offset) += row_len(b, f, (f)->skip ? get(offset) : 0); \
} while (0)
