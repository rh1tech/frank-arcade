/*
 * frank-arcade — 1942's and 1943's picture: a line at a time in the board's
 * own 256 x 224, turned a quarter into the frame buffer.
 *
 * After MAME's 1942_v.cpp and 1943_v.cpp (BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "cap8.h"

#define HOT ARC_HOT("cap8_video")

cap8_video_t cap8_v;

/* the ROMs' pixels, a byte each, by rows */
static uint8_t *chars, *tiles, *sprites;
static uint8_t blank[2048 / 8];          /* characters with nothing in them */
static uint16_t pal[256];                /* RGB444 */
static uint8_t char_pen[256], tile_pen[256], obj_pen[256];   /* through the lookup PROMs: a colour of pal[] */
#if !GAME_1942
static uint8_t *back;
static uint8_t back_pen[256], black;     /* black: a colour that is */
#define LAST_BACK 127u
#endif

/* a pixel's bits are plane[] (the highest first) + x[] + y * row, counted from each byte's top */
static void unpack(uint8_t *to, const uint8_t *from, unsigned n, unsigned w, unsigned h, unsigned planes,
                   const uint32_t *plane, const uint16_t *x, unsigned row, unsigned size) {
    for (unsigned i = 0; i < n; i++, machine_busy())
        for (unsigned y = 0; y < h; y++)
            for (unsigned c = 0; c < w; c++) {
                unsigned v = 0;
                for (unsigned p = 0; p < planes; p++) {
                    const uint32_t b = i * size + y * row + x[c] + plane[p];
                    v = v << 1 | (from[b >> 3] >> (7 - (b & 7)) & 1);
                }
                *to++ = (uint8_t)v;
            }
}

bool cap8_video_init(void) {
    const uint8_t *p = cap8_rom[R_PROMS];
    static const uint32_t two[] = {4, 0};
    uint16_t x[32];
    for (int i = 0; i < 256; i++) pal[i] = (uint16_t)((p[i] & 15) << 8 | (p[i + 0x100] & 15) << 4 | (p[i + 0x200] & 15));

    const unsigned n_chars = GAME_1942 ? 512 : 2048;
    if (!chars) {
        chars = machine_alloc(n_chars * 64);
        tiles = machine_alloc(GAME_1942 ? 512 * 256 : 512 * 1024);
        sprites = machine_alloc((GAME_1942 ? 512 : 2048) * 256);
#if !GAME_1942
        back = machine_alloc(128 * 1024);
        if (!back) return machine_error = "Not enough memory", false;
#endif
    }
    if (!chars || !tiles || !sprites) return machine_error = "Not enough memory", false;

    for (unsigned i = 0; i < 32; i++) x[i] = (uint16_t)((i & 3) + (i >> 2 & 1) * 8);
    unpack(chars, cap8_rom[R_CHARS], n_chars, 8, 8, 2, two, x, 16, 128);
    memset(blank, 0, sizeof blank);
    for (unsigned i = 0; i < n_chars; i++) {
        unsigned any = 0;
        for (unsigned k = 0; k < 64; k++) any |= chars[i * 64 + k];
        if (!any) blank[i >> 3] |= (uint8_t)(1u << (i & 7));
    }
    const uint32_t half = GAME_1942 ? 0x8000 * 8 : 0x20000 * 8;
    const uint32_t obj[] = {half + 4, half, 4, 0};
    for (unsigned i = 0; i < 16; i++) x[i] = (uint16_t)((i & 3) + (i >> 2 & 1) * 8 + (i >> 3) * 256);
    unpack(sprites, cap8_rom[R_OBJ], GAME_1942 ? 512 : 2048, 16, 16, 4, obj, x, 16, 512);
#if GAME_1942
    static const uint32_t three[] = {0, 0x4000 * 8, 0x8000 * 8};
    for (unsigned i = 0; i < 16; i++) x[i] = (uint16_t)((i & 7) + (i >> 3) * 128);
    unpack(tiles, cap8_rom[R_TILES], 512, 16, 16, 3, three, x, 8, 256);
    for (int i = 0; i < 256; i++) {
        char_pen[i] = 0x80 | (p[0x300 + i] & 15);
        tile_pen[i] = p[0x400 + i] & 15;
        obj_pen[i] = 0x40 | (p[0x500 + i] & 15);
    }
#else
    const uint32_t half2 = 0x8000 * 8, four[] = {half2 + 4, half2, 4, 0};
    for (unsigned i = 0; i < 32; i++) x[i] = (uint16_t)((i & 3) + (i >> 2 & 1) * 8 + (i >> 3) * 512);
    unpack(tiles, cap8_rom[R_TILES], 512, 32, 32, 4, obj, x, 16, 2048);
    unpack(back, cap8_rom[R_TILES2], 128, 32, 32, 4, four, x, 16, 2048);
    for (int i = 0; i < 256; i++) {
        char_pen[i] = 0x40 | (p[0x300 + (i & 0x7f)] & 15);
        tile_pen[i] = (uint8_t)((p[0x500 + i] & 3) << 4 | (p[0x400 + i] & 15));
        back_pen[i] = (uint8_t)((p[0x700 + i] & 3) << 4 | (p[0x600 + i] & 15));
        if (i < 64 && !pal[i]) black = (uint8_t)i;
        obj_pen[i] = (uint8_t)(0x80 | (p[0x900 + i] & 7) << 4 | (p[0x800 + i] & 15));
    }
#endif
    return true;
}

/* a line, 32 to the left of it and to the right for what is half in it */
#define SIDE 32
static union { uint8_t b[SIDE + 256 + SIDE]; uint32_t w[(SIDE + 256 + SIDE) / 4]; } line_buf;
#define line (line_buf.b + SIDE)

HOT static void char_line(unsigned y) {
    const uint8_t *code = cap8_f->video + (y >> 3) * 32, *attr = code + 0x400;
    const unsigned r = (y & 7) * 8;
    for (unsigned c = 0; c < 32; c++) {
        const unsigned a = attr[c];
        const unsigned n = code[c] | (GAME_1942 ? (a & 0x80) << 1 : (a & 0xe0) << 3);
        if (blank[n >> 3] >> (n & 7) & 1) continue;
        const uint8_t *s = chars + n * 64 + r, *pen = char_pen + ((a & (GAME_1942 ? 0x3f : 0x1f)) << 2);
        uint8_t *d = line + c * 8;
        for (unsigned i = 0; i < 8; i++)
            if (s[i]) d[i] = pen[s[i]];
    }
}

#if GAME_1942

HOT static void tile_line(unsigned y) {
    const unsigned scroll = (cap8_v.scroll[0] | (unsigned)cap8_v.scroll[1] << 8) & 0x1ff, bank = cap8_v.bank << 4;
    uint8_t *d = line - (scroll & 15);
    for (unsigned c = scroll >> 4, i = 0; i < 17; i++, c++, d += 16) {
        const uint8_t *t = cap8_v.bg + ((c & 31) << 5) + (y >> 4);
        const unsigned a = t[0x10], n = t[0] | (a & 0x80) << 1;
        const uint8_t *s = tiles + n * 256 + (a & 0x40 ? 15 - (y & 15) : y & 15) * 16, *pen = tile_pen + ((a & 0x1f) << 3);
        if (a & 0x20) for (int k = 0; k < 16; k++) d[k] = pen[s[15 - k]] | bank;
        else for (int k = 0; k < 16; k++) d[k] = pen[s[k]] | bank;
    }
}

/* the sprites' hardware: 0-15 on every line, 16-23 on the upper half of them, 24-31 on the lower; the first to draw wins */
HOT static void sprite_line(unsigned y) {
    const unsigned v = (y - 1) & 0xff;
    for (int h = 496; h >= 128; h -= 16) {
        const unsigned h7 = h >> 7 & 1, h8 = h >> 8 & 1, c4 = h8 != (h7 ^ 1), c3 = ((v >> 7) & c4) != (h7 ^ 1);
        const uint8_t *o = cap8_f->sprites + (((h >> 4 & 7) | c3 << 3 | c4 << 4) << 2);
        const unsigned a = o[1], len = a >> 6, rows = len == 3 ? 16 : 1u << len;
        const unsigned lv = (~v - 1 + o[2]) & 0xff, need = len == 3 ? 0 : 0xf0 & ~((rows - 1) << 4);
        if ((~lv & 0xff) > (~(unsigned)o[2] & 0xff) || (lv & need) != need) continue;
        const unsigned dy = y - o[2];
        if (dy >= rows * 16) continue;
        unsigned n = (o[0] & 0x7f) | (a & 0x20) << 2 | (o[0] & 0x80) << 1;
        n = (n & ~(rows - 1)) + (dy >> 4);
        const int x = o[3] - (int)((a & 0x10) << 4);
        if (x <= -16) continue;
        const uint8_t *s = sprites + (n & 511) * 256 + (dy & 15) * 16, *pen = obj_pen + ((a & 15) << 4);
        uint8_t *d = line + x;
        for (int k = 0; k < 16; k++)
            if (s[k] != 15) d[k] = pen[s[k]];
    }
}

HOT static void draw_line(unsigned y) {
    tile_line(y);
    sprite_line(y);
    char_line(y);
}

#else

/* bit 6 of a pixel until the characters are drawn: the front layer's; bit 7: a sprite's */
HOT static void draw_line(unsigned y) {
    if (cap8_v.layers & 0x20) {
        const unsigned scroll = cap8_v.scroll[3] | (unsigned)cap8_v.scroll[4] << 8;
        uint8_t *d = line - (scroll & 31);
        for (unsigned c = scroll >> 5, i = 0; i < 9; i++, c++, d += 32) {
            const uint8_t *t = cap8_rom[R_MAPS] + 0x8000 + ((c & 2047) * 8 + (y >> 5)) * 2;
            const unsigned a = t[1];
            const uint8_t *s = back + (t[0] & LAST_BACK) * 1024 + (a & 0x80 ? 31 - (y & 31) : y & 31) * 32, *pen = back_pen + ((a & 0x3c) << 2);
            if (a & 0x40) for (int k = 0; k < 32; k++) d[k] = pen[s[31 - k]];
            else for (int k = 0; k < 32; k++) d[k] = pen[s[k]];
        }
    } else {
        memset(line_buf.b, black, sizeof line_buf.b);
    }
    if (cap8_v.layers & 0x10) {
        const unsigned scroll = cap8_v.scroll[0] | (unsigned)cap8_v.scroll[1] << 8, ty = (y + cap8_v.scroll[2]) & 255;
        uint8_t *d = line - (scroll & 31);
        for (unsigned c = scroll >> 5, i = 0; i < 9; i++, c++, d += 32) {
            const uint8_t *t = cap8_rom[R_MAPS] + ((c & 2047) * 8 + (ty >> 5)) * 2;
            const unsigned a = t[1], n = t[0] | (a & 1) << 8;
            const uint8_t *s = tiles + n * 1024 + (a & 0x80 ? 31 - (ty & 31) : ty & 31) * 32, *pen = tile_pen + ((a & 0x3c) << 2);
            const int flip = a & 0x40 ? 31 : 0;
            for (int k = 0; k < 32; k++) {
                const unsigned v = pen[s[k ^ flip]];
                if (v != 15) d[k] = (uint8_t)(v | 0x40);
            }
        }
    }
    if (cap8_v.layers & 0x40) {   /* the first sprite in a place has it, even when it is behind the front layer */
        static union { uint8_t b[SIDE + 256 + SIDE]; uint32_t w[(SIDE + 256 + SIDE) / 4]; } taken;
        const uint8_t *behind = cap8_rom[R_PROMS] + 0x900;
        bool clean = false;
        for (const uint8_t *o = cap8_v.drawn, *const end = o + sizeof cap8_v.drawn; o < end; o += 4) {
            const unsigned dy = y - o[2];
            if (dy >= 16) continue;
            const unsigned a = o[1], n = o[0] | (a & 0xe0) << 3;
            const int x = o[3] - (int)((a & 0x10) << 4);
            if (x <= -16) continue;
            if (!clean) memset(&taken, 0, sizeof taken), clean = true;
            const uint8_t *s = sprites + n * 256 + dy * 16;
            uint8_t *d = line + x, *t = taken.b + SIDE + x;
            const unsigned c = (a & 15) << 4;
            for (int k = 0; k < 16; k++)
                if (s[k] && !t[k]) {
                    t[k] = 1;
                    if (!(d[k] & 0x40) || !(behind[c + s[k]] & 8)) d[k] = obj_pen[c + s[k]];
                }
        }
    }
    for (uint32_t *w = line_buf.w + SIDE / 4, *const end = w + 64; w < end; w++) *w &= ~((~*w & 0x80808080u) >> 1);
    if (cap8_v.chars) char_line(y);
}
#endif

HOT void cap8_video_draw(uint16_t *fb) {
    for (unsigned y = 16; y < 240; y++) {
        draw_line(y);
        const uint8_t *s = line;
        for (uint16_t *d = fb + 255 * CAP8_W + (y - 16); d >= fb; d -= CAP8_W) *d = pal[*s++];
    }
}
