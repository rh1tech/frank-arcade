/*
 * frank-arcade — the Wolf Unit's DMA chip: 1-8 bit pixels from the graphics
 * ROM into the 16-bit video RAM, with runs of nothing at a row's ends coded in
 * its first byte, scaling, flips, clipping. After MAME's (see row.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "row.h"

static inline __attribute__((always_inline)) void put(uint16_t *d, uint32_t px, int zero, int nonzero, uint32_t pal,
                                                      uint32_t color) {
    if (px) {
        if (nonzero == COPY) *d = (uint16_t)(pal | px);
        else if (nonzero == COLOR) *d = (uint16_t)color;
    } else {
        if (zero == COPY) *d = (uint16_t)pal;
        else if (zero == COLOR) *d = (uint16_t)color;
    }
}

/* the pixels one after another: as many as fit are taken from each word */
static inline __attribute__((always_inline)) void span_plain(const span_t *s, int zero, int nonzero, uint32_t bpp) {
    const uint32_t mask = (1u << bpp) - 1, per = 25 / bpp, pal = s->pal, color = s->color;
    const int step = s->step;
    uint32_t bit = s->bit;
    uint16_t *d = s->d;
    for (int n = s->n; n > 0;) {
        uint32_t v = bits(s->src, bit), k = (uint32_t)n < per ? (uint32_t)n : per;
        n -= (int)k;
        bit += k * bpp;
        do {
            put(d, v & mask, zero, nonzero, pal, color);
            d += step;
            v >>= bpp;
        } while (--k);
    }
}

static inline __attribute__((always_inline)) void span_scaled(const span_t *s, int zero, int nonzero) {
    const uint32_t bpp = s->bpp, mask = (1u << bpp) - 1, pal = s->pal, color = s->color, xstep = s->xstep;
    const int step = s->step;
    uint32_t f = s->frac;
    uint16_t *d = s->d;
    for (int n = s->n; n > 0; n--) {
        put(d, bits(s->src, s->bit + (f >> 8) * bpp) & mask, zero, nonzero, pal, color);
        d += step;
        f += xstep;
    }
}

#define SPANS(name, z, nz) \
    static void ARC_HOT("blit") name##_x(const span_t *s) { span_plain(s, z, nz, s->bpp); } \
    static void ARC_HOT("blit") name##_s(const span_t *s) { span_scaled(s, z, nz); }
SPANS(p0, COPY, SKIP)
SPANS(p1, SKIP, COPY)
SPANS(p01, COPY, COPY)
SPANS(c0, COLOR, SKIP)
SPANS(c0p1, COLOR, COPY)
SPANS(c1, SKIP, COLOR)
SPANS(p0c1, COPY, COLOR)

static void ARC_HOT("blit") p1_4(const span_t *s) { span_plain(s, SKIP, COPY, 4); }
static void ARC_HOT("blit") p1_5(const span_t *s) { span_plain(s, SKIP, COPY, 5); }
static void ARC_HOT("blit") p1_6(const span_t *s) { span_plain(s, SKIP, COPY, 6); }
static void ARC_HOT("blit") p1_8(const span_t *s) { span_plain(s, SKIP, COPY, 8); }

static void ARC_HOT("blit") fill(const span_t *s) {
    uint16_t *d = s->step > 0 ? s->d : s->d - (s->n - 1);
    for (int n = s->n; n > 0; n--) *d++ = s->color;
}

static const span_fn plain_fn[16] = {NULL, p0_x, p1_x, p01_x, c0_x, c0_x, c0p1_x, c0p1_x,
                                     c1_x, p0c1_x, c1_x, p0c1_x, fill, fill, fill, fill};
static const span_fn scaled_fn[16] = {NULL, p0_s, p1_s, p01_s, c0_s, c0_s, c0p1_s, c0p1_s,
                                      c1_s, p0c1_s, c1_s, p0c1_s, fill, fill, fill, fill};

static uint32_t row_bits(uint32_t offset) { return bits(wolf_gfx(offset >> 3, 2), offset & 7); }

void wolf_blit_spans(const wolf_blit_t *b, uint16_t *vram, span_fn fn) {
    const row_fmt_t f = row_fmt(b);
    span_t s = {.bpp = f.bpp, .pal = b->palette, .color = (uint16_t)(b->palette | b->color), .xstep = b->xstep,
                .step = f.xflip ? -1 : 1};
    uint32_t offset = b->offset;
    int sy = b->ypos;
    STAT(blits++);
    STAT(mode[b->command & 15]++);
    STAT(bpp[f.bpp & 7]++);
    STAT(scaled += f.scale);
    for (int iy = 0; iy < b->height << 8;) {
        const bool seen = sy >= b->topclip && sy <= b->botclip;
        const uint8_t *src = seen || f.skip ? wolf_gfx(offset >> 3, seen ? f.rowbytes : 2) : NULL;
        const uint32_t first = src ? bits(src, offset & 7) : 0;
        if (seen) row_draw(b, &f, offset, src, vram + (sy << 9), b->leftclip, b->rightclip, fn, &s);
        sy = (f.yflip ? sy - 1 : sy + 1) & 0x1ff;
        ROW_NEXT(b, &f, offset, iy, first, row_bits);
    }
}

void wolf_blit(const wolf_blit_t *b, uint16_t *vram) {
    const uint32_t bpp = row_fmt(b).bpp;
    span_fn fn = (b->xstep != 0x100 ? scaled_fn : plain_fn)[b->command & 15];
    if (!fn) return;
    if (fn == p1_x) fn = bpp == 4 ? p1_4 : bpp == 5 ? p1_5 : bpp == 6 ? p1_6 : bpp == 8 ? p1_8 : p1_x;
    wolf_blit_spans(b, vram, fn);
}
