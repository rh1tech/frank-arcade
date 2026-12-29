/*
 * frank-arcade — CPS-2's graphics and samples (up to 20 and 8 MB), put into
 * the flash once: the tiles without their repetitions, their planes made into
 * pixels, and then the samples, packed (qs_kb_t).
 *
 * The first 8 MB are the objects': a cell of 16x16 (128 bytes) is found by a
 * map. The next 8 are the layers', whose biggest tiles are four cells in a
 * row: there it is four that are kept together (but see LAYER_CELLS). What is
 * past those is objects' again.
 *
 * In flash: a header (its sector written last, so a copy cut short is none),
 * the maps, the small cells, the cells, the fours, more cells, the samples' heads, the samples.
 * The samples there is no room for are packed into memory at every start.
 *
 * With PACKED_CELLS the graphics are the index of their groups (a group's offset, or NONE32: blank), and the groups.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>

#include "cps2.h"
#include "cores/qsound/qsound.h"
#ifdef PACKED_CELLS
#include "miniz.h"
#include "platform/stream.h"
#endif

#define SECTOR 4096u
#ifdef PACKED_CELLS
#define MAGIC (0x32535400u + PACKED_CELLS)
#else
#define MAGIC 0x32535045u          /* "CPS2", with packed samples */
#endif
#define WINDOW 0x200000u           /* the chips' lines are crossed within 2 MB */
#define NONE 0xffffu
#define MAPS_AT SECTOR
#ifdef PACKED_CELLS
#define NONE32 0xffffffffu
#define MAPS_BYTES (GROUPS * 4)
#else
#define MAPS_BYTES ((CELLS + FOURS + MORE) * 2)
#endif
#define SECTORS(n) (((n) + SECTOR - 1) & ~(SECTOR - 1))
#define SMALL_AT (MAPS_AT + SECTORS(MAPS_BYTES))
#ifdef LAYER_CELLS
#define HOW_BYTES SECTORS(LAYER_CELLS)          /* how to make each of the small cells, then they */
#define DATA_AT (SMALL_AT + HOW_BYTES + SECTORS(LAYER_CELLS * 96))
#else
#define DATA_AT SMALL_AT
#endif
#ifdef PACKED_CELLS
#define HASH 2u
#else
#define HASH 0x10000u
#endif
#define KB (SAMPLES_SIZE / 1024)
#define HEADS_BYTES ((KB * (uint32_t)sizeof(qs_kb_t) + SECTOR - 1) & ~(SECTOR - 1))

/* `heads`: where the samples' are, then the samples; from the KB `rest` on (`split` bytes into them) they are not there, */
typedef struct {
    uint32_t magic, crc, cells, fours, heads, rest, split, all;       /* `all` of them, packed */
    uint32_t small_of[3];                                             /* LAYER_CELLS: the small cells of each part */
} head_t;

const uint8_t *cps_gfx;
const uint16_t *cps2_cells, *cps2_fours, *cps2_more;
uint32_t cps2_fours_at, cps2_more_at;
#ifdef LAYER_CELLS
const uint8_t *cps2_small, *cps2_small_how;
uint32_t cps2_small_from[3], cps2_small_at[3];
#endif
static uint8_t *rest;                  /* the packed samples from `split` on */

static uint32_t set_crc(int set) {
    uint32_t c = 0;
    const rom_set_t *s = &cps2_sets[set];
    for (int i = 0; i < s->n_files; i++)
        if (s->files[i].region == R_GFX) c = (c << 5 | c >> 27) ^ s->files[i].crc;
    return c;
}

static bool have(int set) {
    uint32_t room;
    const head_t *h = (const head_t *)machine_flash(&room);
    return h && h->magic == MAGIC && h->crc == set_crc(set) && room >= h->heads + HEADS_BYTES + h->split;
}

static uint32_t pixels(uint32_t in) {      /* a byte for each plane -> 8 nibbles, the first pixel's low */
    uint32_t w = 0;
    for (int p = 0; p < 4; p++) {
        uint32_t v = in >> (8 * p) & 0xff;
        v = (v & 0xf0) >> 4 | (v & 0x0f) << 16;
        v = (v & 0x000c000c) >> 2 | (v & 0x00030003) << 8;
        v = (v & 0x02020202) >> 1 | (v & 0x01010101) << 4;
        w |= v << p;
    }
    return w;
}

static void unshuffle(uint64_t *b, uint32_t n) {
    if (n == 2) return;
    if (n == 0x1000) machine_busy();
    n /= 2;
    unshuffle(b, n), unshuffle(b + n, n);
    for (uint32_t i = 0; i < n / 2; i++) {
        const uint64_t t = b[n / 2 + i];
        b[n / 2 + i] = b[n + i], b[n + i] = t;
    }
}

static struct {
    uint16_t *map;
    struct { uint64_t key; uint32_t is; } *hash;   /* is: 1 + the number of what has it */
    uint8_t *sector;
    qs_kb_t *kb;
    uint32_t n, at, n_of[3], heads, rest, split, packed;
    uint8_t *small, *small_how;                    /* a sector of them, and all their hows */
    uint32_t small_n, small_of[3];
    int last;                                      /* the sample before */
    bool ok;
} P;
enum { P_CELLS, P_FOURS, P_MORE };

/* (out of SRAM: the flash takes nothing else) */
static bool sector_write(uint32_t at, const uint8_t *p) {
    uint8_t s[SECTOR];
    memcpy(s, p, SECTOR);
    return machine_flash_write(at, s);
}

static void emit(const void *from, uint32_t n) {
    const uint8_t *p = from;
    while (n && P.ok) {
        const uint32_t k = SECTOR - P.n < n ? SECTOR - P.n : n;
        memcpy(P.sector + P.n, p, k);
        P.n += k, p += k, n -= k;
        if (P.n == SECTOR) P.ok = sector_write(P.at, P.sector), P.at += SECTOR, P.n = 0;
    }
}

#ifdef LAYER_CELLS
/* a small cell's 96 bytes, as they come: into the place kept for them all */
static void small_emit(const uint8_t *b) {
    const uint32_t at = P.small_n * 96, in = at % SECTOR, k = SECTOR - in < 96 ? SECTOR - in : 96;
    memcpy(P.small + in, b, k);
    if (in + k == SECTOR) P.ok = P.ok && sector_write(SMALL_AT + HOW_BYTES + at - in, P.small), memcpy(P.small, b + k, 96 - k);
}
/* a cell's words as planes (a byte each): one that can be made of the others; how */
static int spare(const uint32_t *w) {
    uint32_t zero = 0, one = ~0u, same[4] = {0}, turned[4] = {0};
    for (int i = 0; i < 32; i++) {
        zero |= w[i], one &= w[i];
        for (int d = 1; d < 4; d++) {
            const uint32_t x = w[i] ^ (w[i] >> 8 * d | w[i] << (32 - 8 * d));
            same[d] |= x, turned[d] |= ~x;
        }
    }
    for (int p = 0; p < 4; p++) {
        if (!(zero >> 8 * p & 0xff)) return p;
        if ((one >> 8 * p & 0xff) == 0xff) return p | 0x20;
        for (int d = 1; d < 4; d++) {
            const int like = (p + d) & 3;
            if (!(same[d] >> 8 * p & 0xff)) return p | like << 2 | 0x10;
            if (!(turned[d] >> 8 * p & 0xff)) return p | like << 2 | 0x30;
        }
    }
    return -1;
}
static uint32_t planes(uint32_t w) {       /* pixels() the other way */
    uint32_t in = 0;
    for (int p = 0; p < 4; p++)
        for (int i = 0; i < 8; i++) in |= (w >> (4 * i + p) & 1) << (8 * p + 7 - i);
    return in;
}
#endif

#ifdef PACKED_CELLS
static tdefl_compressor *deflater;
static uint8_t *deflated;
static uint32_t group_put(const uint8_t *p) {
    uint32_t all = ~0u;
    for (uint32_t i = 0; i < GROUP / 4; i++) all &= ((const uint32_t *)(const void *)p)[i];
    if (all == ~0u) return NONE32;
    size_t in = GROUP, out = 2 * GROUP;
    tdefl_init(deflater, NULL, NULL, 1500);
    if (tdefl_compress(deflater, p, &in, deflated, &out, TDEFL_FINISH) != TDEFL_STATUS_DONE) return P.ok = false, NONE32;
    const uint32_t at = P.at + P.n;
    emit(deflated, (uint32_t)out);
    return at;
}
#endif

/* `words` of pixels: which of those written they are; written, if they are new */
static uint16_t __attribute__((unused)) place(const uint32_t *w, uint32_t words, int part) {
    uint32_t *const n = &P.n_of[part];
    uint64_t h = 1469598103934665603ull;
    uint32_t all = ~0u;
    for (uint32_t i = 0; i < words; i++) all &= w[i], h = (h ^ w[i]) * 1099511628211ull, h ^= h >> 29;
    if (all == ~0u) return NONE;
    uint32_t k = (uint32_t)(h >> 40) & (HASH - 1);
    for (; P.hash[k].is; k = (k + 1) & (HASH - 1))
        if (P.hash[k].key == h) return (uint16_t)(P.hash[k].is - 1);
    if (*n + P.small_of[part] >= HASH - 1) return P.ok = false, NONE;      /* (always a free one, or the search has no end) */
    P.hash[k].key = h;
#ifdef LAYER_CELLS
    uint32_t in[32];
    for (int i = 0; i < 32; i++) in[i] = planes(w[i]);
    const int how = P.small_n < LAYER_CELLS ? spare(in) : -1;
    if (how >= 0) {
        uint8_t b[96], *d = b;
        for (int i = 0; i < 32; i++)
            for (int p = 0; p < 4; p++)
                if (p != (how & 3)) *d++ = (uint8_t)(in[i] >> 8 * p);
        small_emit(b);
        P.small_how[P.small_n++] = (uint8_t)how;
        P.hash[k].is = 0xffff - P.small_of[part]++;
        return (uint16_t)(P.hash[k].is - 1);
    }
#endif
    P.hash[k].is = ++*n;
    emit(w, words * 4);
    return (uint16_t)(*n - 1);
}

static bool begin(const char **why) {
    *why = "Not enough memory";
    memset(&P, 0, sizeof P);
#ifdef PACKED_CELLS
    deflater = machine_alloc(sizeof *deflater), deflated = machine_alloc(2 * GROUP);
    if (!deflater || !deflated) return false;
#endif
    P.map = machine_alloc(MAPS_BYTES), P.hash = machine_alloc(HASH * sizeof *P.hash), P.kb = machine_alloc(HEADS_BYTES), P.sector = machine_alloc(SECTOR);
    if (!P.map || !P.hash || !P.kb || !P.sector) return false;
#ifdef LAYER_CELLS
    P.small = machine_alloc(SECTOR), P.small_how = machine_alloc(HOW_BYTES);
    if (!P.small || !P.small_how) return false;
#endif
    memset(P.hash, 0, HASH * sizeof *P.hash);
    memset(P.kb, 0, HEADS_BYTES);
    memset(P.sector, 0, SECTOR);
    P.at = DATA_AT;
    *why = "The flash could not be written";
    return P.ok = sector_write(0, P.sector);        /* what was there is not whole from here on */
}

static void whole_sector(void) {
    static const uint8_t zero[64];
    while (P.n && P.ok) emit(zero, SECTOR - P.n < sizeof zero ? SECTOR - P.n : (uint32_t)sizeof zero);
}

/* what is written of `from`, `bytes` of it, over sectors kept for it */
static bool table(uint32_t at, const void *from, uint32_t bytes) {
    for (uint32_t o = 0; o < bytes; o += SECTOR) {
        const uint32_t left = bytes - o;
        memset(P.sector, 0, SECTOR);
        memcpy(P.sector, (const uint8_t *)from + o, left < SECTOR ? left : SECTOR);
        if (!sector_write(at + o, P.sector)) return false;
        machine_busy();
    }
    return true;
}

/* the graphics' or the samples' bytes at `at`, out of files whose words are little-endian */
static void turn(uint8_t *data, uint32_t bytes) {
#ifdef SAMPLES_PLAIN
    return (void)data, (void)bytes;
#endif
    for (uint32_t *w = (uint32_t *)(void *)data; bytes; bytes -= 4, w++) *w = (*w & 0xff00ff) << 8 | (*w >> 8 & 0xff00ff);
}

static bool put_in(int set, uint32_t at, uint8_t *data, uint32_t bytes, const char **why) {
    if (!at && !begin(why)) return false;
    *why = "The flash could not be written";
    if (at < TILES_SIZE) {
        if (!(at % WINDOW)) unshuffle((uint64_t *)(void *)data, WINDOW / 8);
        uint32_t *w = (uint32_t *)(void *)data;
        for (uint32_t i = 0; i < bytes / 4; i++) w[i] = pixels(w[i]);
#ifdef PACKED_CELLS
        uint32_t room;
        machine_flash(&room);
        for (uint32_t o = 0; o < bytes && P.ok; o += GROUP) {
            ((uint32_t *)(void *)P.map)[(at + o) / GROUP] = group_put(data + o);
            if (P.at + 4 * GROUP > room) return *why = "The flash is too small for its graphics", false;
            if (!(o & 0x3fff)) machine_busy();
        }
        return P.ok;
#endif
        if (at == CELLS * 128 || at == CELLS * 128 + LAYERS_SIZE) memset(P.hash, 0, HASH * sizeof *P.hash);
        const int part = at < CELLS * 128 ? P_CELLS : at < CELLS * 128 + LAYERS_SIZE ? P_FOURS : P_MORE;
        uint16_t *const map = P.map + (part == P_CELLS ? 0 : part == P_FOURS ? CELLS : CELLS + FOURS);
        const uint32_t from = at - (part == P_CELLS ? 0 : part == P_FOURS ? CELLS * 128 : CELLS * 128 + LAYERS_SIZE), unit = part == P_FOURS ? FOUR : 128;
        for (uint32_t o = 0; o < bytes && P.ok; o += unit) {
            map[(from + o) / unit] = place(w + o / 4, unit / 4, part);
            if (!(o & 0x3fff)) machine_busy();
        }
        for (int i = 0; i < 3; i++)
            if (P.n_of[i] + P.small_of[i] >= HASH - 1) return *why = "Too many graphics", false;
        return P.ok;
    }
    uint32_t room;
    machine_flash(&room);
    if (at == TILES_SIZE) {
        whole_sector();
#ifdef LAYER_CELLS
        const uint32_t end = P.small_n * 96 / SECTOR * SECTOR;       /* the last sector of the small ones, begun */
        if (P.small_n * 96 > end) P.ok = P.ok && sector_write(SMALL_AT + HOW_BYTES + end, P.small);
        P.ok = P.ok && table(SMALL_AT, P.small_how, P.small_n);
#endif
        P.heads = P.at, P.at += HEADS_BYTES, P.rest = KB;
        if (room < P.at) return *why = "The flash is too small for it", false;
    }
    turn(data, bytes);
    static uint8_t pack[1024 + 32] ARC_COLD_BSS;
    for (uint32_t o = 0; o < bytes && P.ok; o += 1024) {
        const uint32_t k = (at - TILES_SIZE + o) / 1024, n = qsound_pack((const int8_t *)data + o, P.last, &P.kb[k], pack);
        P.kb[k].at = P.packed, P.last = (int8_t)data[o + 1023];
        if (P.rest == KB && P.at + P.n + n + SECTOR > room) P.rest = k, P.split = P.packed;
        P.packed += n;
        if (P.rest == KB) emit(pack, n);
        if (!(k & 15)) machine_busy();
    }
    if (at + bytes < TILES_SIZE + SAMPLES_SIZE || !P.ok) return P.ok;
    if (P.rest == KB) P.split = P.packed;
    whole_sector();
    if (!P.ok || !table(P.heads, P.kb, KB * sizeof *P.kb) || !table(MAPS_AT, P.map, MAPS_BYTES)) return false;
    const head_t h = {MAGIC, set_crc(set), P.n_of[P_CELLS], P.n_of[P_FOURS], P.heads, P.rest, P.split, P.packed, {P.small_of[0], P.small_of[1], P.small_of[2]}};
    printf("store: %lu cells, %lu of %lu bytes, %lu more, %lu small; samples %lu KB; %lu KB of flash, %lu KB of memory\n", (unsigned long)h.cells, (unsigned long)h.fours,
           (unsigned long)FOUR, (unsigned long)P.n_of[P_MORE], (unsigned long)P.small_n, (unsigned long)(P.packed >> 10), (unsigned long)(P.at >> 10), (unsigned long)((P.packed - P.split) >> 10));
    return table(0, &h, sizeof h) && have(set);
}

static bool put(int set, uint32_t at, const uint8_t *data, uint32_t bytes, const char **why) {
    const bool ok = put_in(set, at, (uint8_t *)(uintptr_t)data, bytes, why);   /* (the window is the caller's, to be written over) */
    if (!ok || at + bytes >= TILES_SIZE + SAMPLES_SIZE) {
#ifdef PACKED_CELLS
        free(deflater), free(deflated), deflater = NULL, deflated = NULL;
#endif
        free(P.map), free(P.hash), free(P.kb), free(P.sector), free(P.small), free(P.small_how);
        P.small = P.small_how = NULL, P.map = NULL, P.hash = NULL, P.kb = NULL, P.sector = NULL;
    }
    return ok;
}

static const head_t *head(const uint8_t **f) {
    uint32_t room;
    *f = machine_flash(&room);
    return (const head_t *)(const void *)*f;
}
static uint32_t rest_from(int set) {
    (void)set;
    const uint8_t *f;
    return TILES_SIZE + head(&f)->rest * 1024;
}
static bool put_rest(int set, uint32_t at, const uint8_t *data, uint32_t bytes, const char **why) {
    (void)set;
    const uint8_t *f;
    const head_t *h = head(&f);
    const qs_kb_t *kb = (const qs_kb_t *)(const void *)(f + h->heads);
    *why = "Not enough memory";
    if (!bytes) {        /* down to where the window was, or the memory left is in two parts and the program has no place in either */
        uint8_t *const low = rest ? machine_alloc(h->all - h->split) : NULL;
        if (low && low < rest) {
            memcpy(low, rest, h->all - h->split);
            free(rest), rest = low;
        } else free(low);
        return true;
    }
    if (!rest && !(rest = machine_alloc(h->all - h->split))) return false;
    turn((uint8_t *)(uintptr_t)data, bytes);
    static uint8_t pack[1024 + 32] ARC_COLD_BSS;
    for (uint32_t o = 0; o < bytes; o += 1024) {
        const uint32_t k = (at - TILES_SIZE + o) / 1024;
        qs_kb_t made;
        const uint32_t n = qsound_pack((const int8_t *)data + o, QS_BEFORE(kb[k]), &made, pack);
        if (memcmp(made.how, kb[k].how, sizeof made.how)) {
            printf("store: samples' KB %lu (%lu of the first there is no room for %lu): %02x %02x %02x %02x, in the flash %02x %02x %02x %02x at %lx, before %d\n",
                   (unsigned long)k, (unsigned long)(k - h->rest), (unsigned long)h->rest, made.how[0], made.how[1], made.how[2], made.how[3],
                   kb[k].how[0], kb[k].how[1], kb[k].how[2], kb[k].how[3], (unsigned long)kb[k].at, QS_BEFORE(kb[k]));
            return *why = "The samples are not those in the flash", false;
        }
        memcpy(rest + kb[k].at - h->split, pack, n);
    }
    return true;
}

const machine_store_t cps_store = {.region = R_GFX, .window = WINDOW, .have = have, .put = put, .rest = rest_from, .put_rest = put_rest};

bool cps_gfx_init(int set) {
    const uint8_t *f;
    const head_t *h = head(&f);
    if (!have(set)) return machine_error = "Its graphics are not in the flash", false;
    if (h->rest < KB && !rest) return machine_error = "Its samples are not in memory", false;
#ifndef PACKED_CELLS
    cps_gfx = f + DATA_AT;
    cps2_cells = (const uint16_t *)(const void *)(f + MAPS_AT), cps2_fours = cps2_cells + CELLS, cps2_more = cps2_fours + FOURS;
    cps2_fours_at = h->cells * 2, cps2_more_at = cps2_fours_at + h->fours * (FOUR / 64);
#endif
#ifdef LAYER_CELLS
    cps2_small_how = f + SMALL_AT, cps2_small = cps2_small_how + HOW_BYTES;
    for (uint32_t i = 0, n = 0; i < 3; n += h->small_of[i++]) cps2_small_at[i] = n, cps2_small_from[i] = 0xffffu - h->small_of[i];
#endif
    qsound_packed((const qs_kb_t *)(const void *)(f + h->heads), f + h->heads + HEADS_BYTES, h->split, rest);
    return true;
}

#ifdef PACKED_CELLS
/* ---- the cache of groups ---- */

#define SLOTS 1024u
#define KEPT_FOR 3u                /* pictures: the one written down and those not drawn yet */
#define HOT ARC_HOT("cps2_gfx")

static const uint8_t *flash;
static const uint32_t *offsets;
static uint8_t *slots;
static uint16_t *slot_of, *group_of;          /* a group's slot, a slot's group; NONE */
static uint16_t used[SLOTS];                  /* the last picture that has it */
static uint32_t n_slots, hand;
static inflate_t *inf;
static uint32_t *page;
static struct { uint32_t n, us, most, full, frame, frame_most, pic; } cs;

void cps2_cache_sram(void *work) { page = work, inf = (inflate_t *)(void *)(page + GROUP / 4 + 2); }

void cps2_cache_empty(void) {
    memset(slot_of, 0xff, GROUPS * 2), memset(group_of, 0xff, SLOTS * 2), memset(used, 0, sizeof used);
    hand = 0;
}

bool cps2_cache_init(void) {
    const head_t *h = head(&flash);
    (void)h;
    offsets = (const uint32_t *)(const void *)(flash + MAPS_AT);
    if (!slot_of) slot_of = machine_alloc(GROUPS * 2);
    if (!group_of) group_of = machine_alloc(SLOTS * 2);
    if (!slots) {      /* memory of its own if that is more than what the menus' screens are */
        uint32_t lent;
        uint8_t *const screens = machine_lent(&lent);
        lent = lent / GROUP < SLOTS ? lent / GROUP : SLOTS;
        for (n_slots = SLOTS; n_slots > lent && n_slots >= SLOTS / 4 && !(slots = machine_alloc(n_slots * GROUP));) n_slots -= 32;
        if (!slots && lent >= SLOTS / 4) slots = screens, n_slots = lent;
    }
    if (!slot_of || !group_of || !slots) return false;
    cps2_cache_empty();
    cps_gfx = slots;
    printf("cps2: a cache of %u KB\n", (unsigned)(n_slots * GROUP >> 10));
    return true;
}

HOT static uint32_t load(uint32_t g, uint32_t pic) {
    /* one not used for long, or the first that no picture at work has */
    uint32_t s = NONE;
    for (uint32_t k = 0; k < n_slots; k++) {
        const uint32_t h = hand;
        hand = h + 1 < n_slots ? h + 1 : 0;
        const uint16_t age = (uint16_t)(pic - used[h]);
        if (age < KEPT_FOR && group_of[h] != NONE) continue;
        s = h;
        if (age > 60 || k > 48 || group_of[h] == NONE) break;
    }
    if (s == NONE) return cs.full++, NONE;
    const uint32_t t0 = machine_us();
    if (group_of[s] != NONE) slot_of[group_of[s]] = NONE;
    if (!inflate_page(inf, flash + offsets[g], (uint8_t *)page, GROUP)) memset(page, 0xff, GROUP);
    psram_put(slots + s * GROUP, (const uint8_t *)page, GROUP);
    group_of[s] = (uint16_t)g, slot_of[g] = (uint16_t)s;
    const uint32_t us = machine_us() - t0;
    cs.n++, cs.us += us;
    if (us > cs.most) cs.most = us;
    if (cs.pic != pic) cs.pic = pic, cs.frame = 0;
    if (++cs.frame > cs.frame_most) cs.frame_most = cs.frame;
    return s;
}

HOT uint32_t cps2_packed(uint32_t n, uint32_t pic) {
    const uint32_t g = n / (GROUP / 64);
    if (g >= GROUPS) return ~0u;
    uint32_t s = slot_of[g];
    if (s == NONE) {
        if (offsets[g] == NONE32 || (s = load(g, pic)) == NONE) return ~0u;
    }
    used[s] = (uint16_t)pic;
    return s * (GROUP / 64) + n % (GROUP / 64);
}

HOT uint32_t cps2_unpacked(uint32_t n) {
    const uint32_t g = n / (GROUP / 64), s = g < GROUPS ? slot_of[g] : NONE;
    return s == NONE ? ~0u : s * (GROUP / 64) + n % (GROUP / 64);
}

void cps2_cache_stat(void) {
    printf("stat: groups of cells unpacked: %lu, avg %lu us, most %lu us; most in a frame %lu; no room for %lu\n", (unsigned long)cs.n,
           (unsigned long)(cs.n ? cs.us / cs.n : 0), (unsigned long)cs.most, (unsigned long)cs.frame_most, (unsigned long)cs.full);
    memset(&cs, 0, sizeof cs);
}
#endif
