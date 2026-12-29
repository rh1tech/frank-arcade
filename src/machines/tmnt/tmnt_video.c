/*
 * frank-arcade — TMNT's picture: Konami's 052109/051962 (three layers of
 * tiles) and 051960/051937 (128 sprites), drawn whole at the vertical blank.
 *
 * After MAME's k052109.cpp and k051960.cpp (Fabio Priuli, Acho A. Tang,
 * R. Belmont) and tmnt.cpp (Nicola Salmoria and others); BSD-3-Clause.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "tmnt.h"

#define HOT ARC_HOT("tmnt_video")
#define V tmnt_v
tmnt_video_t tmnt_v;

#define TILES 0x8000u
#define SPRITES 0x4000u
static uint32_t tile_blank[TILES / 32], sprite_blank[SPRITES / 32];   /* a bit each: nothing to draw */

static inline const uint32_t *tile_rom(void) { return (const uint32_t *)tmnt_rom[R_TILES]; }
static inline const uint32_t *sprite_rom(void) { return (const uint32_t *)tmnt_rom[R_SPRITES]; }

/* ---- the ROMs. A tile's row is a little-endian word, its first pixel in the
 * top four bits: as they come. A sprite's 16x16 cell is 32 of them, 8x8
 * quarters; here each row's two words are put together (one XIP cache line). ---- */

static const uint8_t cell_at[32] = {   /* our word -> the chip's */
    0, 8, 1, 9, 2, 10, 3, 11, 4, 12, 5, 13, 6, 14, 7, 15,
    16, 24, 17, 25, 18, 26, 19, 27, 20, 28, 21, 29, 22, 30, 23, 31,
};

/* the sprite ROM's address lines, crossed by a PROM according to the size the
 * sprites of that part of it have (from MAME, from the schematics) */
static const uint8_t bit_pick[10][8] = {
    {3, 3, 3, 3, 3, 3, 3, 3}, {0, 0, 5, 5, 5, 5, 5, 5}, {1, 1, 0, 0, 0, 7, 7, 7}, {2, 2, 1, 1, 1, 0, 0, 9},
    {4, 4, 2, 2, 2, 1, 1, 0}, {5, 6, 4, 4, 4, 2, 2, 1}, {6, 5, 6, 6, 6, 4, 4, 2}, {7, 7, 7, 7, 8, 6, 6, 4},
    {8, 8, 8, 8, 7, 8, 8, 6}, {9, 9, 9, 9, 9, 9, 9, 8},
};

void tmnt_video_init(void) {
    uint32_t *g = (uint32_t *)tmnt_rom[R_SPRITES];
    uint32_t *block = (uint32_t *)machine_fast;   /* (nothing is in it yet) */
    for (uint32_t at = 0; at < 0x80000; at += 0x400) {
        memcpy(block, g + at, 0x1000);
        if (!(at & 0xffff)) machine_busy();
        for (uint32_t cell = 0; cell < 0x400; cell += 32)
            for (uint32_t i = 0; i < 32; i++) {
                const uint32_t a = at + cell + cell_at[i];
                const unsigned entry = tmnt_rom[R_PROMS][a >> 11 & 0xff] & 7;
                uint32_t b = 0;
                for (int k = 0; k < 10; k++) b |= (a >> bit_pick[k][entry] & 1) << k;
                g[at + cell + i] = block[b];
            }
    }
    memset(tile_blank, 0, sizeof tile_blank);
    memset(sprite_blank, 0, sizeof sprite_blank);
    for (uint32_t t = 0; t < TILES; t++) {
        uint32_t or = 0;
        for (int i = 0; i < 8; i++) or |= tile_rom()[t * 8 + i];
        if (!or) tile_blank[t / 32] |= 1u << (t & 31);
    }
    machine_busy();
    for (uint32_t s = 0; s < SPRITES; s++) {
        uint32_t or = 0;
        for (int i = 0; i < 32; i++) or |= g[s * 32 + i];
        if (!or) sprite_blank[s / 32] |= 1u << (s & 31);
    }
}

void tmnt_video_reset(void) { memset(&V, 0, sizeof V); }

/* the ROM as the 68000's test of it reads it: a word's bits by plane */
static uint8_t planar_byte(uint32_t w, unsigned byte) {
    uint8_t v = 0;
    for (int i = 0; i < 8; i++) v = (uint8_t)(v << 1 | (w >> (28 - 4 * i + byte) & 1));
    return v;
}

/* ---- the 052109 ---- */

uint8_t tmnt_k052109_read(unsigned o) {
    if (!V.rmrd) return V.tile_ram[o & 0x3fff];
    const unsigned color = V.rom_subbank, bank = V.char_bank[color >> 2 & 3] >> 2;
    const unsigned code = (o & 0x1fff) >> 5 | (color & 3) << 8 | (color & 0x10) << 6 | (color & 0x0c) << 9 | bank << 13;
    const unsigned a = (code << 5 | (o & 0x1f)) & 0xfffff;
    return planar_byte(tile_rom()[a >> 2], a & 3);
}

void tmnt_k052109_write(unsigned o, uint8_t v) {
    o &= 0x3fff;
    V.tile_ram[o] = v;
    if ((o & 0x1fff) < 0x1800) return;
    switch (o) {
    case 0x1c00: V.addr_map = v; break;
    case 0x1c80: V.scroll_ctrl_now = v; break;
    case 0x1d80: V.char_bank[0] = v & 15, V.char_bank[1] = v >> 4; break;
    case 0x1f00: V.char_bank[2] = v & 15, V.char_bank[3] = v >> 4; break;
    case 0x1e00:
    case 0x3e00: V.rom_subbank = v; break;
    case 0x1e80: V.tile_flip = v & 7; break;
    default: break;
    }
}

void tmnt_video_vblank_end(void) {
    memcpy(V.scroll[0], V.tile_ram + 0x1800, 0x40);
    memcpy(V.scroll[0] + 0x40, V.tile_ram + 0x1a00, 0x200);
    memcpy(V.scroll[1], V.tile_ram + 0x3800, 0x40);
    memcpy(V.scroll[1] + 0x40, V.tile_ram + 0x3a00, 0x200);
    V.scroll_ctrl = V.scroll_ctrl_now;
}

/* ---- the 051960 and 051937 ---- */

static uint8_t sprite_rom_byte(unsigned byte) {
    const unsigned a = V.spr_offset | (unsigned)V.spr_bank[0] << 8 | (V.spr_bank[1] & 3u) << 16;
    const unsigned color = (V.spr_bank[1] & 0xfcu) >> 2 | (V.spr_bank[2] & 3u) << 6;
    const unsigned code = ((a & 0x3ffe0) >> 5 | (color & 0x10) << 9) & (SPRITES - 1), at = a & 0x1f;
    unsigned i = 0;
    while (cell_at[i] != at) i++;
    return planar_byte(sprite_rom()[code * 32 + i], byte & 3);
}

uint8_t tmnt_k051960_read(unsigned o) {
    o &= 0x3ff;
    if (!(V.spr_ctrl & 0x20)) return V.sprite_ram[o];
    V.spr_offset = (uint8_t)(o >> 2);
    return sprite_rom_byte(o);
}

uint8_t tmnt_k051937_read(unsigned o, uint32_t since_vblank) {
    o &= 7;
    if ((V.spr_ctrl & 0x20) && (o & 4)) return sprite_rom_byte(o);
    if (o || (V.spr_ctrl & 0x10)) return 0;
    /* busy: its DMA takes 32 of its 4-clock ticks a sprite shown, 18 one not */
    unsigned on = 0;
    for (int i = 0; i < 0x400; i += 8) on += V.sprite_buf[i] >> 7;
    return since_vblank * 3 < (on * 32 + (128 - on) * 18) * 4;
}

void tmnt_k051937_write(unsigned o, uint8_t v) {
    o &= 7;
    if (o == 0) V.spr_ctrl = v;
    else if (o == 1) V.spr_shadow = v & 7;
    else if (o < 5) V.spr_bank[o - 2] = v;
}

void tmnt_video_vblank(void) {
    if (!(V.spr_ctrl & 0x10)) memcpy(V.sprite_buf, V.sprite_ram, sizeof V.sprite_buf);
}

/* ---- drawing: the machine's lines 16..239 are the picture's 0..223 ---- */

#define TOP 16

typedef struct {
    uint32_t code;
    const uint16_t *pal;
    bool flip;
} tile_t;

static inline bool tile_get(tile_t *t, int layer, unsigned i, bool opaque) {
    static const uint8_t base[3] = {0, 32, 40};
    unsigned c = V.tile_ram[(unsigned)layer * 0x800 + i];
    unsigned bank = V.char_bank[c >> 2 & 3];
    if (!(V.addr_map & 0x40)) c = (c & 0xf3) | (bank & 3) << 2;
    bank >>= 2;
    t->code = (V.tile_ram[0x2000 + (unsigned)layer * 0x800 + i] | (c & 3) << 8 | (c & 0x10) << 6 | (c & 0x0c) << 9 |
               bank << 13) & (TILES - 1);
    if (!opaque && (tile_blank[t->code / 32] >> (t->code & 31) & 1)) return false;
    t->pal = V.pal + (base[layer] + (c >> 5)) * 16u;
    t->flip = (c & 2) && (V.tile_flip & 4);
    return true;
}

HOT static inline void row8(uint16_t *d, uint32_t w, const uint16_t *pal, bool opaque) {
    if (opaque) {
        for (int i = 0; i < 8; i++, w <<= 4) d[i] = pal[w >> 28];
    } else {
        for (; w; d++, w <<= 4)
            if (w >> 28) *d = pal[w >> 28];
    }
}

/* a tile's row at x, cut to the picture */
HOT static inline void row_at(uint16_t *line, int x, uint32_t w, const uint16_t *pal, bool opaque) {
    if (x >= 0 && x <= TMNT_W - 8) {
        row8(line + x, w, pal, opaque);
        return;
    }
    for (int i = 0; i < 8; i++, w <<= 4)
        if ((unsigned)(x + i) < TMNT_W && (opaque || w >> 28)) line[x + i] = pal[w >> 28];
}

HOT static void layer_draw(uint16_t *fb, int layer, bool opaque) {
    const int dx = layer ? 90 : 96;
    const uint8_t *sy = NULL, *sx = NULL;
    unsigned ctrl = 0;
    int xs = 0, ys = 0;
    if (layer) {
        ctrl = V.scroll_ctrl >> ((layer - 1) * 3) & 7;
        sy = V.scroll[layer - 1], sx = sy + 0x40;
        xs = sx[0] | sx[1] << 8, ys = sy[12];
    }
    const uint32_t *rom = tile_rom();
    if (!(ctrl & 6)) {   /* one scroll for all of it: a tile at a time */
        const int x0 = xs + dx, y0 = TOP + ys;
        for (int y = -(y0 & 7); y < TMNT_H; y += 8) {
            const unsigned row = (unsigned)(y + y0) >> 3 & 31;
            const int from = y < 0 ? -y : 0, to = y > TMNT_H - 8 ? TMNT_H - y : 8;
            for (int x = -(x0 & 7); x < TMNT_W; x += 8) {
                tile_t t;
                if (!tile_get(&t, layer, row << 6 | ((unsigned)(x + x0) >> 3 & 63), opaque)) continue;
                const uint32_t *w = rom + t.code * 8;
                uint16_t *d = fb + (y + from) * TMNT_W;
                for (int r = from; r < to; r++, d += TMNT_W) {
                    const uint32_t v = w[t.flip ? 7 - r : r];
                    if (v || opaque) row_at(d, x, v, t.pal, opaque);
                }
            }
        }
        return;
    }
    const unsigned mask = (ctrl & 3) == 3 ? 0xff : (ctrl & 3) == 2 ? 0xf8 : 0;
    for (int y = 0; y < TMNT_H; y++) {   /* scrolled by rows, by columns or both */
        const unsigned line = (unsigned)(y + TOP), k = (line & mask) * 2;
        xs = sx[k] | sx[k + 1] << 8;
        const int x0 = xs + dx;
        uint16_t *d = fb + y * TMNT_W;
        for (int x = -(x0 & 7); x < TMNT_W; x += 8) {
            const unsigned col = (unsigned)(x + x0) >> 3 & 63;
            const unsigned ty = (line + (ctrl & 4 ? sy[(col - ((unsigned)xs >> 3)) & 63] : (unsigned)ys)) & 0xff;
            tile_t t;
            if (!tile_get(&t, layer, (ty >> 3) << 6 | col, opaque)) continue;
            const uint32_t v = rom[t.code * 8 + (t.flip ? 7 - (ty & 7) : ty & 7)];
            if (v || opaque) row_at(d, x, v, t.pal, opaque);
        }
    }
}

/* a colour in shadow: three quarters of it. Bit 15 marks it, so that a second
 * shadow over it does nothing */
HOT static inline uint16_t shade(uint16_t c) {
    if (c & 0x8000) return c;
    uint32_t x = (c | (uint32_t)c << 16) & 0x03e07c1f;   /* the channels apart, all three at once */
    x = ((x * 3 + 0x00400802) >> 2) & 0x03e07c1f;
    return (uint16_t)(0x8000 | x | x >> 16);
}

HOT static inline void pixel(uint16_t *d, unsigned p, const uint16_t *pal, bool shadow) {
    if (!p) return;
    if (shadow && p == 15) *d = shade(*d);
    else *d = pal[p];
}

/* a 16x16 cell at sx, sy (the picture's), shown zw x zh */
HOT static void cell_draw(uint16_t *fb, unsigned code, const uint16_t *pal, bool fx, bool fy, int sx, int sy, int zw,
                          int zh, bool shadow) {
    if (zw <= 0 || zh <= 0 || sx >= TMNT_W || sy >= TMNT_H || sx + zw <= 0 || sy + zh <= 0) return;
    if (sprite_blank[code / 32] >> (code & 31) & 1) return;
    const uint32_t *rom = sprite_rom() + code * 32;
    const int y0 = sy < 0 ? -sy : 0, y1 = sy + zh > TMNT_H ? TMNT_H - sy : zh;
    const int x0 = sx < 0 ? -sx : 0, x1 = sx + zw > TMNT_W ? TMNT_W - sx : zw;
    uint16_t *line = fb + (sy + y0) * TMNT_W + sx;
    const uint32_t ystep = (16u << 16) / (unsigned)zh, xstep = (16u << 16) / (unsigned)zw;
    for (int y = y0; y < y1; y++, line += TMNT_W) {
        unsigned r = (fy ? (unsigned)(zh - 1 - y) : (unsigned)y) * ystep >> 16;
        const uint32_t w0 = rom[r * 2], w1 = rom[r * 2 + 1];
        if (!(w0 | w1)) continue;
        if (zw == 16 && x0 == 0 && x1 == 16) {
            if (!fx) {
                uint16_t *d = line;
                for (uint32_t w = w0; w; w <<= 4, d++) pixel(d, w >> 28, pal, shadow);
                d = line + 8;
                for (uint32_t w = w1; w; w <<= 4, d++) pixel(d, w >> 28, pal, shadow);
            } else {
                uint16_t *d = line;
                for (uint32_t w = w1; w; w >>= 4, d++) pixel(d, w & 15, pal, shadow);
                d = line + 8;
                for (uint32_t w = w0; w; w >>= 4, d++) pixel(d, w & 15, pal, shadow);
            }
            continue;
        }
        for (int x = x0; x < x1; x++) {
            const unsigned c = (fx ? (unsigned)(zw - 1 - x) : (unsigned)x) * xstep >> 16;
            pixel(line + x, (c < 8 ? w0 >> (28 - 4 * c) : w1 >> (60 - 4 * c)) & 15, pal, shadow);
        }
    }
}

HOT static void sprites_draw(uint16_t *fb) {
    static const uint8_t xo[8] = {0, 1, 4, 5, 16, 17, 20, 21}, yo[8] = {0, 2, 8, 10, 32, 34, 40, 42};
    static const uint8_t widths[8] = {1, 2, 1, 2, 4, 2, 4, 8}, heights[8] = {1, 1, 2, 2, 2, 4, 4, 8};
    static const uint8_t zoomy_tab[64] = {
        0x00, 0x01, 0x03, 0x05, 0x07, 0x09, 0x0a, 0x0c, 0x0e, 0x0f, 0x11, 0x12, 0x14, 0x15, 0x16, 0x18,
        0x19, 0x1a, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29,
        0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2e, 0x2f, 0x30, 0x31, 0x31, 0x32, 0x33, 0x34, 0x34, 0x35, 0x36,
        0x36, 0x37, 0x38, 0x38, 0x39, 0x39, 0x3a, 0x3b, 0x3b, 0x3c, 0x3c, 0x3d, 0x3d, 0x3e, 0x3e, 0x3f,
    };
    uint8_t order[128];   /* by priority: a sprite's number + 1 */
    memset(order, 0, sizeof order);
    for (unsigned i = 0; i < 128; i++)
        if (V.sprite_buf[i * 8] & 0x80) order[V.sprite_buf[i * 8] & 0x7f] = (uint8_t)(i + 1);
    for (int p = 0; p < 128; p++) {
        if (!order[p]) continue;
        const uint8_t *s = V.sprite_buf + (order[p] - 1) * 8;
        const int w = widths[s[1] >> 5], h = heights[s[1] >> 5];
        unsigned code = s[2] | (s[1] & 0x1fu) << 8 | (s[3] & 0x10u) << 9;
        const bool shadow = !(V.spr_shadow & 4) && ((V.spr_shadow & 2) || (s[3] & 0x80));
        const uint16_t *pal = V.pal + (16u + (s[3] & 15)) * 16;
        if (w >= 2) code &= ~0x01u;
        if (h >= 2) code &= ~0x02u;
        if (w >= 4) code &= ~0x04u;
        if (h >= 4) code &= ~0x08u;
        if (w >= 8) code &= ~0x10u;
        if (h >= 8) code &= ~0x20u;
        int ox = (s[6] << 8 | s[7]) & 0x1ff, oy = 256 - ((s[4] << 8 | s[5]) & 0x1ff);
        bool fx = s[6] & 2, fy = s[4] & 2;
        const int zoomx = 512 * (128 - (s[6] >> 2));
        int zoomy = 128 - zoomy_tab[s[4] >> 2];
        for (int i = 0; i < 3; i++)
            if (h <= (1 << i)) zoomy = (zoomy + 1) / 2;
        zoomy = zoomy * (8 / h) * 512;
        if (V.spr_ctrl & 8) {   /* the screen upside down */
            ox = 512 - (zoomx * w >> 12) - ox;
            oy = 256 - (zoomy * h >> 12) - oy;
            fx = !fx, fy = !fy;
        }
        for (int y = 0; y < h; y++) {
            const int sy = oy + ((zoomy * y + 2048) >> 12), zh = oy + ((zoomy * (y + 1) + 2048) >> 12) - sy;
            if (sy - TOP >= TMNT_H || sy + zh <= TOP) continue;
            for (int x = 0; x < w; x++) {
                const int sx = ox + ((zoomx * x + 2048) >> 12), zw = ox + ((zoomx * (x + 1) + 2048) >> 12) - sx;
                cell_draw(fb, (code + xo[fx ? w - 1 - x : x] + yo[fy ? h - 1 - y : y]) & (SPRITES - 1), pal, fx, fy,
                          (sx & 0x1ff) - 96, sy - TOP, zw, zh, shadow);
            }
        }
    }
}

HOT void tmnt_video_draw(uint16_t *fb) {
    layer_draw(fb, 2, true);
    if (V.priority & 1) sprites_draw(fb);
    layer_draw(fb, 1, false);
    if (!(V.priority & 1)) sprites_draw(fb);
    layer_draw(fb, 0, false);
}
