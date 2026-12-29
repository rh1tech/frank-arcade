/*
 * frank-arcade — the graphics ROM's pages (store.h).
 *
 * In flash: a header (its sector written last, so a copy cut short is none),
 * the index (a page's offset, or FILL | byte), the pages.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "store.h"

#include <stdio.h>
#include <string.h>

#include "miniz.h"
#include "sound.h"
#include "platform/stream.h"

#define SECTOR 4096u
#define MAGIC 0x31475041u          /* "APG1" */
#define FILL 0x80000000u
#define INDEX_AT SECTOR
#define DATA_AT (INDEX_AT + ((PG_COUNT * 4u + SECTOR - 1) & ~(SECTOR - 1)))

typedef struct { uint32_t magic, crc, pages, bytes; } head_t;

uint16_t *store_tab;
uint8_t *store_mem;
store_stat_t store_stat;

/* ---- into flash ---- */

/* what the set's graphics are: their files' checksums */
static uint32_t set_crc(int set) {
    uint32_t c = 0;
    const rom_set_t *s = &wolf_sets[set];
    for (int i = 0; i < s->n_files; i++)
        if (s->files[i].region == R_GFX) c = (c << 5 | c >> 27) ^ s->files[i].crc;
    return c;
}

static bool have(int set) {
    uint32_t room;
    const uint8_t *f = machine_flash(&room);
    const head_t *h = (const head_t *)f;
    return f && room > DATA_AT && h->magic == MAGIC && h->crc == set_crc(set) && h->pages == PG_COUNT;
}

static struct {
    tdefl_compressor *d;
    uint32_t *index;
    uint8_t *sector, *out;
    uint32_t n, at;               /* bytes in `sector`, its place */
    bool ok;
} P;

static void emit(const uint8_t *p, uint32_t n) {
    while (n && P.ok) {
        const uint32_t k = SECTOR - P.n < n ? SECTOR - P.n : n;
        memcpy(P.sector + P.n, p, k);
        P.n += k, p += k, n -= k;
        if (P.n == SECTOR) P.ok = machine_flash_write(P.at, P.sector), P.at += SECTOR, P.n = 0;
    }
}

static void put_free(void) {
    free(P.d), free(P.index), free(P.out);
    P.d = NULL, P.index = NULL, P.out = NULL;
}

static bool put_in(int set, uint32_t at, const uint8_t *data, uint32_t bytes, const char **why) {
    uint32_t room;
    machine_flash(&room);
    *why = "The flash could not be written";
    if (!at) {
        P.d = machine_alloc(sizeof *P.d);
        P.index = machine_alloc(PG_COUNT * 4);
        P.out = machine_alloc(2 * PG_SIZE);
        P.sector = (uint8_t *)SND_SRAM;    /* SRAM: the flash takes nothing else (the sound board is not running yet) */
        _Static_assert(sizeof SND_SRAM >= SECTOR, "");
        P.n = 0, P.at = DATA_AT, P.ok = true;
        if (!P.d || !P.index || !P.out) return *why = "Not enough memory", false;
        memset(P.sector, 0, SECTOR);
        if (!machine_flash_write(0, P.sector)) return false;   /* what was there is not whole from here on */
    }
    for (uint32_t o = 0; o < bytes && P.ok; o += PG_SIZE) {
        const uint8_t *p = data + o;
        uint32_t *ix = &P.index[(at + o) >> PG_SHIFT];
        if (!memcmp(p, p + 1, PG_SIZE - 1)) {
            *ix = FILL | p[0];
            continue;
        }
        size_t in = PG_SIZE, out = 2 * PG_SIZE;
        tdefl_init(P.d, NULL, NULL, 1500);
        if (tdefl_compress(P.d, p, &in, P.out, &out, TDEFL_FINISH) != TDEFL_STATUS_DONE) return false;
        *ix = P.at + P.n;
        if (*ix + out + SECTOR > room) return *why = "The flash is too small for its graphics", false;
        emit(P.out, (uint32_t)out);
        machine_busy();
    }
    if (at + bytes < GFX_SIZE || !P.ok) return P.ok;
    const uint32_t end = P.at + P.n;
    while (P.n) emit((const uint8_t[1]){0}, 1);
    for (uint32_t i = 0; i < DATA_AT - INDEX_AT; i += SECTOR) {
        memset(P.sector, 0, SECTOR);
        const uint32_t left = PG_COUNT * 4 - i;
        memcpy(P.sector, (uint8_t *)P.index + i, left < SECTOR ? left : SECTOR);
        if (!machine_flash_write(INDEX_AT + i, P.sector)) return false;
    }
    memset(P.sector, 0, SECTOR);
    *(head_t *)P.sector = (head_t){MAGIC, set_crc(set), PG_COUNT, end};
    const bool ok = machine_flash_write(0, P.sector);
    printf("store: %lu KB of graphics as %lu KB, of %lu\n", (unsigned long)(GFX_SIZE >> 10),
           (unsigned long)(end >> 10), (unsigned long)(room >> 10));
    return ok && have(set);
}

static bool put(int set, uint32_t at, const uint8_t *data, uint32_t bytes, const char **why) {
    const bool ok = put_in(set, at, data, bytes, why);
    if (!ok || at + bytes >= GFX_SIZE) put_free();
    return ok;
}

const machine_store_t wolf_store = {.region = R_GFX, .window = GFX_WINDOW, .have = have, .put = put};

/* ---- the cache ---- */

#ifndef SLOTS_MAX
#define SLOTS_MAX 256
#endif
static const uint8_t *flash;
static uint16_t owner[SLOTS_MAX] ARC_COLD_BSS;
static uint8_t held[SLOTS_MAX];         /* a bit for each log that needs it; TODO: given to its page, not unpacked yet */
#define TODO 0x80u
static unsigned n_todo;
static uint16_t used[SLOTS_MAX], clock_n;
static unsigned slots, hand;
static inflate_t *inf;
static uint8_t *page_buf;

bool store_begin(uint16_t *tab, void *work) {
    uint32_t room;
    inf = work, page_buf = (uint8_t *)(inf + 1);
    flash = machine_flash(&room);
    store_tab = tab;
    store_drop();
    memset(used, 0, sizeof used);
    hand = 0, clock_n = 1;
    if (!store_mem) {
        for (slots = SLOTS_MAX; slots >= 128 && !(store_mem = machine_alloc(slots * PG_SIZE)); slots -= 8) {}
        if (!store_mem) return false;
        printf("store: a cache of %u pages\n", slots);
    }
    memset(page_buf, 0, PG_SIZE);
    psram_put(store_mem, page_buf, PG_SIZE);
    return true;
}

static void ARC_HOT("store") unpack(uint32_t page, uint8_t *to) {
    const uint32_t ix = ((const uint32_t *)(flash + INDEX_AT))[page];
    if (ix & FILL) {
        memset(page_buf, (int)(ix & 0xff), PG_SIZE);
    } else if (!inflate_page(inf, flash + ix, page_buf, PG_SIZE)) memset(page_buf, 0, PG_SIZE);
    psram_put(to, page_buf, PG_SIZE);   /* (the drawing reads it past the cache) */
}

static void ARC_HOT("store") finish(uint32_t s) {
    const uint32_t t0 = machine_us();
    held[s] &= (uint8_t)~TODO, n_todo--;
    unpack(owner[s], store_mem + (s << PG_SHIFT));
    machine_barrier();
    const uint32_t us = machine_us() - t0;
    store_stat.loads++, store_stat.us += us;
    if (us > store_stat.most_us) store_stat.most_us = us;
}

/* the page's slot, given to it now if it has none; PG_NONE: no room */
static uint32_t ARC_HOT("store") slot(uint32_t page) {
    uint32_t s = store_tab[page];
    if (s != PG_NONE) {
        used[s] = clock_n;
        return s;
    }
    /* the page used longest ago that no log needs */
    uint32_t best = PG_NONE, age = 0;
    for (unsigned k = 0; k < slots; k++) {
        if (held[k] & ~TODO) continue;
        const uint16_t a = (uint16_t)(clock_n - used[k]);
        if (best == PG_NONE || a > age) best = k, age = a;
    }
    if (best == PG_NONE) {      /* more than the cache holds in the pictures at work */
        store_stat.full++;
        return PG_NONE;
    }
    s = best;
    if (owner[s] != PG_NONE) store_tab[owner[s]] = PG_NONE;
    if (!(held[s] & TODO)) held[s] |= TODO, n_todo++;
    owner[s] = (uint16_t)page;
    used[s] = clock_n;
    store_tab[page] = (uint16_t)s;
    return s;
}

const uint8_t *ARC_HOT("store") store_page(uint32_t page) {
    const uint32_t s = slot(page);
    if (s == PG_NONE) return store_mem;
    if (held[s] & TODO) finish(s);
    return store_mem + (s << PG_SHIFT);
}

void ARC_HOT("store") store_ready(unsigned log) {
    for (unsigned k = 0; n_todo && k < slots; k++)
        if (held[k] & TODO && held[k] & 1u << log) finish(k);
}

bool ARC_HOT("store") store_idle(void) {
    static unsigned at;
    if (!n_todo) return false;
    while (!(held[at] & TODO)) at = at + 1 < slots ? at + 1 : 0;
    finish(at);
    return true;
}

void ARC_HOT("store") store_keep(uint32_t first, uint32_t last, unsigned log) {
    if (last >= PG_COUNT) last = PG_COUNT - 1;
    for (uint32_t p = first; p <= last; p++) {
        const uint32_t s = slot(p);
        if (s != PG_NONE) held[s] |= (uint8_t)(1u << log);
    }
}

void ARC_HOT("store") store_free(unsigned log) {
    clock_n++;
    for (unsigned k = 0; k < slots; k++) held[k] &= (uint8_t)~(1u << log);
}

void store_drop(void) {
    memset(store_tab, 0xff, PG_COUNT * 2);
    memset(owner, 0xff, sizeof owner);
    memset(held, 0, sizeof held);
    n_todo = 0;
}
