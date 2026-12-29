/*
 * frank-arcade — the CPS boards' picture (cps.h).
 *
 * There is room for one frame buffer. Core 0 writes down what a picture is
 * made of (the tiles in sight, the objects, the registers, the colours) once
 * the machine has run its frame; core 1 draws it, 16 rows at a time beside the
 * buffer, and copies them in once the beam has left them.
 *
 * A pixel being drawn has its colour in 12 bits. The four above say what an
 * object may cover: for CPS-1, 0x1000 where the layer under the objects stands
 * before them; for CPS-2, which layers drew there (0x1000, 0x2000, 0x4000).
 * 0x8000: an object has been there, the first of them wins.
 *
 * After MAME's cps1_v.cpp and cps2.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>

#ifdef CPS2
#include "cps2.h"
#else
#include "cps.h"
#endif

#define HOT ARC_HOT("cps_video")
#define INLINE static inline __attribute__((always_inline))

/* The picture is drawn in bands behind the beam. The monitor of an upright game stands on its left side: its beam goes
 * down where the chips' lines go left, so there a band is a strip of columns, turned as it goes into the frame buffer */
#ifdef GAME_UPRIGHT
#define BAND 32
#define BANDS (CPS_W / BAND)
#define EDGE 8                     /* beside the band: what sticks out of it is drawn there */
#define PITCH (BAND + 2 * EDGE)
#define BAND_BYTES (PITCH * CPS_H * 2)
#define PIC_H CPS_W
static int bx;                     /* the strip's first column */
#define BX bx
#define BX1 (bx + BAND)
#define AT(x, y) (band + (y) * PITCH + EDGE - bx + (x))
#else
#define BAND 16
#define BANDS (CPS_H / BAND)
#define EDGE 32
#define PITCH (CPS_W + 2 * EDGE)
#define BAND_BYTES (PITCH * BAND * 2)
#define PIC_H CPS_H
#define BX 0
#define BX1 CPS_W
#define AT(x, y) (band + (y) % BAND * PITCH + EDGE + (x))
#endif
#define TOP 16                     /* the picture's place in the chips' coordinates */
#define LEFT 64
#define PICS 2
#ifdef STARS_ON
#define PALETTE 0xa80u             /* the objects', the layers' and the stars'; and the ground's colour */
#else
#define PALETTE 0x800u
#endif
#define GROUND 0xbffu
#ifdef CPS2
#ifdef GAME_UPRIGHT
#define TILES 2740u                /* (as many as there is memory for; a screen of all three layers, the 16s in rows of their own, is 2485) */
#elif defined PACKED_CELLS
#define TILES 2640u                /* (there is no memory for more) */
#else
#define TILES 3200u                /* words for the layers' tiles in sight, of all the pieces */
#endif
#else
#define TILES 2560u
#endif

cps_video_t cps_v;
uint8_t *cps_gfxram;

/* where a layer's tile is in the graphics, in 64 bytes; none: GFX_NONE. The boards' own wiring:
 * for CPS-1 it is the game's (a PAL's), and of the objects' codes, too */
#define GFX_NONE 0xffffffffu
#ifdef CPS2
/* the 64 bytes `n` of the layers' part, where they are kept (cps2_gfx.c) */
#ifdef LAYER_CELLS
#define SMALL_ONE(part, m, half) if (m >= cps2_small_from[part] && m != 0xffff) return SMALL + (cps2_small_at[part] + 0xfffe - m) * 2 + (half)
#else
#define SMALL_ONE(part, m, half) (void)0
#endif
INLINE uint32_t cps2_four(uint32_t n) {
    const uint32_t m = cps2_fours[n / (FOUR / 64)];
    SMALL_ONE(1, m, n % 2);
    return m == 0xffff ? GFX_NONE : cps2_fours_at + m * (FOUR / 64) + n % (FOUR / 64);
}
#endif
#ifdef PACKED_CELLS
static uint32_t writing;           /* the picture written down */
#endif
INLINE uint32_t cps_tile(int l, uint32_t code) {
#ifdef CPS2
    static ARC_HOT_CONST uint8_t sh[3] = {0, 1, 3};
    code = (l == 2 ? code & 0x3fff : code) << sh[l];
    if (code >= LAYERS_SIZE / 64) return GFX_NONE;
#ifdef PACKED_CELLS
    return cps2_packed(CELLS * 2 + code, writing);
#endif
#ifdef LAYER_CELLS
    if (l == 2) return code;           /* its four pieces: found when they are drawn */
#endif
    return cps2_four(code);
#else
    return l == 0 ? GAME_TILE8(code) : l == 1 ? GAME_TILE16(code * 2) : GAME_TILE32((code & 0x3fff) * 8);
#endif
}
INLINE uint32_t cps_cell(uint32_t code) {
#ifdef CPS2
#ifdef PACKED_CELLS
    return cps2_unpacked(code * 2);
#endif
    if (code >= CELLS) {
        code -= CELLS;
        if (code < LAYERS_SIZE / 128) return cps2_four(code * 2);
        code -= LAYERS_SIZE / 128;
        if (!MORE || LAYERS_SIZE < CELLS * 128 || code >= MORE) return GFX_NONE;
        const uint32_t m = cps2_more[code];
        SMALL_ONE(2, m, 0);
        return m == 0xffff ? GFX_NONE : cps2_more_at + m * 2;
    }
    const uint32_t m = cps2_cells[code];
    SMALL_ONE(0, m, 0);
    return m == 0xffff ? GFX_NONE : m * 2;
#else
    return GAME_CELL(code * 2);
#endif
}

/* the pixels at a place in the graphics, in 64 bytes: the cell's to its end */
#ifdef LAYER_CELLS
#define KEPT 16u                     /* a cell is in two bands or more, and in many places */
typedef struct {
    uint32_t spread[256];            /* a plane's 8 pixels, the lowest bits of 8 nibbles, the first pixel's low */
    uint32_t kept[KEPT][32];
} small_t;
static small_t *small;               /* in machine_fast */
static uint32_t kept_is[KEPT];

static void small_begin(void *at) {
    small = at;
    for (unsigned b = 0; b < 256; b++) {
        small->spread[b] = 0;
        for (int i = 0; i < 8; i++) small->spread[b] |= (uint32_t)(b >> (7 - i) & 1) << 4 * i;
    }
    for (unsigned i = 0; i < KEPT; i++) kept_is[i] = ~0u;
}

HOT static const uint32_t *small_one(uint32_t n) {
    const uint32_t half = (n & 1) * 16;
    n >>= 1;
    uint32_t *d = small->kept[n % KEPT];
    const uint32_t *const spread = small->spread;
    if (kept_is[n % KEPT] == n) return d + half;
    kept_is[n % KEPT] = n;
    const uint32_t *s = (const uint32_t *)(const void *)(cps2_small + n * 96), *const end = s + 24;
    const unsigned how = cps2_small_how[n], none = how & 3, like = how >> 2 & 3;
    /* the three planes there are, and the one that is another's over again, or nothing; turned about */
    const unsigned p0 = none == 0, p1 = none <= 1 ? 2 : 1, p2 = none == 3 ? 2 : 3;
    const unsigned again = how & 0x10 ? like - (like > none) : 3;
    const uint32_t flip = how & 0x20 ? 0x11111111u : 0;
#define WORD(a, b, c) do { \
        const uint32_t v[4] = {spread[(a) & 0xff], spread[(b) & 0xff], spread[(c) & 0xff], 0}; \
        *d++ = v[0] << p0 | v[1] << p1 | v[2] << p2 | (v[again] ^ flip) << none; \
    } while (0)
    for (; s < end; s += 3) {        /* 4 words of the cell */
        const uint32_t x = s[0], y = s[1], z = s[2];
        WORD(x, x >> 8, x >> 16);
        WORD(x >> 24, y, y >> 8);
        WORD(y >> 16, y >> 24, z);
        WORD(z >> 8, z >> 16, z >> 24);
    }
#undef WORD
    return d - 32 + half;
}
INLINE const uint32_t *gfx_at(uint32_t n) { return n >= SMALL ? small_one(n - SMALL) : (const uint32_t *)(const void *)(cps_gfx + (size_t)n * 64); }
#else
INLINE const uint32_t *gfx_at(uint32_t n) { return (const uint32_t *)(const void *)(cps_gfx + (size_t)n * 64); }
#endif

/* a tile in sight: its place in the graphics << 10 | the odd column << 9 | group, flips, colour as in the RAM */
#define T_NONE 0xffffffffu
#define T_EMPTY 0x3fffffu            /* no such tile, but it stands before the objects (its pen 15 does) */

typedef struct {
    int16_t y0, y1;                /* the picture's rows it is good for */
    uint16_t layers, video;        /* the control registers */
    uint16_t front[4];
    uint16_t pri;                  /* CPS-2 */
    uint16_t x[3], y[3];
    uint16_t at[3];                /* its tiles in tiles[], rows of `cols` */
    uint16_t row0[3];
    uint8_t cols[3], on[3];
} seg_t;

typedef struct {
    seg_t seg[CPS_SEGS];
    int n_seg;
    unsigned n_tiles, n_obj;
    uint32_t pal_gen;
    int16_t ox, oy;                /* CPS-2: the objects' place */
    uint16_t rows[CPS_H];          /* layer 2's own scroll */
    uint32_t tiles[TILES];
    uint16_t obj[CPS_OBJ_WORDS];
    uint16_t pal[PALETTE + 16];
#ifdef STARS_ON
    uint16_t star_x[2], star_y[2];
    uint8_t stars, blink;
#endif
} pic_t;

static pic_t *pic;                 /* PICS */
static uint16_t *fb, *band;
static volatile uint32_t q_put, q_got;   /* pictures handed over; drawn */
static uint32_t pal_gen;
static bool begun;
static struct { uint32_t shown, dropped, late, waited, tiles, full; } stat;

void cps_video_init(uint8_t *fast, uint32_t n) {
    fb = (uint16_t *)machine_fast;
    band = (uint16_t *)fast;
    pic = (pic_t *)(fast + BAND_BYTES);
#ifdef LAYER_CELLS
    small_begin(pic + PICS);
#endif
#ifdef PACKED_CELLS
    cps2_cache_sram(pic + PICS);
#endif
    if (cps_video_bytes() > n) printf("cps: the picture's memory: %u over\n", (unsigned)(cps_video_bytes() - n));
}

uint32_t cps_video_bytes(void) {
    uint32_t n = BAND_BYTES + PICS * sizeof(pic_t);
#ifdef LAYER_CELLS
    n += sizeof(small_t);
#endif
#ifdef PACKED_CELLS
    n += UNPACK_BYTES;
#endif
    return n;
}

void cps_video_loaded(void) { pal_gen++; }

void cps_video_wake(void) {
    q_got = q_put, begun = false;
#ifdef LAYER_CELLS
    small_begin(small);
#endif
    pal_gen++;
    for (int i = 0; i < PICS; i++) pic[i].pal_gen = pal_gen - 1;
}

#ifdef STARS_ON
/* The stars: a byte for every 32 pixels of a line, two skies of 16 a line and 256 lines: the pixel of the 32 it is at
 * (15: none), its colour above. They are the first plane of the graphics' first words */
static uint8_t *stars;             /* [256][2][16] */
bool cps_stars_init(void) {
    if (!stars && !(stars = machine_alloc(0x2000))) return false;
    for (unsigned i = 0; i < 0x2000; i++) {
        const uint32_t w = ((const uint32_t *)(const void *)cps_gfx)[i];   /* i: a star of the one sky, of the other */
        unsigned v = 0;
        for (int k = 0; k < 8; k++) v |= (w >> 4 * k & 1) << (7 - k);
        stars[(i >> 1 & 255) * 32 + (i & 1 ? 0 : 16) + (i >> 9)] = (uint8_t)v;
    }
    return true;
}

HOT static void starry(const pic_t *q, int y0, int y1) {
    for (int sky = 0; sky < 2; sky++) {
        if (!(q->stars >> sky & 1)) continue;
        const uint16_t *const pal = q->pal + (sky ? 0x800 : 0xa00);
        for (int y = y0; y < y1; y++) {
            const uint8_t *s = stars + ((unsigned)(y + TOP + q->star_y[sky]) & 255) * 32 + (sky ? 16 : 0);
            for (unsigned i = 0; i < 16; i++) {
                const unsigned c = s[i];
                if ((c & 31) == 15) continue;
                const int x = (int)((i * 32 + (c & 31) - q->star_x[sky]) & 0x1ff) - LEFT;
                if (x >= BX && x < BX1) *AT(x, y) = pal[(c & 0xe0) >> 1 | q->blink % (c & 0x80 ? 15 : 16)];
            }
        }
    }
}
#endif

void cps_video_reset(void) {
    memset(&cps_v, 0, sizeof cps_v);
    memset(cps_gfxram, 0, GFXRAM_SIZE);
    cps_v.a[A_OBJ] = 0x9200, cps_v.a[A_SCR1] = 0x9000, cps_v.a[A_SCR2] = 0x9040, cps_v.a[A_SCR3] = 0x9080, cps_v.a[A_OTHER] = 0x9100;
    pal_gen++;
}

/* ---- the registers ---- */

INLINE uint8_t *ram_at(unsigned r, unsigned size) { return cps_gfxram + (((uint32_t)cps_v.a[r] << 8 & ~(size - 1)) & 0x3ffff); }
INLINE unsigned be16(const uint8_t *p) {
    uint16_t v;
    memcpy(&v, p, 2);
    return __builtin_bswap16(v);
}

/* brightness << 4 | a channel -> 4 bits */
static uint8_t level[256];
static void levels(void) {
    for (int b = 0; b < 16; b++)
        for (int c = 0; c < 16; c++) level[b << 4 | c] = (uint8_t)((c * 0x11 * (15 + b * 2) / 45 * 15 + 127) / 255);
}

/* the palette's pages that are on, one after another in the RAM */
HOT static void palette(void) {
    const uint8_t *s = ram_at(A_PAL, 0x400), *const from = s, *const end = cps_gfxram + GFXRAM_SIZE;
    const unsigned on = cps_v.b[B_PAL];
    if (!level[15]) levels();
    for (unsigned p = 0; p < 6; p++) {
        if (!(on >> p & 1)) {
            if (s != from) s += 0x400;
            continue;
        }
        if (s + 0x400 > end) break;
        uint16_t *d = cps_v.pal + p * 0x200;
        for (unsigned i = 0; i < 0x200; i++, s += 2) {
            const uint8_t *const l = level + (s[0] & 0xf0);
            d[i] = (uint16_t)(l[s[0] & 15] << 8 | l[s[1] >> 4] << 4 | l[s[1] & 15]);
        }
    }
    pal_gen++;
}

HOT void cps_a_write(unsigned r, uint16_t v) {
    cps_v.a[r & 31] = v;
    if (r == A_PAL) palette();
}

HOT void cps_objects(const uint8_t *from) {
    if (!from) from = ram_at(A_OBJ, 0x800);
    memcpy(cps_v.obj, from, sizeof cps_v.obj);
    cps_v.obj_pri = cps_v.o[O_PRI];
}

/* ---- a picture written down: core 0 ---- */

static int next_row;

INLINE pic_t *building(void) { return &pic[q_put % PICS]; }

static bool begin(void) {
    const uint32_t t0 = machine_us();
    if (q_put - q_got >= PICS) {
        stat.waited++;
        while (q_put - q_got >= PICS) {
            machine_waiting();
            if (machine_us() - t0 > 20000 || !t0) return false;
        }
    }
    pic_t *q = building();
    q->n_seg = 0, q->n_tiles = 0;
#ifdef PACKED_CELLS
    writing = q_put;
#endif
    begun = true, next_row = 0;
    return true;
}

/* a layer's tiles behind rows y0..y1 */
HOT static void tiles(pic_t *q, seg_t *s, int l) {
    static const uint8_t wide[3] = {3, 4, 5}, rows_of[3] = {32, 16, 8};
    const unsigned sh = wide[l], per = rows_of[l];
    const uint8_t *const ram = ram_at(A_SCR1 + (unsigned)l, 0x4000);
    const unsigned mask = (64u << sh) - 1;
    const unsigned v0 = ((unsigned)(s->y0 + TOP) + s->y[l]) & mask, low = (1u << sh) - 1;
    const unsigned r0 = v0 >> sh, n = ((v0 & low) + (unsigned)(s->y1 - s->y0) + low) >> sh;
    const bool all = l == 1 && s->video & 1;                 /* each row goes its own way */
    const unsigned c0 = all ? 0 : ((unsigned)(s->x[l] + LEFT) & mask) >> sh;
    const unsigned cols = all ? 64 : (((unsigned)(s->x[l] + LEFT) & low) + CPS_W + low) >> sh;
    if (q->n_tiles + n * cols > TILES) {
        stat.full++, s->on[l] = 0;
        return;
    }
    s->row0[l] = (uint16_t)r0, s->cols[l] = (uint8_t)cols, s->at[l] = (uint16_t)q->n_tiles;
    uint32_t *d = q->tiles + q->n_tiles;
    q->n_tiles += n * cols;
    if (q->n_tiles > stat.tiles) stat.tiles = q->n_tiles;
    for (unsigned c = 0; c < cols; c++, d++) {
        const unsigned col = (c0 + c) & 63;
        uint32_t *e = d;
        for (unsigned r = 0; r < n; r++, e += cols) {
            const unsigned row = (r0 + r) & 63;
            const unsigned at = (row & (per - 1)) + col * per + (row & ~(per - 1)) * 64;
            uint32_t w;
            memcpy(&w, ram + at * 4, 4);
            w = __builtin_bswap32(w);
            const uint32_t t = cps_tile(l, w >> 16);
            *e = T_NONE;
            if (t == GFX_NONE) {
#ifndef CPS2
                if (s->front[w >> 7 & 3] & 0x8000) *e = T_EMPTY << 10 | (w & 0x1ff);
#endif
                continue;
            }
            const unsigned odd = l == 0 ? col & 1 : 0;
#ifndef CPS2
            static ARC_HOT_CONST uint8_t units[3] = {1, 3, 255};
            /* nothing to draw in it (though that may stand before the objects) */
            if ((cps_blank[t >> 5] >> (t & 31) & units[l]) == units[l] && !(s->front[w >> 7 & 3] & 0x8000)) continue;
#endif
            *e = t << 10 | odd << 9 | (w & 0x1ff);
        }
    }
}

HOT void cps_rows(int y) {
    if (!begun && !begin()) return;
    pic_t *q = building();
    if (y <= next_row || q->n_seg == CPS_SEGS) return;
    if (q->n_seg == CPS_SEGS - 1) y = CPS_H;
    seg_t *s = &q->seg[q->n_seg++];
    const cps_video_t *v = &cps_v;
    s->y0 = (int16_t)next_row, s->y1 = (int16_t)y;
    s->layers = v->b[B_LAYERS], s->video = v->a[A_VIDEO], s->pri = v->obj_pri;
    static ARC_HOT_CONST uint8_t fronts_at[4] = B_FRONTS;
    for (int i = 0; i < 4; i++) s->front[i] = v->b[fronts_at[i]];
    for (int l = 0; l < 3; l++) s->x[l] = v->a[A_X1 + 2 * l], s->y[l] = v->a[A_Y1 + 2 * l];
    static ARC_HOT_CONST uint8_t bits[3] = LAYER_ON;
    s->on[0] = (s->layers & bits[0]) != 0;
    s->on[1] = (s->layers & bits[1]) && s->video & 4;
    s->on[2] = (s->layers & bits[2]) && s->video & 8;
#ifdef CPS2
    memset(s->front, 0, sizeof s->front);
#endif
    if (s->on[1] && s->video & 1) {
        const uint8_t *r = ram_at(A_OTHER, 0x800);
        for (int k = next_row; k < y; k++)
            q->rows[k] = (uint16_t)(s->x[1] + be16(r + (((unsigned)(k + TOP) + v->a[A_ROWS]) & 0x3ff) * 2));
    }
    for (int l = 0; l < 3; l++)
        if (s->on[l]) tiles(q, s, l);
    next_row = y;
}

HOT void cps_show(void) {
    cps_rows(CPS_H);
    if (!begun) {
        stat.dropped++;
        return;
    }
    begun = false;
    pic_t *q = building();
    /* the objects up to their end */
    const uint16_t *o = (const uint16_t *)cps_v.obj;
    unsigned n = 0;
    for (; n < CPS_OBJ_WORDS; n += 4) {
        uint16_t w[4];
        for (int k = 0; k < 4; k++) w[k] = __builtin_bswap16(o[n + k]);
#ifdef CPS2
        if (w[1] >= 0x8000 || w[3] >= 0xff00) break;
#else
        if (w[3] >= 0xff00) break;
#endif
        memcpy(q->obj + n, w, 8);
    }
    q->n_obj = n;
    q->ox = (int16_t)cps_v.o[O_X], q->oy = (int16_t)cps_v.o[O_Y];
#ifdef PACKED_CELLS
    for (unsigned i = 0; i < n; i += 4) {
        const unsigned at = q->obj[i + 3], nx = (at >> 8 & 15) + 1, ny = (at >> 12) + 1;
        const uint32_t code = q->obj[i + 2] + ((uint32_t)(q->obj[i + 1] & 0x6000) << 3);
        for (unsigned r = 0; r < ny; r++)
            for (unsigned c = 0, left; c < nx; c += left) {      /* those of a group at once */
                const uint32_t k = (at & 0x60 ? code + c : (code & ~15u) + ((code + c) & 15)) + 16 * r;
                left = 8 - (k & 7);
                cps2_packed(k * 2, writing);
            }
    }
#endif
    if (q->pal_gen != pal_gen) {
        q->pal_gen = pal_gen;
        memcpy(q->pal, cps_v.pal, PALETTE * 2);
        q->pal[PALETTE] = cps_v.pal[GROUND];
    }
#ifdef STARS_ON
    static const uint8_t star_on[2] = STARS_ON;
    q->stars = 0, q->blink = (uint8_t)(q_put / 16 % 240);
    for (int i = 0; i < 2; i++) {
        q->stars |= (uint8_t)(((cps_v.b[B_LAYERS] & star_on[i]) != 0) << i);
        q->star_x[i] = cps_v.a[A_STARS + 2 * !i], q->star_y[i] = cps_v.a[A_STARS + 2 * !i + 1];
    }
#endif
    stat.shown++;
    machine_barrier();
    q_put++;
}

/* ---- drawing: core 1 ---- */

/* a layer's pixels: as they are; its 15s may be in front; with CPS-2's layer bits, over others' or the first of them */
enum { OVER, OVER_FRONT, OVER_CODE, OVER_CODE1 };

typedef struct __attribute__((packed)) { uint32_t v; } any32_t;
INLINE uint32_t get2(const uint16_t *d) { return ((const any32_t *)(const void *)d)->v; }
INLINE void put2(uint16_t *d, uint32_t v) { ((any32_t *)(void *)d)->v = v; }
INLINE uint32_t nibble(uint32_t w, int flip, int i) { return w >> (flip ? 28 - 4 * i : 4 * i) & 15; }

/* 8 pixels of a layer: by fours (h: 0, 4), those without a hole in them two at a time */
INLINE void tile4(uint16_t *d, uint32_t w, const uint16_t *lut, int flip, int mode, unsigned code, uint32_t holes, int h) {
    if (!(holes & (h == (flip ? 4 : 0) ? 0xffffu : 0xffff0000u))) {
        uint32_t a = lut[nibble(w, flip, h)] | (uint32_t)lut[nibble(w, flip, h + 1)] << 16;
        uint32_t b = lut[nibble(w, flip, h + 2)] | (uint32_t)lut[nibble(w, flip, h + 3)] << 16;
        if (mode == OVER_CODE1) a |= 0x10001000u, b |= 0x10001000u;
        if (mode == OVER_CODE) a |= code | (get2(d + h) & 0x70007000u), b |= code | (get2(d + h + 2) & 0x70007000u);
        put2(d + h, a), put2(d + h + 2, b);
        return;
    }
#define PX(i) do { \
        const unsigned p = nibble(w, flip, i); \
        if (p != 15) d[i] = (uint16_t)(mode == OVER_CODE ? lut[p] | code | (d[i] & 0x7000) : mode == OVER_CODE1 ? lut[p] | 0x1000 : lut[p]); \
        else if (mode == OVER_FRONT) d[i] |= lut[15] & 0xf000; \
    } while (0)
    PX(h); PX(h + 1); PX(h + 2); PX(h + 3);
#undef PX
}
INLINE void tile8(uint16_t *d, uint32_t w, const uint16_t *lut, int flip, int mode, unsigned code) {
    if (w == ~0u && mode != OVER_FRONT) return;
    const uint32_t holes = w & w >> 1 & w >> 2 & w >> 3 & 0x11111111u;
    tile4(d, w, lut, flip, mode, code, holes, 0);
    tile4(d, w, lut, flip, mode, code, holes, 4);
}

/* A tile's rows out of the flash in one go: read while it is drawn each row would be a transfer of its own, and most of
 * the time is their beginnings. `s`: its first row, `step` words (all of them the row's) from one to the next */
INLINE const uint32_t *run_in(const uint32_t *s, int rows, int step) {
    static uint64_t near[32 * 2];
#ifdef LAYER_CELLS
    if ((uintptr_t)s - (uintptr_t)small < sizeof *small) return s;       /* (it is there already) */
#endif
    const unsigned w = (unsigned)(step < 0 ? -step : step);
    const uint32_t *from = step < 0 ? s - (rows - 1) * (int)w : s;
    uint64_t *d = near;
    const uint64_t *p = (const uint64_t *)(const void *)from;
    for (unsigned n = (unsigned)rows * w / 2; n; n--) *d++ = *p++;
    return (const uint32_t *)(const void *)near + (s - from);
}

/* `rows` rows of a tile `words` wide, its rows `step` words apart */
INLINE void tile_in(uint16_t *d, const uint32_t *s, int rows, int words, int step, const uint16_t *lut, int flipx, int mode, unsigned code) {
    for (; rows--; d += PITCH, s += step)
        for (int k = 0; k < words; k++) tile8(d + 8 * (flipx ? words - 1 - k : k), s[k], lut, flipx, mode, code);
}

typedef void (*tile_fn)(uint16_t *d, const uint32_t *s, int rows, int step, const uint16_t *lut, unsigned code);
#define TILE(name, words, flip, mode) \
    HOT static void name(uint16_t *d, const uint32_t *s, int rows, int step, const uint16_t *lut, unsigned code) { \
        tile_in(d, s, rows, words, step, lut, flip, mode, code); \
    }
#ifdef CPS2
TILE(t1, 1, 0, OVER_CODE) TILE(t1x, 1, 1, OVER_CODE) TILE(t2, 2, 0, OVER_CODE) TILE(t2x, 2, 1, OVER_CODE)
TILE(t4, 4, 0, OVER_CODE) TILE(t4x, 4, 1, OVER_CODE)
TILE(u1, 1, 0, OVER_CODE1) TILE(u1x, 1, 1, OVER_CODE1) TILE(u2, 2, 0, OVER_CODE1) TILE(u2x, 2, 1, OVER_CODE1)
TILE(u4, 4, 0, OVER_CODE1) TILE(u4x, 4, 1, OVER_CODE1)
static ARC_HOT_CONST tile_fn over[3][2] = {{t1, t1x}, {t2, t2x}, {t4, t4x}};
static ARC_HOT_CONST tile_fn first_of[3][2] = {{u1, u1x}, {u2, u2x}, {u4, u4x}};
#define plain (code == 0x10001000u ? first_of : over)
#define fronts plain
#else
TILE(t1, 1, 0, OVER) TILE(t1x, 1, 1, OVER) TILE(t2, 2, 0, OVER) TILE(t2x, 2, 1, OVER) TILE(t4, 4, 0, OVER) TILE(t4x, 4, 1, OVER)
TILE(f1, 1, 0, OVER_FRONT) TILE(f1x, 1, 1, OVER_FRONT) TILE(f2, 2, 0, OVER_FRONT) TILE(f2x, 2, 1, OVER_FRONT)
TILE(f4, 4, 0, OVER_FRONT) TILE(f4x, 4, 1, OVER_FRONT)
static ARC_HOT_CONST tile_fn plain[3][2] = {{t1, t1x}, {t2, t2x}, {t4, t4x}};
static ARC_HOT_CONST tile_fn fronts[3][2] = {{f1, f1x}, {f2, f2x}, {f4, f4x}};
#endif

/* a layer's tiles t[0..cols-1] at x: rows of them from `in` on */
HOT static void tile_row(const pic_t *q, const seg_t *s, int l, const uint32_t *t, int cols, unsigned wrap, int x, uint16_t *d,
                         unsigned in, int rows, bool front, unsigned code) {
    static ARC_HOT_CONST uint8_t step_of[3] = {2, 2, 4};
    const int wide = 8 << l;
    const uint16_t *const pal = q->pal + 0x200 * (l + 1);
    uint16_t lut[16];
    uint32_t have = ~0u;
    int c = 0;
    if (x + wide <= BX) c = (BX - x) / wide, x += c * wide;
    for (; x < BX1 && c < cols; c++, x += wide) {
        const uint32_t w = t[wrap ? (wrap - 1) & (unsigned)c : (unsigned)c];
        if (w == T_NONE) continue;
        int step = step_of[l];
#ifdef LAYER_CELLS
        const uint32_t *g = l == 2 ? NULL : gfx_at(w >> 10) + (w >> 9 & 1);
#else
        const uint32_t *g = gfx_at(w >> 10) + (w >> 9 & 1);
#endif
#ifndef CPS2
        static ARC_HOT_CONST uint32_t empty[4] = {~0u, ~0u, ~0u, ~0u};
        if (w >> 10 == T_EMPTY) g = empty, step = 0;
#endif
        const uint16_t *p = pal + (w & 31) * 16;
        const tile_fn *fn = plain[l];
        if (front) {
            const unsigned f = s->front[w >> 7 & 3];
            if (f) {
                if (have != (w & 0x19f)) {
                    have = w & 0x19f;
                    for (int i = 0; i < 16; i++) lut[i] = (uint16_t)(p[i] | (f >> i & 1) << 12);
                }
                p = lut;
                if (f & 0x8000) fn = fronts[l];
            }
        }
        const unsigned first = w & 0x40 ? (unsigned)(8 << l) - 1 - in : in;
        g += first * (unsigned)step;
        if (w & 0x40) step = -step;
        if (l && step && g) g = run_in(g, rows, step);
#ifdef GAME_UPRIGHT
        if (l && (x < BX || x + wide > BX1)) {   /* those 8 of its columns that are in the strip */
            fn = fn == fronts[l] ? fronts[0] : plain[0];
            for (int k = 0; k < 1 << l; k++)
                if (x + 8 * k > BX - 8 && x + 8 * k < BX1) fn[w >> 5 & 1](d + x + 8 * k, g + (w & 0x20 ? (1 << l) - 1 - k : k), rows, step, p, code);
            continue;
        }
#endif
#ifdef LAYER_CELLS
        if (l == 2) {            /* 8 rows of it are one piece */
            uint16_t *to = d + x;
            for (int left = rows, y = (int)first, n; left; left -= n, to += n * PITCH, y += w & 0x40 ? -n : n) {
                n = w & 0x40 ? (y & 7) + 1 : 8 - (y & 7);
                if (n > left) n = left;
                const uint32_t k = cps2_four((w >> 10) + (unsigned)(y >> 3) * 2);
                if (k == GFX_NONE) continue;
                fn[w >> 5 & 1](to, run_in(gfx_at(k) + (y & 7) * 4, n, step), n, step, p, code);
            }
            continue;
        }
#endif
        fn[w >> 5 & 1](d + x, g, rows, step, p, code);
    }
}

HOT static void layer(const pic_t *q, const seg_t *s, int l, int y0, int y1, bool front, unsigned code) {
    if (!s->on[l]) return;
    const unsigned sh = 3 + (unsigned)l, mask = (64u << sh) - 1, low = (1u << sh) - 1;
    const unsigned top = ((unsigned)(s->y0 + TOP) + s->y[l]) & mask & low;   /* s->y0's row in its first tiles */
    const bool ways = l == 1 && s->video & 1;
    for (int y = y0; y < y1; ) {
        const unsigned v = top + (unsigned)(y - s->y0), in = v & low;
        int rows = (int)(low + 1 - in);
        if (rows > y1 - y) rows = y1 - y;
        const uint32_t *t = q->tiles + s->at[l] + (v >> sh) * s->cols[l];
        unsigned x = (s->x[l] + LEFT) & mask;
        uint16_t *d = AT(0, y);
        if (ways) {
            int k = 1;
            while (k < rows && q->rows[y + k] == q->rows[y]) k++;
            rows = k;
            x = (q->rows[y] + LEFT) & mask;
            const unsigned c0 = x >> sh;
            const int n = 64 - (int)c0;
            tile_row(q, s, l, t + c0, n, 0, -(int)(x & low), d, in, rows, front, code);
            if (n * 16 - (int)(x & low) < BX1) tile_row(q, s, l, t, 64, 0, n * 16 - (int)(x & low), d, in, rows, front, code);
        } else tile_row(q, s, l, t, s->cols[l], 0, -(int)(x & low), d, in, rows, front, code);
        y += rows;
    }
}

/* 8 pixels of an object: hides (`pri`, a bit for each of the 8 things under it; 0: always shows) or shows, and is there
 * from now on */
INLINE void cell4(uint16_t *d, uint32_t w, const uint16_t *pal, int flip, unsigned pri, uint32_t holes, int h) {
    const uint32_t half = h == (flip ? 4 : 0) ? 0xffffu : 0xffff0000u;
    if ((holes & half) == (half & 0x11111111u)) return;
    if (!(holes & half)) {
        const uint32_t x = get2(d + h), y = get2(d + h + 2);
        /* nothing before it, and for all four the same under it */
        if (!((x | y) & 0x80008000u) && !(pri && ((x ^ y) | (x ^ (x << 16 | x >> 16))) & 0x70007000u)) {
            if (pri && pri >> (x >> 28) & 1) {
                put2(d + h, x | 0x80008000u), put2(d + h + 2, y | 0x80008000u);
                return;
            }
            put2(d + h, pal[nibble(w, flip, h)] | (uint32_t)pal[nibble(w, flip, h + 1)] << 16 | 0x80008000u);
            put2(d + h + 2, pal[nibble(w, flip, h + 2)] | (uint32_t)pal[nibble(w, flip, h + 3)] << 16 | 0x80008000u);
            return;
        }
    }
#define PX(i) do { \
        const unsigned p = nibble(w, flip, i); \
        if (p != 15) { \
            const unsigned o = d[i]; \
            if (!(o & 0x8000)) d[i] = (uint16_t)((pri && pri >> (o >> 12) & 1 ? o : pal[p]) | 0x8000); \
        } \
    } while (0)
    PX(h); PX(h + 1); PX(h + 2); PX(h + 3);
#undef PX
}
INLINE void cell8(uint16_t *d, uint32_t w, const uint16_t *pal, int flip, unsigned pri) {
    if (w == ~0u) return;
    const uint32_t holes = w & w >> 1 & w >> 2 & w >> 3 & 0x11111111u;
    cell4(d, w, pal, flip, pri, holes, 0);
    cell4(d, w, pal, flip, pri, holes, 4);
}
#define CELL(name, a, b, flip, behind) \
    HOT static void name(uint16_t *d, const uint32_t *s, int rows, int step, const uint16_t *pal, unsigned pri) { \
        (void)pri; \
        for (; rows--; d += PITCH, s += step) cell8(d + a, s[0], pal, flip, behind), cell8(d + b, s[1], pal, flip, behind); \
    }
#ifdef GAME_UPRIGHT
/* (its `pri` is never 0; half of one, for those at a strip's edge) */
CELL(cell_p, 0, 8, 0, pri) CELL(cell_px, 8, 0, 1, pri)
#define cell cell_p
#define cell_x cell_px
HOT static void half(uint16_t *d, const uint32_t *s, int rows, int step, const uint16_t *pal, unsigned pri, int flip) {
    if (flip) for (; rows--; d += PITCH, s += step) cell8(d, s[0], pal, 1, pri);
    else for (; rows--; d += PITCH, s += step) cell8(d, s[0], pal, 0, pri);
}
#else
CELL(cell, 0, 8, 0, 0) CELL(cell_x, 8, 0, 1, 0) CELL(cell_p, 0, 8, 0, pri) CELL(cell_px, 8, 0, 1, pri)
#endif

/* the objects' part of rows y0..y1, the frontmost first */
HOT static void objects(const pic_t *q, int y0, int y1, const uint8_t *pris) {
#ifdef CPS2
    const int wrap = 0x3ff;
#else
    const int wrap = 0x1ff;
#endif
    for (unsigned i = 0; i < q->n_obj; i += 4) {
#ifdef CPS2
        const uint16_t *o = q->obj + q->n_obj - 4 - i;
#else
        const uint16_t *o = q->obj + i;
#endif
        const unsigned at = o[3];
        const int nx = (at >> 8 & 15) + 1, ny = (at >> 12) + 1;
        int x = o[0], y = o[1];
        uint32_t code = o[2];
        unsigned pri = 1u << 1;
#ifdef CPS2
        pri = pris[x >> 13];
        code += (uint32_t)(y & 0x6000) << 3;
        if (!(at & 0x80)) x -= q->ox, y -= q->oy;
        x += LEFT, y += TOP;
#else
        (void)pris;
#endif
        /* the picture's rows, going round */
        y = (y - TOP) & wrap;
        if (((y0 - y) & wrap) >= ny * 16 && ((y - y0) & wrap) >= y1 - y0) continue;
        const uint16_t *pal = q->pal + (at & 31) * 16;
        for (int r = 0; r < ny; r++) {
            int sy = ((y + TOP + r * 16) & wrap) - TOP, first = 0, rows = 16;
            if (sy < y0) first = y0 - sy, rows -= first, sy = y0;
            if (sy + rows > y1) rows = y1 - sy;
            if (rows <= 0) continue;
            const uint32_t line = 0x10u * (unsigned)(at & 0x40 ? ny - 1 - r : r);
            uint16_t *const d = AT(0, sy);
            for (int c = 0; c < nx; c++) {
                const int sx = ((x + c * 16) & wrap) - LEFT;
                if (sx <= BX - 16 || sx >= BX1) continue;
                const unsigned k = (unsigned)(at & 0x20 ? nx - 1 - c : c);
#ifdef CPS2
                const uint32_t n = at & 0x60 ? code + k + line : (code & ~15u) + ((code + k) & 15) + line;
#else
                const uint32_t n = (code & ~15u) + ((code + k) & 15) + line;
#endif
                const uint32_t g = cps_cell(n);
                if (g == GFX_NONE) continue;
                const uint32_t *s = gfx_at(g) + (at & 0x40 ? 15 - first : first) * 2;
                const int step = at & 0x40 ? -2 : 2;
                s = run_in(s, rows, step);
#ifdef GAME_UPRIGHT
                if (sx < BX || sx + 16 > BX1) {
                    for (int h = 0; h < 2; h++)
                        if (sx + 8 * h > BX - 8 && sx + 8 * h < BX1)
                            half(d + sx + 8 * h, s + (at & 0x20 ? !h : h), rows, step, pal, pri, at >> 5 & 1);
                    continue;
                }
#endif
                (at & 0x20 ? pri ? cell_px : cell_x : pri ? cell_p : cell)(d + sx, s, rows, step, pal, pri);
            }
        }
    }
}

HOT static void rows_in(const pic_t *q, const seg_t *s, int y0, int y1) {
    unsigned l[4];
    for (int i = 0; i < 4; i++) l[i] = s->layers >> (6 + 2 * i) & 3;
#ifdef CPS2
    /* which layers an object is behind, by its number and by what the layers drew */
    unsigned p[4];
    for (int i = 0; i < 4; i++) p[i] = s->pri >> 4 * l[i] & 15;
    for (int i = 0; i < 3; i++)
        if (!l[i]) l[i] = l[i + 1], p[i] = p[i + 1], l[i + 1] = 0;
    uint8_t pris[8];
    unsigned m0 = 0xaa, m1 = 0xcc;
    if (p[0] > p[1]) m0 &= ~0x88u;
    if (p[0] > p[2]) m0 &= ~0xa0u;
    if (p[1] > p[2]) m1 &= ~0xc0u;
    pris[0] = 0xff;
    for (unsigned i = 1; i < 8; i++)
        pris[i] = (uint8_t)(i <= p[0] && i <= p[1] && i <= p[2] ? 0xfe
                            : (i <= p[0] ? m0 : 0) | (i <= p[1] ? m1 : 0) | (i <= p[2] ? 0xf0 : 0));
    for (int i = 0; i < 3; i++)
        if (l[i]) layer(q, s, (int)l[i] - 1, y0, y1, false, (0x1000u << i) * 0x10001u);
    objects(q, y0, y1, pris);
#else
    for (int i = 0; i < 4; i++) {
        if (l[i]) layer(q, s, (int)l[i] - 1, y0, y1, i < 3 && !l[i + 1], 0);
        else objects(q, y0, y1, NULL);
    }
#endif
}

bool HOT cps_work(uint32_t beam) {
    static const pic_t *q;
    static int k;
    static uint32_t base, done;
    static int cold;
    if (q_put == q_got) return q = NULL, false;
    if (!q) {
        machine_barrier();
        /* the first two after a pause come at any place of the beam, and slowly (nothing is cached): the paused one
         * stays for them, the next is in step */
        const uint32_t now = machine_us();
        if (now - done > 60000) cold = 2;
        if (cold) {
            cold--, done = now;
            q_got++;
            return true;
        }
        q = &pic[q_got % PICS];
        k = 0;
        base = beam / PIC_H * PIC_H;
    }
    const int y = k * BAND;
    if (beam - base < (uint32_t)(y + BAND)) return true;          /* still being shown */
    if (beam - base >= (uint32_t)(PIC_H + y)) stat.late++;        /* the next picture's beam is here already */
    const uint32_t ground = q->pal[PALETTE] * 0x10001u;
    for (uint32_t *d = (uint32_t *)band; d < (uint32_t *)(void *)((uint8_t *)band + BAND_BYTES); d += 4) d[0] = d[1] = d[2] = d[3] = ground;
#ifdef GAME_UPRIGHT
    bx = CPS_W - BAND - y;
#ifdef STARS_ON
#error "stars: not in strips"
#endif
    for (int i = 0; i < q->n_seg; i++) rows_in(q, &q->seg[i], q->seg[i].y0, q->seg[i].y1);
    /* two columns at a time, two rows of each: their four pixels in two words, turned into two others */
    for (int x = BAND - 2, n = y; x >= 0; x -= 2, n += 2) {
        uint32_t *d1 = (uint32_t *)(void *)(fb + n * CPS_H), *d0 = (uint32_t *)(void *)(fb + (n + 1) * CPS_H);
        const uint32_t *s = (const uint32_t *)(const void *)(band + EDGE + x);
        const uint32_t m = 0x0fff0fffu;
        for (int r = 0; r < CPS_H / 4; r++, s += 2 * PITCH, d0 += 2, d1 += 2) {
            const uint32_t a = s[0], b = s[PITCH / 2], c = s[PITCH], e = s[PITCH / 2 * 3];
            d0[0] = ((a & 0xffff) | b << 16) & m, d0[1] = ((c & 0xffff) | e << 16) & m;
            d1[0] = (a >> 16 | (b & 0xffff0000u)) & m, d1[1] = (c >> 16 | (e & 0xffff0000u)) & m;
        }
    }
#else
#ifdef STARS_ON
    if (q->stars) starry(q, y, y + BAND);
#endif
    for (int i = 0; i < q->n_seg; i++) {
        const seg_t *s = &q->seg[i];
        const int a = s->y0 > y ? s->y0 : y, b = s->y1 < y + BAND ? s->y1 : y + BAND;
        if (a < b) rows_in(q, s, a, b);
    }
    uint32_t *d = (uint32_t *)(fb + y * CPS_W);
    for (int r = 0; r < BAND; r++) {
        const uint32_t *s = (const uint32_t *)(band + r * PITCH + EDGE);
        for (int x = 0; x < CPS_W / 2; x += 4, d += 4, s += 4)
            d[0] = s[0] & 0x0fff0fff, d[1] = s[1] & 0x0fff0fff, d[2] = s[2] & 0x0fff0fff, d[3] = s[3] & 0x0fff0fff;
    }
#endif
    if (++k == BANDS) {
        q = NULL;
        done = machine_us();
        machine_barrier();
        q_got++;
    }
    return true;
}

void cps_video_stat(uint32_t frames) {
    (void)frames;
    printf("stat: pictures: %lu shown, %lu dropped, %lu waited for; %lu bands late; up to %lu tiles, %lu layers without room\n", (unsigned long)stat.shown,
           (unsigned long)stat.dropped, (unsigned long)stat.waited, (unsigned long)stat.late, (unsigned long)stat.tiles, (unsigned long)stat.full);
#ifdef PACKED_CELLS
    cps2_cache_stat();
#endif
    memset(&stat, 0, sizeof stat);
}
