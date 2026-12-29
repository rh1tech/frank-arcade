/*
 * frank-arcade — the Wolf Unit's picture from logs (draw.h).
 *
 * Core 0 keeps the logs; for each blit it walks the rows once, notes where the
 * source stands at each band's first row, and has the graphics pages brought
 * in. Core 1 takes the newest picture (a triple buffer of descriptions) and
 * draws it band by band beside the frame buffer, each copied in whole once
 * the beam has left its rows: what is on screen is never half drawn.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "draw.h"

#include "platform/stream.h"
#include "row.h"
#include "store.h"

#define HOT ARC_HOT("draw")
#define PAGE_ROWS 254          /* of 256: the last two hold what the CPU clears with */
#define BAND 16
#define BANDS ((WOLF_H + BAND - 1) / BAND)
#define LOGS 5                 /* the two pages', one waiting, one being drawn, one spare */
#define ITEMS 1024
#define POOL 2048
#define CROWDED 160
#define POKES 64
#define AHEAD_WORDS (DRAW_AHEAD / 4)

typedef struct {
    wolf_blit_t b;             /* ypos and clips within the page */
    uint16_t pool;             /* its places at the bands, in drawing order */
    uint8_t first, last;       /* bands, in drawing order (yflip: first > last) */
} item_t;
typedef struct { uint32_t off, iy : 20, sy : 12, len; } place_t;   /* len: bytes of the source its rows of the band read */

typedef struct {
    uint16_t clear;            /* what the page was cleared to */
    uint16_t n, pool_n;
    uint16_t limit;            /* items it may take before the hidden ones are looked for */
    uint8_t shows, pokes;      /* times it was shown; the CPU's reads and writes of single pixels */
    uint8_t still;             /* times it was shown with no more in it than before, */
    uint16_t still_n;          /* which was this */
    uint32_t serial;
} log_head_t;

static item_t items[LOGS][ITEMS] ARC_COLD_BSS;
static place_t pool[LOGS][POOL] ARC_COLD_BSS;
static uint8_t reach[LOGS][ITEMS][2] ARC_COLD_BSS;      /* an item's first and last band, the lower first */
static log_head_t logs[LOGS];

/* a page: from its log, or (-1) from the video RAM */
static struct {
    int8_t log;
    uint32_t from, to;         /* pixels the CPU has filled in a row, not done yet: a clearing, mostly */
    uint16_t clear;            /* with this */
} page[2];
#define UNDER_WAY(p) (page[p].to != page[p].from)
#define PAGE_PX (PAGE_ROWS * 512u)
uint32_t draw_fill_next = ~0u; /* where the CPU's own filling of a page goes on */
static uint32_t vram_gen;      /* the video RAM's pictures changed */

/* A screen that stands still while its colours are cycled need not be drawn again and again out of a long log: the idle
 * time puts it into the video RAM besides, and it is shown from there while its log has no more than that (Mortal
 * Kombat's texts: 700 letters a picture) */
#define STILL 3                /* shown so many times */
#define STILL_ITEMS 48         /* fewer: not worth it */
static struct { uint32_t serial; int n; } copy[2];     /* a page's: so many of that log's items are in (< 0: rows to be cleared before) */
#define COPIED(p) (page[p].log >= 0 && copy[p].serial == logs[page[p].log].serial && copy[p].n == logs[page[p].log].n)

/* what core 1 is to draw */
typedef struct {
    int8_t log;                /* -1: the video RAM */
    bool on;
    int16_t row, col, x0, x1;
    uint16_t n;
    uint32_t gen, pal_gen;
    uint32_t dirty[4];         /* palettes changed since the picture before */
} pic_t;
static pic_t pic[3];
static int building, taken = 1;
static volatile uint32_t waiting = 2;      /* pic index; NEW: not taken yet */
#define NEW 0x100u
static uint32_t dirty[4], pal_gen;
static pic_t last;             /* what was published last */

/* a palette's colour (R in bits 14:10) as the frame buffer has it (machine.rgb444) */
#ifdef ARC_RGB444
#define PIXEL(v) ((uint16_t)(((v) >> 11 & 15) << 8 | ((v) >> 6 & 15) << 4 | ((v) >> 1 & 15)))
#else
#define PIXEL(v) ((uint16_t)(((v) >> 10 & 31) | ((v) & 0x3e0) | ((v) & 31) << 10))
#endif

/* the palettes as of the picture handed over: core 1 comes to it when the machine is in its next
 * frame, which may load an arena's colours and black them out again before it ends */
static uint16_t pal_shown[32768] ARC_COLD_BSS __attribute__((aligned(8)));

static uint16_t *fb, *lut, *band_px;
draw_stat_t draw_stat;

/* ---- the logs: core 0 ---- */

static bool log_used(int l) {
    if (page[0].log == l || page[1].log == l) return true;
    /* core 1 may move `waiting` to `taken` between these: look at all three */
    for (int i = 0; i < 3; i++)
        if (i != building && pic[i].log == l) return true;
    return false;
}

static int log_new(uint16_t clear) {
    static uint32_t serial;
    for (int l = 0; l < LOGS; l++)
        if (!log_used(l)) {
            store_free((unsigned)l);
            logs[l] = (log_head_t){.clear = clear, .limit = CROWDED, .serial = ++serial};
            return l;
        }
    return -1;
}

static void fill_rows(int p, int from, int to, uint16_t v) {
    uint32_t *d = (uint32_t *)(vram + (uint32_t)(p * 256 + from) * 512);
    for (uint32_t n = (uint32_t)(to - from) * 256; n; n--) *d++ = v * 0x10001u;
}

/* one of a log's items, in the video RAM */
static void item_vram(int p, int l, int i) {
    wolf_blit_t b = items[l][i].b;
    b.ypos = (int16_t)((b.ypos + p * 256) & 0x1ff), b.topclip = (int16_t)(b.topclip + p * 256);
    b.botclip = (int16_t)(b.botclip + p * 256);
    wolf_blit(&b, vram);
}

static bool copy_step(int p) {
    const int l = page[p].log;
    if (l < 0 || logs[l].still < STILL || logs[l].n < STILL_ITEMS || COPIED(p)) return false;
    if (copy[p].serial != logs[l].serial || copy[p].n > logs[l].n) {
        copy[p].serial = logs[l].serial, copy[p].n = -PAGE_ROWS;      /* the clearing's rows first */
    }
    if (copy[p].n < 0) {
        const int r = PAGE_ROWS + copy[p].n, z = r + 32 < PAGE_ROWS ? r + 32 : PAGE_ROWS;
        fill_rows(p, r, z, logs[l].clear);
        copy[p].n = z - PAGE_ROWS;
        return true;
    }
    for (int k = 4; k && copy[p].n < logs[l].n; k--) item_vram(p, l, copy[p].n++);
    machine_barrier();
    if (COPIED(p)) draw_stat.copied++;
    return true;
}

/* a page into the video RAM */
static void flush(int p) {
    if (page[p].log >= 0 && COPIED(p)) {
        page[p].log = -1;
        vram_gen++;
    } else if (page[p].log >= 0) {
        const int l = page[p].log;
        page[p].log = -1;
        fill_rows(p, 0, PAGE_ROWS, logs[l].clear);
        for (int i = 0; i < logs[l].n; i++) item_vram(p, l, i);
        draw_stat.flushes++;
        vram_gen++;
    }
    if (UNDER_WAY(p)) {
        uint32_t *d = (uint32_t *)(void *)(vram + (uint32_t)p * 256 * 512 + page[p].from);
        for (uint32_t n = (page[p].to - page[p].from) / 2; n; n--) *d++ = page[p].clear * 0x10001u;
        page[p].from = page[p].to = 0;
        draw_fill_next = ~0u;
        vram_gen++;
    }
}

void draw_flush(void) { flush(0), flush(1); }

void HOT draw_touch(uint32_t row) {
    if ((row & 255) < PAGE_ROWS) flush((int)(row >> 8) & 1);
    vram_gen++;
}

/* the whole page: a new log */
static void HOT cleared(int p, uint16_t v) {
    page[p].from = page[p].to = 0;
    page[p].log = -1;
    page[p].log = (int8_t)log_new(v);
    if (page[p].log < 0) fill_rows(p, 0, PAGE_ROWS, v), vram_gen++;
}

static bool log_blit(int l, const wolf_blit_t *b);
/* the CPU's filling, as far as it is, into the page's log (as rectangles) or the video RAM */
static void settle(int p) {
    uint32_t a = page[p].from;
    const uint32_t b = page[p].to;
    if (a == b) return;
    while (a < b && page[p].log >= 0) {
        const uint32_t col = a & 511, left = b - a, n = col || left < 512 ? (512 - col < left ? 512 - col : left) : left & ~511u;
        const wolf_blit_t f = {.command = 12, .palette = page[p].clear & 0xff00, .color = page[p].clear & 0xff,
                               .xpos = (int16_t)col, .ypos = (int16_t)(a >> 9), .width = (uint16_t)(n < 512 ? n : 512),
                               .height = (uint16_t)(n < 512 ? 1 : n >> 9), .xstep = 0x100, .ystep = 0x100,
                               .botclip = PAGE_ROWS - 1, .rightclip = 511};
        if (!log_blit(page[p].log, &f)) break;
        a += n;
    }
    if (a < b) {
        flush(p);
        return;
    }
    page[p].from = page[p].to = 0;
}

/* the CPU writes v to n pixels from the w-th of the video RAM on: those kept as a page's filling */
uint32_t HOT draw_fill(uint32_t w, uint32_t n, uint16_t v) {
    const int p = (int)(w >> 17) & 1;
    const uint32_t at = w & 0x1ffff;
    if (at >= PAGE_PX) return 0;
    if (!UNDER_WAY(p) || at != page[p].to || v != page[p].clear) {
        if (at && ((n < 128 && w != draw_fill_next) || page[p].log < 0)) return 0;   /* (or it goes on, after a clearing between) */
        settle(p);
        page[p].from = page[p].to = at, page[p].clear = v;
    }
    if (n > PAGE_PX - at) n = PAGE_PX - at;
    page[p].to = at + n;
    draw_fill_next = w + n;
    if (!page[p].from && at + n == PAGE_PX) cleared(p, v);
    return n;
}

void HOT draw_row_in(uint32_t row, const uint16_t *two, bool uniform) {
    const int p = (int)(row >> 8) & 1, r = (int)(row & 255);
    if (r < PAGE_ROWS) {
        const uint32_t at = (uint32_t)r * 512;
        if (uniform && r == 0) settle(p), page[p].from = 0, page[p].to = 1024, page[p].clear = two[0];
        else if (uniform && UNDER_WAY(p) && at == page[p].to && page[p].clear == two[0]) page[p].to += 1024;
        else {
            flush(p);
            goto copy;
        }
        if (!page[p].from && page[p].to == PAGE_PX) cleared(p, two[0]);
        return;
    }
copy:
    vram_gen++;
    memcpy(vram + row * 512, two, 2048);
}

/* 2 bytes at a bit of the graphics, on core 0 */
static uint32_t HOT get16(uint32_t offset) {
    const uint32_t at = offset >> 3, o = at & (PG_SIZE - 1);
    if (at + 2 > GFX_SIZE) return 0;
    const uint8_t *p = store_page(at >> PG_SHIFT) + o;
    const uint32_t hi = o + 1 < PG_SIZE ? p[1] : *store_page((at >> PG_SHIFT) + 1);
    return (p[0] | hi << 8) >> (offset & 7);
}

/* a blit into log l, page-relative; false: no room */
static bool HOT log_blit(int l, const wolf_blit_t *b) {
    log_head_t *g = &logs[l];
    if (g->n >= ITEMS || g->pool_n + BANDS > POOL) return false;
    item_t *it = &items[l][g->n];
    place_t *pl = &pool[l][g->pool_n];
    const row_fmt_t f = row_fmt(b);
    uint32_t offset = b->offset, lo = ~0u, hi = 0;
    int sy = b->ypos, cur = -1, n = 0, first = 0;
    const bool data = (b->command & 15) < 12 || f.skip;
    for (int iy = 0; iy < b->height << 8;) {
        const bool seen = sy >= b->topclip && sy <= b->botclip;
        if (seen) {
            const int k = sy / BAND;
            if (k != cur) {
                if (n >= BANDS || (n && k != cur + (f.yflip ? -1 : 1))) break;   /* round the 512: not a page's */
                if (!n) first = k;
                cur = k;
                pl[n++] = (place_t){.off = offset, .iy = (uint32_t)iy, .sy = (uint32_t)sy};
            }
            if (offset < lo) lo = offset;
            hi = offset;
        } else if (n) break;                       /* past the page's end */
        const uint32_t v = f.skip && data ? get16(offset) & 255 : 0;
        const uint32_t row = offset;
        sy = (f.yflip ? sy - 1 : sy + 1) & 0x1ff;
        ROW_NEXT(b, &f, offset, iy, v, get16);
        if (seen) pl[n - 1].len = (f.scale ? (row >> 3) + f.rowbytes : (offset >> 3) + 2) - (pl[n - 1].off >> 3);
    }
    if (!n) return true;
    if (data) store_keep(lo >> (3 + PG_SHIFT), ((hi >> 3) + f.rowbytes) >> PG_SHIFT, (unsigned)l);
    it->b = *b;
    reach[l][g->n][0] = (uint8_t)(first < cur ? first : cur), reach[l][g->n][1] = (uint8_t)(first < cur ? cur : first);
    it->pool = g->pool_n, it->first = (uint8_t)first, it->last = (uint8_t)cur;
    g->pool_n = (uint16_t)(g->pool_n + n);
    g->n++;
    return true;
}

/* A page's pixels that later items draw, a bit each; an item, from the last to the first:
 * its own that none of them does, if any. */
static uint32_t over[PAGE_ROWS * 16] ARC_COLD_BSS;
static struct { bool seen, zero, nonzero; } cover;
static void cover_span(const span_t *s) {
    const uint32_t mask = (1u << s->bpp) - 1, per = 25 / s->bpp;
    const uint32_t at = (uint32_t)((uintptr_t)s->d / 2), a = s->step > 0 ? at : at - (uint32_t)(s->n - 1), z = a + (uint32_t)s->n;
    for (uint32_t x = a; x < z;) {
        const uint32_t w = x >> 5, e = (w + 1) * 32 < z ? (w + 1) * 32 : z, n = e - x;
        const uint32_t free = ~over[w] & (n == 32 ? ~0u : ((1u << n) - 1) << (x & 31));
        uint32_t m = 0;
        if (free && !(cover.zero && cover.nonzero)) {
            uint32_t k = s->step > 0 ? x - a : z - 1 - x;   /* the pixel of the span at x */
            if (s->xstep == 0x100 && s->step > 0) {
                for (uint32_t i = x & 31, left = n; left;) {
                    uint32_t v = bits(s->src, s->bit + k * s->bpp), c = left < per ? left : per;
                    k += c, left -= c;
                    for (; c; c--, v >>= s->bpp, i++) m |= (uint32_t)((v & mask) != 0) << i;
                }
            } else for (uint32_t i = x & 31, left = n; left; left--, i++, k += (uint32_t)s->step)
                m |= (uint32_t)((bits(s->src, s->bit + (s->xstep == 0x100 ? k : (s->frac + k * s->xstep) >> 8) * s->bpp) & mask) != 0) << i;
            if (!cover.nonzero) m = ~m;
        } else m = ~0u;
        m &= free;
        if (m) over[w] |= m, cover.seen = true;
        x = e;
    }
}
static bool covers(const wolf_blit_t *b) {
    const uint32_t m = b->command & 15;
    cover.seen = false;
    cover.zero = m >= 12 || (0xafau >> m & 1), cover.nonzero = m >= 12 || (0xfccu >> m & 1);
    wolf_blit_spans(b, NULL, cover_span);
    return cover.seen;
}

/* Some screens are drawn over and over with no clearing between. The items that later ones
 * hide are looked for in idle time (nothing reads what they draw), from the last back. */
static struct { int8_t log; int16_t i, n; uint32_t serial; } cull = {.log = -1};
static uint16_t cull_head[256] ARC_COLD_BSS, cull_next[ITEMS] ARC_COLD_BSS;
static uint8_t hidden[ITEMS] ARC_COLD_BSS;

static void cull_step(void) {
    const int i = --cull.i;
    const wolf_blit_t *b = &items[cull.log][i].b;
    const uint32_t h = ((b->offset ^ (uint32_t)b->xpos << 12 ^ (uint32_t)b->ypos << 20 ^ b->palette) * 2654435761u) >> 24;
    uint32_t k = cull_head[h];
    while (k != 0xffff && memcmp(&items[cull.log][k].b, b, sizeof *b)) k = cull_next[k];
    hidden[i] = k != 0xffff || !covers(b);        /* the very same again, or its pixels all are */
    if (k == 0xffff) cull_next[i] = cull_head[h], cull_head[h] = (uint16_t)i;
}

/* the page's log without them, as a new one: core 1 may be drawing from the old */
static bool cull_end(int p) {
    const int from = cull.log, to = log_new(logs[from].clear);
    cull.log = -1;
    if (to < 0) return false;
    const log_head_t *const g = &logs[from];
    log_head_t *const t = &logs[to];
    for (int i = 0; i < g->n; i++) {
        if (i >= cull.i && i < cull.n && hidden[i]) continue;
        const item_t *it = &items[from][i];
        const uint32_t end = i + 1 < g->n ? it[1].pool : g->pool_n, n = end - it->pool;
        if ((it->b.command & 15) < 12 || it->b.command & 0x80) {
            uint32_t lo = ~0u, hi = 0;
            for (uint32_t k = it->pool; k < end; k++) {
                const uint32_t o = pool[from][k].off >> 3;
                if (o < lo) lo = o;
                if (o + pool[from][k].len > hi) hi = o + pool[from][k].len;
            }
            store_keep(lo >> PG_SHIFT, (hi + 8) >> PG_SHIFT, (unsigned)to);
        }
        memcpy(&pool[to][t->pool_n], &pool[from][it->pool], n * sizeof(place_t));
        items[to][t->n] = *it;
        items[to][t->n].pool = t->pool_n;
        memcpy(reach[to][t->n], reach[from][i], 2);
        t->n++, t->pool_n = (uint16_t)(t->pool_n + n);
    }
    t->limit = (uint16_t)(t->n + 48), t->shows = g->shows;
    t->still = g->still, t->still_n = t->n;
    if (copy[p].serial == g->serial && copy[p].n == g->n) copy[p].serial = t->serial, copy[p].n = t->n;    /* (the same picture) */
    page[p].log = (int8_t)to;
    draw_stat.thinned++;
    return true;
}
static bool culling(int p) { return cull.log >= 0 && page[p].log == cull.log && logs[cull.log].serial == cull.serial; }

/* The CPU is about to read or write (read: or needs what is there) the two pixels at w of the
 * video RAM. False: they are there. True: the page is a log still; they are there now for
 * `read`, and draw_poke() is to be told of a write. */
bool draw_peek(uint32_t w, bool read) {
    const int p = (int)(w >> 17) & 1, r = (int)(w >> 9 & 255), x = (int)(w & 511);
    if (r < PAGE_ROWS) settle(p);
    if (r >= PAGE_ROWS || page[p].log < 0 || logs[page[p].log].pokes >= POKES) {
        draw_touch(w >> 9);
        return false;
    }
    const int l = page[p].log;
    logs[l].pokes++;
    if (!read) return true;
    vram[w] = vram[w + 1] = logs[l].clear;
    for (int i = 0; i < logs[l].n; i++) {
        if (r / BAND < reach[l][i][0] || r / BAND > reach[l][i][1]) continue;
        wolf_blit_t b = items[l][i].b;
        if (r < b.topclip || r > b.botclip) continue;
        b.ypos = (int16_t)((b.ypos + p * 256) & 0x1ff), b.topclip = b.botclip = (int16_t)(w >> 9);
        if (b.leftclip < x) b.leftclip = (int16_t)x;
        if (b.rightclip > x + 1) b.rightclip = (int16_t)(x + 1);
        if (b.leftclip <= b.rightclip) wolf_blit(&b, vram);
    }
    return true;
}
/* two rows of the video RAM are to be read: those alone out of the page's log (Mortal Kombat clears a page with the
 * blank top of the other, at every picture) */
void draw_row_out(uint32_t row) {
    const int p = (int)(row >> 8) & 1, r = (int)(row & 255);
    if (r >= PAGE_ROWS) return;
    settle(p);
    if (page[p].log < 0 || COPIED(p)) return;
    const int l = page[p].log;
    fill_rows(p, r, r + 2, logs[l].clear);
    for (int i = 0; i < logs[l].n; i++) {
        if (r / BAND < reach[l][i][0] || r / BAND > reach[l][i][1]) continue;     /* (r is even: one band) */
        wolf_blit_t b = items[l][i].b;
        if (b.topclip < r) b.topclip = (int16_t)r;
        if (b.botclip > r + 1) b.botclip = (int16_t)(r + 1);
        if (b.topclip > b.botclip) continue;
        b.ypos = (int16_t)((b.ypos + p * 256) & 0x1ff), b.topclip = (int16_t)(b.topclip + p * 256), b.botclip = (int16_t)(b.botclip + p * 256);
        wolf_blit(&b, vram);
    }
}

/* it wrote them */
void draw_poke(uint32_t w) {
    const int p = (int)(w >> 17) & 1;
    const uint16_t v[2] = {vram[w], vram[w + 1]};
    for (int i = 0; i < 2; i++) {
        const wolf_blit_t b = {.command = 12, .palette = v[i] & 0xff00, .color = v[i] & 0xff, .xpos = (int16_t)((w & 511) + (uint32_t)i),
                               .ypos = (int16_t)(w >> 9 & 255), .width = 1, .height = 1, .xstep = 0x100, .ystep = 0x100,
                               .botclip = PAGE_ROWS - 1, .rightclip = 511};
        if (!log_blit(page[p].log, &b)) {
            draw_touch(w >> 9);
            vram[w] = v[0], vram[w + 1] = v[1];
            return;
        }
    }
}

static void cull_begin(int l) {
    cull.log = (int8_t)l, cull.serial = logs[l].serial, cull.i = cull.n = (int16_t)logs[l].n;
    memset(cull_head, 0xff, sizeof cull_head);
    memset(over, 0, sizeof over);
}
/* the log is full: now, then */
static bool cull_now(int p) {
    if (!culling(p)) cull_begin(page[p].log);
    int found = 0;
    for (int i = cull.i; i < cull.n; i++) found += hidden[i];
    for (; cull.i && found < ITEMS / 8; found += hidden[cull.i]) cull_step();   /* some: the rest in idle time again */
    return cull_end(p);
}

bool draw_idle(void) {
    for (int p = 0; p < 2; p++)
        if (culling(p)) {
            for (int n = 4; n && cull.i; n--) cull_step();
            if (!cull.i) cull_end(p);
            return true;
        }
    for (int p = 0; p < 2; p++) {
        const int l = page[p].log;
        if (l < 0 || logs[l].shows < 2 || logs[l].n < logs[l].limit) continue;
        cull_begin(l);
        return true;
    }
    for (int p = 0; p < 2; p++)
        if (copy_step(p)) return true;
    return false;
}

void HOT draw_blit(const wolf_blit_t *b) {
    const int p = b->topclip >> 8 & 1;
    if (!(b->command & 15) || !b->height || !b->width || b->topclip > b->botclip) return;
    if ((b->botclip >> 8 & 1) == p && (b->botclip & 255) < PAGE_ROWS) {
        settle(p);
        if (page[p].log >= 0) {
            wolf_blit_t r = *b;
            r.topclip &= 255, r.botclip &= 255, r.ypos = (int16_t)((r.ypos - p * 256) & 0x1ff);
            if (log_blit(page[p].log, &r)) return;
            if (cull_now(p) && log_blit(page[p].log, &r)) return;
            flush(p);
        }
    } else {
        draw_flush();
    }
    vram_gen++;
    wolf_blit(b, vram);
}

#ifdef WOLF_LATE
/* host only: the other core takes a picture late, while the machine runs the next frame */
static uint32_t late_in;
static void late_take(void) {
    static uint32_t beam;
    while (draw_work(beam)) beam = beam / WOLF_H * WOLF_H + WOLF_H;
    beam += WOLF_H;
}
#endif

void HOT draw_palette(uint32_t i) {
    dirty[i >> 13] |= 1u << (i >> 8 & 31), pal_gen++;
#ifdef WOLF_LATE
    if (late_in && !--late_in) late_take();
#endif
}

void HOT draw_show(const view_t *v) {
#ifdef WOLF_LATE
    static uint32_t seed = 1;
    late_take();
    seed = seed * 1103515245u + 12345u;
    late_in = 1 + (seed >> 16) % (1u << (4 + (seed >> 8) % 10));   /* palette words written first: up to 8192 */
#endif
    const int p = v->row >> 8 & 1;
    settle(p);
    if (page[p].log >= 0 && ((v->row & 255) || v->col + WOLF_W > 512)) flush(p);   /* a scrolled page */
    pic_t *q = &pic[building];
    q->log = page[p].log, q->on = v->on, q->row = v->row, q->col = v->col, q->x0 = v->x0, q->x1 = v->x1;
    q->n = q->log >= 0 ? logs[q->log].n : 0;
    if (q->log >= 0 && logs[q->log].shows < 9) logs[q->log].shows++;
    q->gen = q->log >= 0 ? logs[q->log].serial : vram_gen, q->pal_gen = pal_gen;
    if (q->log >= 0) {
        log_head_t *const g = &logs[q->log];
        if (g->n != g->still_n) g->still_n = g->n, g->still = 0;
        else if (g->still < 255) g->still++;
        if (COPIED(p)) q->log = -1, q->gen = ~g->serial;
    }
    if (q->log == last.log && q->on == last.on && q->row == last.row && q->col == last.col && q->x0 == last.x0 && q->x1 == last.x1 && q->n == last.n &&
        q->gen == last.gen && q->pal_gen == last.pal_gen) {
        draw_stat.same++;
        q->log = -1;
        return;                        /* it is on the screen */
    }
    if (q->log >= 0) store_ready((unsigned)q->log);
    memcpy(q->dirty, dirty, sizeof dirty);
    for (uint32_t i = 0; i < 128; i++)
        if (dirty[i >> 5] >> (i & 31) & 1)
            for (uint32_t j = i * 256; j < i * 256 + 256; j++) {
                const uint32_t c = pal[j];
                pal_shown[j] = PIXEL(c);
            }
    last = *q;
    draw_stat.shown++;
    machine_barrier();
    const uint32_t was = __atomic_exchange_n(&waiting, (uint32_t)building | NEW, __ATOMIC_SEQ_CST);
    building = (int)(was & 3);
    if (was & NEW) draw_stat.dropped++;    /* never taken: its palettes stay to be told */
    else memset(dirty, 0, sizeof dirty);
    pic[building].log = -1;
}

/* ---- drawing: core 1 ---- */

ROW_INLINE void put(uint16_t *d, uint32_t px, int zero, int nonzero, const uint16_t *pl, uint32_t color) {
    if (px) {
        if (nonzero == COPY) *d = pl[px];
        else if (nonzero == COLOR) *d = (uint16_t)color;
    } else {
        if (zero == COPY) *d = pl[0];
        else if (zero == COLOR) *d = (uint16_t)color;
    }
}

ROW_INLINE void span_plain(const span_t *s, int zero, int nonzero, uint32_t bpp) {
    const uint32_t mask = (1u << bpp) - 1, per = 25 / bpp, color = s->color;
    const uint16_t *pl = lut + s->pal;
    const int step = s->step;
    uint32_t bit = s->bit;
    uint16_t *d = s->d;
    int n = s->n;
    for (; n >= (int)per; n -= (int)per) {
        uint32_t v = bits(s->src, bit);
        bit += per * bpp;
#pragma GCC unroll 8
        for (uint32_t k = 0; k < per; k++) {
            put(d, v & mask, zero, nonzero, pl, color);
            d += step;
            v >>= bpp;
        }
    }
    if (n > 0) {
        uint32_t v = bits(s->src, bit);
        do {
            put(d, v & mask, zero, nonzero, pl, color);
            d += step;
            v >>= bpp;
        } while (--n);
    }
}

ROW_INLINE void span_scaled(const span_t *s, int zero, int nonzero) {
    const uint32_t bpp = s->bpp, mask = (1u << bpp) - 1, color = s->color, xstep = s->xstep;
    const uint16_t *pl = lut + s->pal;
    const int step = s->step;
    uint32_t f = s->frac;
    uint16_t *d = s->d;
    for (int n = s->n; n > 0; n--) {
        put(d, bits(s->src, s->bit + (f >> 8) * bpp) & mask, zero, nonzero, pl, color);
        d += step;
        f += xstep;
    }
}

/* most is drawn one of a few ways: those in SRAM */
#define SPANS(where, name, z, nz) \
    static void where name##_x(const span_t *s) { span_plain(s, z, nz, s->bpp); } \
    static void where name##_s(const span_t *s) { span_scaled(s, z, nz); }
#define COLD __attribute__((noinline))
SPANS(COLD, p0, COPY, SKIP)
SPANS(COLD, p1, SKIP, COPY)
SPANS(COLD, p01, COPY, COPY)
SPANS(COLD, c0, COLOR, SKIP)
SPANS(COLD, c0p1, COLOR, COPY)
SPANS(COLD, c1, SKIP, COLOR)
SPANS(COLD, p0c1, COPY, COLOR)
#define FWD(name, z, nz, bpp) static void HOT name##_##bpp(const span_t *s) { \
    if (s->step > 0) span_plain(&(span_t){s->src, s->bit, s->d, s->n, 1, bpp, s->pal, s->color, 0, 0}, z, nz, bpp); \
    else span_plain(&(span_t){s->src, s->bit, s->d, s->n, -1, bpp, s->pal, s->color, 0, 0}, z, nz, bpp); }
FWD(p1, SKIP, COPY, 4)
FWD(p1, SKIP, COPY, 5)
FWD(p1, SKIP, COPY, 6)
FWD(p1, SKIP, COPY, 7)
FWD(c1, SKIP, COLOR, 6)

static void HOT fill(const span_t *s) {
    uint16_t *d = s->step > 0 ? s->d : s->d - (s->n - 1);
    for (int n = s->n; n > 0; n--) *d++ = s->color;
}

static span_fn HOT pick(const wolf_blit_t *b, uint32_t bpp) {
    static ARC_HOT_CONST span_fn plain_fn[16] = {0, p0_x, p1_x, p01_x, c0_x, c0_x, c0p1_x, c0p1_x,
                                                 c1_x, p0c1_x, c1_x, p0c1_x, fill, fill, fill, fill};
    static ARC_HOT_CONST span_fn scaled_fn[16] = {0, p0_s, p1_s, p01_s, c0_s, c0_s, c0p1_s, c0p1_s,
                                                  c1_s, p0c1_s, c1_s, p0c1_s, fill, fill, fill, fill};
    const uint32_t m = b->command & 15;
    if (b->xstep != 0x100) return scaled_fn[m];
    if (m == 2) return bpp == 6 ? p1_6 : bpp == 7 ? p1_7 : bpp == 5 ? p1_5 : bpp == 4 ? p1_4 : p1_x;
    if (bpp == 6 && m == 8) return c1_6;
    return plain_fn[m];
}

/* n bytes of the graphics, on core 1: the page is in; `tmp` when they cross into the next */
ROW_INLINE const uint8_t *seen_bytes(uint32_t at, uint32_t n, uint8_t *tmp) {
    if (at + n + 4 > GFX_SIZE) at = 0;
    const uint32_t o = at & (PG_SIZE - 1), pg = at >> PG_SHIFT;
    const uint8_t *p = store_ptr(pg) + o;
    if (o + n + 3 <= PG_SIZE) return p;
    const uint32_t k = PG_SIZE - o;
    memcpy(tmp, p, k < n + 3 ? k : n + 3);
    if (n + 3 > k) memcpy(tmp + k, store_ptr(pg + 1), n + 3 - k);
    return tmp;
}
static uint32_t HOT seen16(uint32_t offset) {
    uint8_t t[8];
    const uint8_t *p = seen_bytes(offset >> 3, 2, t);
    return (p[0] | (uint32_t)p[1] << 8) >> (offset & 7);
}

static uint8_t row_tmp[1160] __attribute__((aligned(4)));

/* the graphics on their way to two buffers in turn: an item's, while the one before it is drawn */
static stream_t stream;
static uint32_t *ahead;        /* DRAW_AHEAD bytes for the two */

/* the source of an item's rows in a band, asked for */
static void HOT fetch(uint32_t *to, const place_t *pl, uint32_t words) {
    const uint32_t at = pl->off >> 3 & ~3u, o = at & (PG_SIZE - 1);
    const uint32_t n1 = (PG_SIZE - o) >> 2 < words ? (PG_SIZE - o) >> 2 : words;
    stream_start(&stream, to, store_ptr(at >> PG_SHIFT) + o, n1, n1 < words ? store_ptr((at >> PG_SHIFT) + 1) : NULL, words - n1);
}
/* its size; 0: too long for it, or past the graphics' end */
ROW_INLINE uint32_t fetch_words(const place_t *pl) {
    const uint32_t at = pl->off >> 3 & ~3u, words = ((pl->off >> 3) + pl->len + 4 - at + 3) >> 2;
    return words > AHEAD_WORDS || words > PG_SIZE / 4 || at + words * 4 > GFX_SIZE ? 0 : words;
}

/* an item's rows in a band, into it; buf: its source, or NULL */
static void HOT band_item(const item_t *it, const place_t *pl, int k, uint16_t *px, int col, const uint8_t *buf) {
    const wolf_blit_t *b = &it->b;
    const row_fmt_t f = row_fmt(b);
    const span_fn fn = pick(b, f.bpp);
    span_t s = {.bpp = f.bpp, .pal = b->palette, .color = lut[(b->palette | b->color) & 0x7fff], .xstep = b->xstep,
                .step = f.xflip ? -1 : 1};
    const int left = b->leftclip > col ? b->leftclip : col;
    const int right = b->rightclip < col + WOLF_W - 1 ? b->rightclip : col + WOLF_W - 1;
    if (left > right) return;
    const int top = k * BAND, end = b->height << 8;
    const int lo = top > b->topclip ? top : b->topclip, hi = top + BAND - 1 < b->botclip ? top + BAND - 1 : b->botclip;
    const bool data = (b->command & 15) < 12 || f.skip;
    int sy = (int)pl->sy, iy = pl->iy;
    if (buf && !f.scale && !(b->startskip | b->endskip)) {   /* most of them */
        uint32_t bit = pl->off & 31;
        uint16_t *row = px + (sy - top) * WOLF_W - col;
        const int dy = f.yflip ? -1 : 1, width = b->width;
        int n = (end - iy + 255) >> 8;
        const int m = f.yflip ? sy - lo + 1 : hi - sy + 1;
        if (n > m) n = m;
        for (; n > 0; n--, row += dy * WOLF_W) {
            stream_poll(&stream);
            int w = width, x = b->xpos;
            const uint32_t bit0 = bit;
            if (f.skip) {
                const uint32_t v = bits(buf, bit);
                const int pre = (int)(v & 15) << f.preskip;
                bit += 8;
                w -= pre + ((int)(v >> 4 & 15) << f.postskip);
                x = (f.xflip ? x - pre : x + pre);
            }
            if (w <= 0) continue;
            x &= 0x3ff;
            if (f.xflip ? x + 1 < w : x + w > 0x400) row_draw(b, &f, bit0 & 7, buf + (bit0 >> 3), row, left, right, fn, &s);   /* round the 1024 */
            else {
                int a, z;
                if (!f.xflip) a = left > x ? left - x : 0, z = right - x + 1;
                else a = x > right ? x - right : 0, z = x - left + 1;
                if (z > w) z = w;
                if (z > a) {
                    s.src = buf, s.bit = bit + (uint32_t)a * f.bpp, s.n = z - a;
                    s.d = row + (f.xflip ? x - a : x + a);
                    fn(&s);
                    STAT(pixels += (uint32_t)s.n);
                    STAT(rows++);
                    STAT(src_bytes += ((uint32_t)s.n * f.bpp + 7) / 8);
                }
            }
            bit += (uint32_t)w * f.bpp;
        }
        return;
    }
    uint32_t offset = pl->off;
    const uint32_t base = (offset >> 3 & ~3u);
    while (iy < end && sy >= lo && sy <= hi) {
        stream_poll(&stream);
        const uint8_t *src = !data ? row_tmp : buf ? buf + ((offset >> 3) - base) : seen_bytes(offset >> 3, f.rowbytes, row_tmp);
        const uint32_t first = bits(src, offset & 7);
        row_draw(b, &f, offset, src, px + (sy - top) * WOLF_W - col, left, right, fn, &s);
        sy += f.yflip ? -1 : 1;
        ROW_NEXT(b, &f, offset, iy, first, seen16);
    }
}

static void HOT copy_words(uint32_t *d, const uint32_t *s, uint32_t n) {
    for (; n >= 4; n -= 4, d += 4, s += 4) {
        const uint32_t a = s[0], b = s[1], c = s[2], e = s[3];
        d[0] = a, d[1] = b, d[2] = c, d[3] = e;
    }
    for (; n; n--) *d++ = *s++;
}

/* the items of each band, a bit each: made as a picture begins */
static uint32_t in_band[BANDS][(ITEMS + 31) / 32];
static void HOT find_bands(const pic_t *q) {
    memset(in_band, 0, sizeof in_band);
    const uint8_t (*r)[2] = reach[q->log];
    for (uint32_t i = 0; i < q->n; i++)
        for (uint32_t k = r[i][0]; k <= r[i][1]; k++) in_band[k][i >> 5] |= 1u << (i & 31);
}

static void HOT band_vram(const pic_t *q, int k, int rows) {
    uint16_t *d = band_px;
    for (int y = k * BAND; y < k * BAND + rows; y++) {
        const uint16_t *s = vram + ((uint32_t)(q->row + y) & 0x1ff) * 512;
        for (uint32_t x = (uint32_t)q->col; x < (uint32_t)q->col + WOLF_W; x++) *d++ = lut[s[x & 0x1ff] & 0x7fff];
    }
}

static void HOT band_log(const pic_t *q, int k, int rows) {
    const log_head_t *g = &logs[q->log];
    const uint32_t c = lut[g->clear & 0x7fff] * 0x10001u;
    uint32_t *d = (uint32_t *)band_px;
    for (int n = rows * WOLF_W / 8; n; n--, d += 4) d[0] = c, d[1] = c, d[2] = c, d[3] = c;
    const uint32_t *map = in_band[k], *const map_end = map + ((uint32_t)q->n + 31) / 32;
    uint32_t w = map < map_end ? *map : 0, base = 0;
    const item_t *it = NULL;
    const place_t *pl = NULL;
    uint32_t at = 0, n = 0;        /* where its source is in `ahead`, words (0: not there) */
    for (;;) {
        /* the next item, its source asked for while this one is drawn: before or after this one's */
        while (!w && ++map < map_end) w = *map, base += 32;
        const item_t *it2 = NULL;
        const place_t *pl2 = NULL;
        uint32_t at2 = 0, n2 = 0;
        bool later = false;
        if (n) stream_wait(&stream);
        if (w) {
            const uint32_t i = base + (uint32_t)__builtin_ctz(w);
            w &= w - 1;
            it2 = &items[q->log][i];
            const int a = it2->first, z = it2->last;
            pl2 = pool[q->log] + it2->pool + (a <= z ? k - a : a - k);
            n2 = fetch_words(pl2);
            if (n && at < n2) at2 = at + n, later = at2 + n2 > AHEAD_WORDS;
            if (later) at2 = 0;
            else if (n2) fetch(ahead + at2, pl2, n2);
        }
        if (it) band_item(it, pl, k, band_px, q->col, n ? (const uint8_t *)(ahead + at) : NULL);
        if (!it2) break;
        if (later) fetch(ahead, pl2, n2);
        it = it2, pl = pl2, at = at2, n = n2;
    }
}

static const pic_t *q;         /* the picture being drawn, */
static int k;                  /* its next band, */
static uint32_t base;          /* the beam's count when that began */

void draw_stop(void) {
    q = NULL;
    waiting &= 3;
    memset(dirty, 0xff, sizeof dirty);
    for (int i = 0; i < 3; i++) pic[i].log = -1;
    last.log = -2;
}

bool HOT draw_work(uint32_t beam) {
    if (!q) {
        if (!(waiting & NEW)) return false;
        taken = (int)(__atomic_exchange_n(&waiting, (uint32_t)taken, __ATOMIC_SEQ_CST) & 3);
        machine_barrier();
        q = &pic[taken];
        for (int i = 0; i < 128; i++)
            if (q->dirty[i >> 5] >> (i & 31) & 1)
                copy_words((uint32_t *)(lut + i * 256), (const uint32_t *)(pal_shown + i * 256), 128);
        if (q->on && q->log >= 0) find_bands(q);
        k = 0;
        base = beam / WOLF_H * WOLF_H;
    }
    const int y = k * BAND, rows = WOLF_H - y < BAND ? WOLF_H - y : BAND;
    if (beam - base < (uint32_t)(y + rows)) return true;     /* still being shown */
    if (beam - base >= (uint32_t)(WOLF_H + y)) draw_stat.late++;   /* the next picture's beam is here already */
    if (!q->on) memset(band_px, 0, (size_t)(rows * WOLF_W * 2));
    else if (q->log >= 0) band_log(q, k, rows);
    else band_vram(q, k, rows);
    if (q->x0 > 0 || q->x1 < WOLF_W)
        for (int i = 0; i < rows; i++) {
            uint16_t *d = band_px + i * WOLF_W;
            for (int x = 0; x < q->x0; x++) d[x] = 0;
            for (int x = q->x1; x < WOLF_W; x++) d[x] = 0;
        }
    copy_words((uint32_t *)(fb + y * WOLF_W), (const uint32_t *)band_px, (uint32_t)(rows * WOLF_W / 2));
    draw_stat.bands++;
    if (++k == BANDS) q = NULL;
    return true;
}

void draw_begin(uint16_t *f, uint16_t *l, uint16_t *b, void *a) {
    fb = f, lut = l, band_px = b, ahead = a;
    stream_init(&stream);
}

void draw_reset(void) {
    page[0].log = page[1].log = cull.log = -1;
    copy[0].serial = copy[1].serial = 0;
    page[0].from = page[0].to = page[1].from = page[1].to = 0;
    draw_fill_next = ~0u;
    draw_stop();
    vram_gen++;
}
