/*
 * frank-arcade — GX063's picture: Konami's 052109 (three layers of tiles) and
 * 053245 (128 sprites that zoom), in the order the 053251 says, and dimmed.
 *
 * Drawn whole at the vertical blank, in bands: the layers from the back, each
 * leaving its number in `over`, then the sprites from the front one, each only
 * where no nearer sprite was, seen or not, and no layer it is behind.
 *
 * After MAME's tmnt2.cpp, k052109.cpp and k053244_k053245.cpp (Nicola
 * Salmoria, Fabio Priuli, Acho A. Tang, R. Belmont); BSD-3-Clause.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "gx063.h"

#define HOT ARC_HOT("gx_video")
#define V gx_v
gx_video_t gx_v;
#ifdef GX065
uint8_t gx_pal_ram[0x1000] ARC_COLD_BSS;
#endif

#define TILES (TILES_SIZE / 32)
#define CELLS (SPRITES_SIZE / 128)
#define TOP 16
#define BAND 16
static uint8_t over[BAND * GX_W] __attribute__((aligned(4)));   /* 0: nothing, 1-3: the layer on top; +0x80 a shadow, +0xc0 a light */
/* a bit each: nothing to draw */
#ifdef GX065
static uint32_t tile_blank[TILES / 32] ARC_COLD_BSS;
#else
static uint32_t tile_blank[TILES / 32];
#endif
static uint32_t cell_blank[CELLS / 32] ARC_COLD_BSS;

static inline const uint32_t *tile_rom(void) { return (const uint32_t *)gx_rom[R_TILES]; }
#ifdef GX065
static const uint32_t *cells;        /* in the flash */
static inline const uint32_t *cell_rom(void) { return cells; }
#else
static inline const uint32_t *cell_rom(void) { return (const uint32_t *)gx_rom[R_SPRITES]; }
#endif

/* ---- the ROMs. A row of 8 pixels is a word, a byte a plane; here it is made
 * a nibble a pixel, the first the highest. A sprite's cell of 16x16 is four
 * quarters of 8 rows; here each row's two words are together. ---- */

static uint32_t spread[256] ARC_COLD_BSS;

static inline uint32_t chunky(uint32_t w) {
    return spread[w & 0xff] | spread[w >> 8 & 0xff] << 1 | spread[w >> 16 & 0xff] << 2 | spread[w >> 24] << 3;
}
/* and back: a byte of it as it was */
static uint8_t planar_byte(uint32_t w, unsigned byte) {
    uint8_t v = 0;
    for (int i = 0; i < 8; i++) v = (uint8_t)(v << 1 | (w >> (28 - 4 * i + byte) & 1));
    return v;
}

void gx_video_init(void) {
    for (unsigned i = 0; i < 256; i++) {
        spread[i] = 0;
        for (int b = 0; b < 8; b++) spread[i] |= (i >> b & 1) << (4 * b);
    }
    uint32_t *g = (uint32_t *)gx_rom[R_TILES];
    memset(tile_blank, 0, sizeof tile_blank);
    memset(cell_blank, 0, sizeof cell_blank);
    for (uint32_t t = 0; t < TILES; t++, g += 8) {
        uint32_t or = 0;
        if (!(t & 0xfff)) machine_busy();
        for (int i = 0; i < 8; i++) or |= g[i] = chunky(g[i]);
        if (!or) tile_blank[t / 32] |= 1u << (t & 31);
    }
#ifdef GX065
    for (uint32_t c = 0; c < CELLS; c++) {
        const uint32_t *w = cells + c * 32;
        uint32_t or = 0;
        if (!(c & 0x3ff)) machine_busy();
        for (int i = 0; i < 32; i++) or |= w[i];
        if (!or) cell_blank[c / 32] |= 1u << (c & 31);
    }
#else
    g = (uint32_t *)gx_rom[R_SPRITES];
    for (uint32_t c = 0; c < CELLS; c++, g += 32) {
        uint32_t w[32], or = 0;
        if (!(c & 0x3ff)) machine_busy();
        for (int i = 0; i < 32; i++) or |= w[i] = chunky(g[i]);
        for (int r = 0; r < 16; r++) g[2 * r] = w[(r & 8) * 2 + (r & 7)], g[2 * r + 1] = w[(r & 8) * 2 + 8 + (r & 7)];
        if (!or) cell_blank[c / 32] |= 1u << (c & 31);
    }
#endif
}

void gx_video_reset(void) {
    memset(&V, 0, sizeof V);
    memset(gx_pal_ram, 0, 0x1000);
    memset(V.pal_new, 0xff, sizeof V.pal_new);
}

/* ---- the 052109 ---- */

uint8_t gx_k052109_read(unsigned o) {
#ifdef GX065
    if (!V.rmrd) return o < TILE_RAM ? V.tile_ram[o] : 0;
    const unsigned at = ((o & 0x1fff) | (unsigned)V.rom_subbank << 13) & (TILES_SIZE - 1);
    return planar_byte(tile_rom()[at >> 2], at & 3);
#else
    if (!V.rmrd) return V.tile_ram[o & 0x3fff];
    const unsigned color = V.rom_subbank, bank = V.char_bank[color >> 2 & 3] >> 2;
    const unsigned code = (o & 0x1fff) >> 5 | (color & 3) << 8 | (color & 0x10) << 6 | (color & 0x0c) << 9 | bank << 13;
    const unsigned a = (code << 5 | (o & 0x1f)) & 0xfffff;
    return planar_byte(tile_rom()[a >> 2], a & 3);
#endif
}

HOT void gx_k052109_write(unsigned o, uint8_t v) {
#ifdef GX065
    if (o >= TILE_RAM) return;
#else
    o &= 0x3fff;
#endif
    V.tile_ram[o] = v;
    if ((o & 0x1fff) < 0x1800) return;
    switch (o) {
    case 0x1c00: V.addr_map = v; break;
    case 0x1c80: V.scroll_ctrl_now = v; break;
    case 0x1d00: V.irq_on = v >> 2 & 1; break;
    case 0x1d80: V.char_bank[0] = v & 15, V.char_bank[1] = v >> 4; break;
    case 0x1f00: V.char_bank[2] = v & 15, V.char_bank[3] = v >> 4; break;
    case 0x1e00:
    case 0x3e00: V.rom_subbank = v; break;
    case 0x1e80: V.tile_flip = v & 7; break;
    default: break;
    }
}

void gx_video_vblank_end(void) {
    memcpy(V.scroll[0], V.tile_ram + 0x1800, 0x40);
    memcpy(V.scroll[0] + 0x40, V.tile_ram + 0x1a00, 0x200);
    memcpy(V.scroll[1], V.tile_ram + 0x3800, 0x40);
    memcpy(V.scroll[1] + 0x40, V.tile_ram + 0x3a00, 0x200);
    V.scroll_ctrl = V.scroll_ctrl_now;
}

/* ---- the 053244 and 053245: the 68000's RAM has a word of the chip's in
 * each of the first 8 longs of 128 bytes ---- */

#ifndef GX065
HOT static void buffer(void) {
    for (unsigned i = 0; i < 128; i++) {
        const uint16_t *s = (const uint16_t *)(const void *)(gx_spr + 128 * i);
        for (unsigned k = 0; k < 8; k++) V.sprite[i][k] = __builtin_bswap16(s[2 * k]);
    }
}
static void buffer_clear(void) {
    for (unsigned i = 0; i < 128; i++) V.sprite[i][0] = 0;
}

uint8_t gx_k053244_read(unsigned o) {
    o &= 15;
    if (o == 6) buffer();
    else if (o == 7) buffer_clear();
    else if (o >= 12) {
        const uint32_t a = (uint32_t)V.sbank << 21 | (V.sreg[11] & 7u) << 18 | (uint32_t)V.sreg[8] << 10 | (uint32_t)V.sreg[9] << 2 | ((o & 3) ^ 1);
        if (a >= SPRITES_SIZE) return 0;
        const unsigned w = a >> 2 & 31;
        return planar_byte(cell_rom()[(a >> 7) * 32 + ((w >> 4 << 3 | (w & 7)) * 2 + (w >> 3 & 1))], a & 3);
    }
    return 0;
}

void gx_k053244_write(unsigned o, uint8_t v) {
    o &= 15;
    V.sreg[o] = v;
    if (o == 6) buffer();
    else if (o == 7) buffer_clear();
}

#else   /* the 053246: only its ROM is read, and its registers written */
uint8_t gx_k053244_read(unsigned o) {
    const uint32_t a = ((uint32_t)V.sreg[6] << 17 | (uint32_t)V.sreg[7] << 9 | (uint32_t)V.sreg[4] << 1 | ((o & 1) ^ 1)) & (SPRITES_SIZE - 1);
    return V.sbank ? ((const uint8_t *)cells)[a ^ 2] : 0;
}
void gx_k053244_write(unsigned o, uint8_t v) { V.sreg[o & 7] = v; }

/* ---- the sprites' ROMs, put into the flash once: a header (its sector
 * written last, so a copy cut short is none), then the cells ---- */

#define SECTOR 4096u
#define STORE_MAGIC 0x31355847u          /* "GX51" */
typedef struct { uint32_t magic, crc, bytes; } head_t;
#define sector ((uint32_t *)(void *)over)   /* SRAM: the flash takes nothing else */

static uint32_t set_crc(int set) {
    uint32_t c = 0;
    const rom_set_t *s = &machine.sets[set];
    for (int i = 0; i < s->n_files; i++)
        if (s->files[i].region == R_SPRITES) c = (c << 5 | c >> 27) ^ s->files[i].crc;
    return c;
}
static bool have(int set) {
    uint32_t room;
    const head_t *h = (const head_t *)(const void *)machine_flash(&room);
    return h && room >= SECTOR + SPRITES_SIZE && h->magic == STORE_MAGIC && h->crc == set_crc(set) && h->bytes == SPRITES_SIZE;
}
static bool put(int set, uint32_t at, const uint8_t *data, uint32_t n, const char **why) {
    uint32_t room;
    machine_flash(&room);
    if (room < SECTOR + SPRITES_SIZE) return *why = "The flash is too small for its graphics", false;
    *why = "The flash could not be written";
    if (!at) {
        memset(sector, 0, SECTOR);
        if (!machine_flash_write(0, (const uint8_t *)sector)) return false;
    }
    for (uint32_t o = 0; o < n; o += SECTOR) {
        const uint32_t *s = (const uint32_t *)(const void *)(data + o);
        for (uint32_t i = 0; i < SECTOR / 4; i++) sector[i] = s[i] << 16 | s[i] >> 16;   /* the first pixel the highest */
        if (!machine_flash_write(SECTOR + at + o, (const uint8_t *)sector)) return false;
        machine_busy();
    }
    if (at + n < SPRITES_SIZE) return true;
    memset(sector, 0, SECTOR);
    *(head_t *)(void *)sector = (head_t){STORE_MAGIC, set_crc(set), SPRITES_SIZE};
    return machine_flash_write(0, (const uint8_t *)sector) && have(set);
}
const machine_store_t gx_store = {.region = R_SPRITES, .window = 0x100000u, .have = have, .put = put};

bool gx_sprites_init(int set) {
    uint32_t room;
    if (!have(set)) return machine_error = "Its graphics are not in the flash", false;
    cells = (const uint32_t *)(const void *)(machine_flash(&room) + SECTOR);
    return true;
}
#endif

/* ---- drawing: the chips' lines 16..239 are the picture's 0..223 ---- */

#define MINE 31                              /* a sprite's */

#ifndef GX065
/* the colours, at the frame's start: those written to, and all of a 256 whose dimming has changed */
static void palette(void) {
    static const uint8_t ci4 = 10;
    const unsigned enable = V.pri[5], factor = V.dim_v | (V.dim_c & 0x10 ? 0 : 8);
    unsigned dimmed = 0;
    if (enable != 0x3e) {
        dimmed |= 1u << (V.pri[ci4] >> 3 & 7);
        if (!(enable & 0x10)) dimmed |= 3u << ((V.pri[9] >> 2 & 3) * 2) | 1u << (V.pri[10] & 7);
    }
    const unsigned k = 256 - (factor * 1638 + 64) / 128;         /* 1 - 0.4 * factor / 8 */
    for (unsigned i = 0; i < 8; i++) {
        const unsigned d = dimmed >> i & 1 ? k : 256;
        if (d == V.dim[i]) continue;
        V.dim[i] = (uint16_t)d;
        V.pal_new[i >> 1] |= 0xffffu << (16 * (i & 1));
    }
    for (unsigned w = 0; w < 4; w++) {
        uint32_t m = V.pal_new[w];
        V.pal_new[w] = 0;
        for (; m; m &= m - 1) {
            const unsigned at = (w * 32 + (unsigned)__builtin_ctz(m)) * 16, d = V.dim[at >> 8];
            for (unsigned i = at; i < at + 16; i++) {
                const unsigned c = (unsigned)gx_pal_ram[2 * i] << 8 | gx_pal_ram[2 * i + 1];
                V.pal[i] = (uint16_t)(d == 256 ? c & 0x7fff : ((c & 31) * d + 128) >> 8 | (((c >> 5 & 31) * d + 128) >> 8) << 5 |
                                                                  (((c >> 10 & 31) * d + 128) >> 8) << 10);
            }
        }
    }
}

#else
static void palette(void) {
    for (unsigned w = 0; w < 4; w++) {
        uint32_t m = V.pal_new[w];
        V.pal_new[w] = 0;
        for (; m; m &= m - 1) {
            const unsigned at = (w * 32 + (unsigned)__builtin_ctz(m)) * 16;
            for (unsigned i = at; i < at + 16; i++) V.pal[i] = (uint16_t)(((unsigned)gx_pal_ram[2 * i] << 8 | gx_pal_ram[2 * i + 1]) & 0x7fff);
        }
    }
}
#endif

typedef struct {
    uint32_t code;
    const uint16_t *pal;
    bool flip;
} tile_t;

static const uint16_t *layer_pal[3];

static inline bool tile_get(tile_t *t, int layer, unsigned i) {
#ifdef GX065
    const uint8_t *const r = V.tile_ram + (unsigned)layer * 0x800 + i;
    const unsigned a = r[0];
    t->code = r[0x2000] | (unsigned)r[0x4000] << 8;
    if (tile_blank[t->code / 32] >> (t->code & 31) & 1) return false;
    t->pal = layer_pal[layer] + (layer ? a >> 2 & 31 : a >> 4) * 16u;
    t->flip = (a & 2) && (V.tile_flip & 4);
    return true;
#else
    unsigned c = V.tile_ram[(unsigned)layer * 0x800 + i];
    unsigned bank = V.char_bank[c >> 2 & 3];
    if (!(V.addr_map & 0x40)) c = (c & 0xf3) | (bank & 3) << 2;
    bank >>= 2;
    t->code = (V.tile_ram[0x2000 + (unsigned)layer * 0x800 + i] | (c & 3) << 8 | (c & 0x10) << 6 | (c & 0x0c) << 9 |
               bank << 13) & (TILES - 1);
    if (tile_blank[t->code / 32] >> (t->code & 31) & 1) return false;
    t->pal = layer_pal[layer] + (c >> 5) * 16u;
    t->flip = (c & 2) && (V.tile_flip & 4);
    return true;
#endif
}

/* a tile's row at x, cut to the picture */
HOT static inline void row_at(uint16_t *line, uint8_t *o, int x, uint32_t w, const uint16_t *pal, unsigned n) {
    if (x >= 0 && x <= GX_W - 8) {
        line += x, o += x;
        if (!((w - 0x11111111u) & ~w & 0x88888888u)) {   /* no hole in it */
            for (int i = 0; i < 8; i++, w <<= 4) line[i] = pal[w >> 28];
            const uint32_t all = n * 0x01010101u;
            memcpy(o, &all, 4), memcpy(o + 4, &all, 4);
            return;
        }
        for (; w; line++, o++, w <<= 4)
            if (w >> 28) *line = pal[w >> 28], *o = (uint8_t)n;
        return;
    }
    for (int i = 0; i < 8; i++, w <<= 4)
        if ((unsigned)(x + i) < GX_W && w >> 28) line[x + i] = pal[w >> 28], o[x + i] = (uint8_t)n;
}

/* the band from the picture's line y0; `fb` is its start */
HOT static void layer_draw(uint16_t *fb, int y0, int layer, unsigned n) {
    const int dx = (layer ? 90 : 96) + GX_LEFT;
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
        const int tx = xs + dx, ty = TOP + ys + y0;
        for (int y = -(ty & 7); y < BAND; y += 8) {
            const unsigned row = (unsigned)(y + ty) >> 3 & 31;
            const int from = y < 0 ? -y : 0, to = y > BAND - 8 ? BAND - y : 8;
            for (int x = -(tx & 7); x < GX_W; x += 8) {
                tile_t t;
                if (!tile_get(&t, layer, row << 6 | ((unsigned)(x + tx) >> 3 & 63))) continue;
                const uint32_t *w = rom + t.code * 8;
                uint16_t *d = fb + (y + from) * GX_W;
                uint8_t *o = over + (y + from) * GX_W;
                for (int r = from; r < to; r++, d += GX_W, o += GX_W) {
                    const uint32_t v = w[t.flip ? 7 - r : r];
                    if (v) row_at(d, o, x, v, t.pal, n);
                }
            }
        }
        return;
    }
    const unsigned mask = (ctrl & 3) == 3 ? 0xff : (ctrl & 3) == 2 ? 0xf8 : 0;
    for (int y = 0; y < BAND; y++) {   /* scrolled by rows, by columns or both */
        const unsigned line = (unsigned)(y + y0 + TOP), k = (line & mask) * 2;
        xs = sx[k] | sx[k + 1] << 8;
        const int tx = xs + dx;
        for (int x = -(tx & 7); x < GX_W; x += 8) {
            const unsigned col = (unsigned)(x + tx) >> 3 & 63;
            const unsigned ty = (line + (ctrl & 4 ? sy[(col - ((unsigned)xs >> 3)) & 63] : (unsigned)ys)) & 0xff;
            tile_t t;
            if (!tile_get(&t, layer, (ty >> 3) << 6 | col)) continue;
            const uint32_t v = rom[t.code * 8 + (t.flip ? 7 - (ty & 7) : ty & 7)];
            if (v) row_at(fb + y * GX_W, over + y * GX_W, x, v, t.pal, n);
        }
    }
}

/* a colour in shadow, 0.6 of it, or lit, that much more: `light` */
static ARC_HOT_CONST uint8_t brighter[32] = {0, 2, 3, 5, 7, 8, 10, 12, 13, 15, 17, 18, 20, 22, 23, 25, 27, 28, 30, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31, 31};
HOT static inline uint16_t shade(unsigned c, bool light) {
    if (light) return (uint16_t)(brighter[c & 31] | brighter[c >> 5 & 31] << 5 | brighter[c >> 10 & 31] << 10);
    uint32_t x = (c | c << 16) & 0x03e07c1f;     /* the channels apart, all three at once */
    x = ((x * 19) >> 5) & 0x03e07c1f;
    return (uint16_t)(x | x >> 16);
}

typedef struct {
    const uint16_t *pal;
    uint32_t code;
    int x, y, zx, zy;              /* its corner; a cell's size, 12 fraction bits */
    int16_t y0, y1;                /* the picture's lines it is on */
    uint8_t w, h, below;           /* below: the highest `over` it is in front of */
    uint8_t shadow;                /* 0, 0x80, 0xc0 */
    bool fx, fy, mx, my;
} sprite_t;
static sprite_t list[SPRITES] ARC_COLD_BSS;

HOT static inline void pixel(uint16_t *d, uint8_t *o, unsigned p, const sprite_t *s) {
    if (!p) return;
    const unsigned v = *o;
    if (p == 15 && s->shadow) {
        if (v & 0x80 || (v & 31) > s->below) return;
        *d = shade(*d, s->shadow == 0xc0);
        *o = (uint8_t)(v | s->shadow);
        return;
    }
    if ((v & 31) <= s->below) *d = v >= 0xc0 ? shade(s->pal[p], true) : s->pal[p];
    *o = MINE;
}

/* a 16x16 cell at sx and the band's line sy, shown zw x zh */
HOT static void cell_draw(uint16_t *fb, const sprite_t *s, unsigned code, bool fx, bool fy, int sx, int sy, int zw, int zh) {
    if (zw <= 0 || sx >= GX_W || sx + zw <= 0) return;
    if (code >= CELLS || cell_blank[code / 32] >> (code & 31) & 1) return;
    const uint32_t *rom = cell_rom() + code * 32;
    const int y0 = sy < 0 ? -sy : 0, y1 = sy + zh > BAND ? BAND - sy : zh;
    const int x0 = sx < 0 ? -sx : 0, x1 = sx + zw > GX_W ? GX_W - sx : zw;
    uint16_t *line = fb + (sy + y0) * GX_W + sx;
    uint8_t *o = over + (sy + y0) * GX_W + sx;
    const uint32_t ystep = (16u << 16) / (unsigned)zh, xstep = (16u << 16) / (unsigned)zw;
    for (int y = y0; y < y1; y++, line += GX_W, o += GX_W) {
        const unsigned r = (fy ? (unsigned)(zh - 1 - y) : (unsigned)y) * ystep >> 16;
        uint32_t w0 = rom[r * 2], w1 = rom[r * 2 + 1];
        if (!(w0 | w1)) continue;
        if (zw == 16 && x0 == 0 && x1 == 16) {
            if (!fx) {
                uint16_t *d = line;
                uint8_t *p = o;
                for (; w0; w0 <<= 4, d++, p++) pixel(d, p, w0 >> 28, s);
                for (d = line + 8, p = o + 8; w1; w1 <<= 4, d++, p++) pixel(d, p, w1 >> 28, s);
            } else {
                uint16_t *d = line;
                uint8_t *p = o;
                for (; w1; w1 >>= 4, d++, p++) pixel(d, p, w1 & 15, s);
                for (d = line + 8, p = o + 8; w0; w0 >>= 4, d++, p++) pixel(d, p, w0 & 15, s);
            }
            continue;
        }
        for (int x = x0; x < x1; x++) {
            const unsigned c = (fx ? (unsigned)(zw - 1 - x) : (unsigned)x) * xstep >> 16;
            pixel(line + x, o + x, (c < 8 ? w0 >> (28 - 4 * c) : w1 >> (60 - 4 * c)) & 15, s);
        }
    }
}

#ifndef GX065
/* the sprites, the front one first */
HOT static int sprites(const uint8_t *layer_pri) {
    uint8_t order[128];
    memset(order, 0xff, sizeof order);
    for (unsigned i = 0; i < 128; i++) {
        const unsigned a = V.sprite[i][0];
        if (a & 0x8000 && order[a & 0x7f] == 0xff) order[a & 0x7f] = (uint8_t)i;
    }
    const uint16_t *pal = V.pal + (V.pri[9] >> 2 & 3) * 512u;
    const int left = (int16_t)(V.sreg[0] << 8 | V.sreg[1]), top = (int16_t)(V.sreg[2] << 8 | V.sreg[3]);
    const uint8_t mode = V.dim_c & 0x10 ? 0x80 : 0xc0;
    int n = 0;
    for (int p = 127; p >= 0; p--) {
        if (order[p] == 0xff) continue;
        const uint16_t *v = V.sprite[order[p]];
        sprite_t *s = &list[n];
        int zy = v[4], zx = v[5];
        if (zy > 0x2000) continue;
        zy = zy ? (0x400000 + zy / 2) / zy : 0x800000;
        if (v[0] & 0x4000) zx = zy;
        else {
            if (zx > 0x2000) continue;
            zx = zx ? (0x400000 + zx / 2) / zx : 0x800000;
        }
        s->w = (uint8_t)(1 << (v[0] >> 8 & 3)), s->h = (uint8_t)(1 << (v[0] >> 10 & 3));
        s->zx = zx, s->zy = zy;
        s->mx = v[6] & 0x100, s->my = v[6] & 0x200;
        s->fx = !s->mx && (v[0] & 0x1000), s->fy = v[0] & 0x2000;
        int x = v[3] + left - 96, y = v[2];
        if (V.sreg[5] & 1) {
            x = 320 - x;
            if (!s->mx) s->fx = !s->fx;
        }
        if (V.sreg[5] & 2) {
            y = -y;
            if (!s->my) s->fy = !s->fy;
        }
        x = (x + 0x5d) & 0x3ff;
        if (x >= 768) x -= 1024;
        y = -(y + top + 7) & 0x3ff;
        if (y >= 640) y -= 1024;
        const int lo = y - 0x100 - TOP, hi = y + 0x100 - TOP;   /* (at most 512 lines of it) */
        s->x = x - ((zx * s->w) >> 13) - GX_LEFT, s->y = y - ((zy * s->h) >> 13) - TOP;
        int y0 = s->y, y1 = s->y + ((zy * s->h + 2048) >> 12);
        if (y0 < lo) y0 = lo;
        if (y1 > hi) y1 = hi;
        if (y0 < 0) y0 = 0;
        if (y1 > GX_H) y1 = GX_H;
        if (y0 >= y1 || s->x >= GX_W || s->x + ((zx * s->w + 2048) >> 12) <= 0) continue;
        s->y0 = (int16_t)y0, s->y1 = (int16_t)y1;
        const unsigned c = v[1];                                /* a line of 8 cells, not quarters of quarters */
        s->code = (c & 0xffe1) + ((c & 0x10) >> 2) + ((c & 8) << 1) + ((c & 4) >> 1) + ((c & 2) << 2);
        s->pal = pal + (v[6] & 0x1f) * 16u;
        s->shadow = v[6] & 0x80 ? mode : 0;
        const unsigned pri = 0x20 | (v[6] & 0x60) >> 2;
        s->below = pri <= layer_pri[2] ? 3 : pri <= layer_pri[1] ? 2 : pri <= layer_pri[0] ? 1 : 0;
        n++;
    }
    return n;
}

HOT static void sprite_draw(uint16_t *fb, int band, const sprite_t *s) {
    const int w = s->w, h = s->h;
    for (int y = 0; y < h; y++) {
        const int sy = s->y + ((s->zy * y + 2048) >> 12), zh = s->y + ((s->zy * (y + 1) + 2048) >> 12) - sy;
        if (zh <= 0 || sy >= band + BAND || sy + zh <= band) continue;
        unsigned cy;
        bool fy;
        if (s->my) fy = !s->fy == (2 * y < h), cy = 8u * (unsigned)(fy ? h - 1 - y : y);
        else fy = s->fy, cy = 8u * (unsigned)(fy ? h - 1 - y : y);
        for (int x = 0; x < w; x++) {
            const int sx = s->x + ((s->zx * x + 2048) >> 12), zw = s->x + ((s->zx * (x + 1) + 2048) >> 12) - sx;
            const bool fx = s->mx ? 2 * x >= w : s->fx;
            const unsigned c = s->code + cy + (unsigned)(fx ? w - 1 - x : x);
            cell_draw(fb, s, (c & 0x3f) | (s->code & ~0x3fu), fx, fy, sx, sy - band, zw, zh);
        }
    }
}

#else
/* the 053247's, the front one first: of the 256 those that are on, by their
 * depth, in the order MAME's sorting leaves equal ones in */
HOT static int sprites(const uint8_t *layer_pri) {
    const uint16_t *ram = (const uint16_t *)(const void *)gx_spr;
    uint8_t at[SPRITES], z[SPRITES];
    int count = 0;
    for (unsigned i = 0; i < SPRITES; i++) {
        const unsigned a = ram[8 * i];                 /* the 68000's: its bytes the other way round */
        if (a & 0x80) at[count] = (uint8_t)i, z[count++] = (uint8_t)(a >> 8);
    }
    for (int y = 0; y < count - 1; y++)
        for (int x = y + 1; x < count; x++)
            if (z[y] <= z[x]) {
                const uint8_t za = z[x], a = at[x];
                z[x] = z[y], at[x] = at[y], z[y] = za, at[y] = a;
            }
    const uint16_t *pal = V.pal + (V.pri[9] >> 2 & 3) * 512u;
    const int left = (int16_t)(V.sreg[0] << 8 | V.sreg[1]), top = (int16_t)(V.sreg[2] << 8 | V.sreg[3]);
    int n = 0;
    for (int k = count - 1; k >= 0; k--) {
        uint16_t v[8];
        for (int i = 0; i < 7; i++) v[i] = __builtin_bswap16(ram[8 * at[k] + i]);
        sprite_t *s = &list[n];
        int zy = v[4] & 0x3ff, zx = v[0] & 0x4000 ? zy : v[5] & 0x3ff;
        zy = zy ? (0x400000 + zy / 2) / zy : 0x800000, zx = zx ? (0x400000 + zx / 2) / zx : 0x800000;
        s->w = (uint8_t)(1 << (v[0] >> 8 & 3)), s->h = (uint8_t)(1 << (v[0] >> 10 & 3));
        s->zx = zx, s->zy = zy;
        s->mx = v[6] & 0x4000, s->my = v[6] & 0x8000;
        s->fx = !s->mx && (v[0] & 0x1000), s->fy = v[0] & 0x2000;
        int x = v[3] & 0x3ff, y = v[2] & 0x3ff;
        if (V.sreg[5] & 1) {
            x = -x;
            if (!s->mx) s->fx = !s->fx;
        }
        if (V.sreg[5] & 2) {
            y = -y;
            if (!s->my) s->fy = !s->fy;
        }
        x = (x - left) & 0x3ff, y = (-y - top) & 0x3ff;
        if (x >= 640) x -= 1024;
        if (y >= 512) y -= 1024;
        s->x = x - 43 - ((zx * s->w) >> 13) - GX_LEFT, s->y = y + 2 - ((zy * s->h) >> 13) - TOP;
        int y0 = s->y, y1 = s->y + ((zy * s->h + 2048) >> 12);
        if (y0 < 0) y0 = 0;
        if (y1 > GX_H) y1 = GX_H;
        if (y0 >= y1 || s->x >= GX_W || s->x + ((zx * s->w + 2048) >> 12) <= 0) continue;
        s->y0 = (int16_t)y0, s->y1 = (int16_t)y1;
        s->code = v[1];
        s->pal = pal + (v[6] & 0x1f) * 16u;
        s->shadow = v[6] & 0xc00 ? 0x80 : 0;
        const unsigned pri = (v[6] & 0xe0) >> 4;
        s->below = pri <= layer_pri[2] ? 3 : pri <= layer_pri[1] ? 2 : pri <= layer_pri[0] ? 1 : 0;
        n++;
    }
    return n;
}

HOT static void sprite_draw(uint16_t *fb, int band, const sprite_t *s) {
    static ARC_HOT_CONST uint8_t cx[8] = {0, 1, 4, 5, 16, 17, 20, 21};      /* a figure's cells: a quarter of a quarter of it */
    const int w = s->w, h = s->h;
    const unsigned base = s->code & ~0x3fu, c = s->code;
    const int xa = (int)((c & 1) | (c >> 1 & 2) | (c >> 2 & 4)), ya = (int)((c >> 1 & 1) | (c >> 2 & 2) | (c >> 3 & 4));
    for (int y = 0; y < h; y++) {
        const int sy = s->y + ((s->zy * y + 2048) >> 12), zh = s->y + ((s->zy * (y + 1) + 2048) >> 12) - sy;
        if (zh <= 0 || sy >= band + BAND || sy + zh <= band) continue;
        const bool fy = s->my ? !s->fy == (2 * y < h) : s->fy;
        const unsigned row = base + 2u * cx[((fy ? h - 1 - y : y) + ya) & 7];
        for (int x = 0; x < w; x++) {
            const int sx = s->x + ((s->zx * x + 2048) >> 12), zw = s->x + ((s->zx * (x + 1) + 2048) >> 12) - sx;
            const bool fx = s->mx ? !s->fx == (2 * x >= w) : s->fx;
            const unsigned code = row + cx[((fx ? w - 1 - x : x) + xa) & 7];
            cell_draw(fb, s, code, fx, fy, sx, sy - band, zw, zh);
            if (s->my && h == 1) cell_draw(fb, s, code, fx, !fy, sx, sy - band, zw, zh);
        }
    }
}
#endif

HOT void gx_video_draw(uint16_t *fb) {
    palette();
#ifdef GX065
    layer_pal[0] = V.pal + (V.pri[10] & 7) * 256u;
    layer_pal[1] = V.pal + (V.pri[9] & 3) * 512u;
    layer_pal[2] = V.pal + (V.pri[9] >> 4 & 3) * 512u;
    uint8_t pri[3] = {V.pri[3], V.pri[0], V.pri[2]};
    const uint32_t back = V.pal[(V.pri[10] >> 3 & 7) * 256u + 1] * 0x10001u;
#else
    layer_pal[0] = V.pal + (V.pri[9] >> 4 & 3) * 512u;
    layer_pal[1] = V.pal + (V.pri[10] >> 3 & 7) * 256u;
    layer_pal[2] = V.pal + (V.pri[10] & 7) * 256u;
    uint8_t pri[3] = {V.pri[2], V.pri[4], V.pri[3]};
    const uint32_t back = V.pal[(V.pri[9] & 3) * 512u] * 0x10001u;
#endif
    int layer[3] = {0, 1, 2};
#define SWAP(a, b) if (pri[a] < pri[b]) { const uint8_t p = pri[a]; pri[a] = pri[b], pri[b] = p; const int l = layer[a]; layer[a] = layer[b], layer[b] = l; }
    SWAP(0, 1) SWAP(0, 2) SWAP(1, 2)
    const int n = sprites(pri);
    for (int y = 0; y < GX_H; y += BAND, fb += BAND * GX_W) {
        uint32_t *d = (uint32_t *)(void *)fb;
        for (int i = 0; i < BAND * GX_W / 2; i += 4) d[i] = d[i + 1] = d[i + 2] = d[i + 3] = back;
        memset(over, 0, sizeof over);
        for (int l = 0; l < 3; l++) layer_draw(fb, y, layer[l], (unsigned)l + 1);
        for (int i = 0; i < n; i++)
            if (list[i].y0 < y + BAND && list[i].y1 > y) sprite_draw(fb, y, &list[i]);
    }
}
