/*
 * frank-arcade — the CPS graphics ROMs, which are more than memory takes: put
 * into the flash once, their planes made into pixels.
 *
 * In flash: a header (its sector written last, so a copy cut short is none),
 * the map of what is blank, the pixels.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>

#include "cps.h"

#define SECTOR 4096u
#define MAGIC 0x31535043u          /* "CPS1" */
#define WINDOW 0x200000u
#define BLANK_AT SECTOR
#define BLANK_BYTES (cps_gfx_size / 64 / 8)
#define DATA_AT (BLANK_AT + ((BLANK_BYTES + SECTOR - 1) & ~(SECTOR - 1)))

typedef struct { uint32_t magic, crc, bytes; } head_t;

const uint8_t *cps_gfx;
uint32_t *cps_blank;

static uint32_t set_crc(int set) {
    uint32_t c = 0;
    const rom_set_t *s = &machine.sets[set];
    for (int i = 0; i < s->n_files; i++)
        if (s->files[i].region == cps_store.region) c = (c << 5 | c >> 27) ^ s->files[i].crc;
    return c;
}

static bool have(int set) {
    uint32_t room;
    const head_t *h = (const head_t *)machine_flash(&room);
    return h && room >= DATA_AT + cps_gfx_size && h->magic == MAGIC && h->crc == set_crc(set) && h->bytes == cps_gfx_size;
}

/* a row's 8 pixels: a byte for each plane, the first pixel in its top bit */
static uint32_t pixels(const uint8_t *s) {
    uint32_t w = 0;
    for (int p = 0; p < 4; p++) {
        uint32_t v = s[p];                        /* each bit to its nibble, the top one to the first */
        v = (v & 0xf0) >> 4 | (v & 0x0f) << 16;
        v = (v & 0x000c000c) >> 2 | (v & 0x00030003) << 8;
        v = (v & 0x02020202) >> 1 | (v & 0x01010101) << 4;
        w |= v << p;
    }
    return w;
}

static uint32_t *buf;              /* SRAM: the flash takes nothing else */
static uint32_t *map;

static bool sector_out(uint32_t at) { return machine_flash_write(at, (const uint8_t *)buf); }

static bool put_in(int set, uint32_t at, const uint8_t *data, uint32_t bytes, const char **why) {
    uint32_t room;
    machine_flash(&room);
    if (room < DATA_AT + cps_gfx_size) return *why = "The flash is too small for its graphics", false;
    *why = "The flash could not be written";
    if (!at) {
        if (!map) map = machine_alloc(BLANK_BYTES);
        if (!buf) buf = malloc(SECTOR);
        if (!map || !buf) return *why = "Not enough memory", false;
        memset(map, 0, BLANK_BYTES);
        memset(buf, 0, SECTOR);
        if (!machine_flash_write(0, (const uint8_t *)buf)) return false;
    }
    for (uint32_t o = 0; o < bytes; o += SECTOR) {
        for (uint32_t i = 0; i < SECTOR / 4; i++) buf[i] = pixels(data + o + i * 4);
        for (uint32_t i = 0; i < SECTOR / 64; i++) {
            uint32_t all = ~0u;
            for (int k = 0; k < 16; k++) all &= buf[i * 16 + k];
            const uint32_t u = (at + o) / 64 + i;
            if (all == ~0u) map[u >> 5] |= 1u << (u & 31);
        }
        if (!sector_out(DATA_AT + at + o)) return false;
        machine_busy();
    }
    if (at + bytes < cps_gfx_size) return true;
    for (uint32_t o = 0; o < BLANK_BYTES; o += SECTOR) {
        const uint32_t left = BLANK_BYTES - o;
        memset(buf, 0, SECTOR);
        memcpy(buf, (const uint8_t *)map + o, left < SECTOR ? left : SECTOR);
        if (!sector_out(BLANK_AT + o)) return false;
    }
    memset(buf, 0, SECTOR);
    *(head_t *)buf = (head_t){MAGIC, set_crc(set), cps_gfx_size};
    return sector_out(0) && have(set);
}

static bool put(int set, uint32_t at, const uint8_t *data, uint32_t bytes, const char **why) {
    const bool ok = put_in(set, at, data, bytes, why);
    if (!ok || at + bytes >= cps_gfx_size) free(map), free(buf), map = NULL, buf = NULL;
    return ok;
}

const machine_store_t cps_store = {.region = 0, .window = WINDOW, .have = have, .put = put};

bool cps_gfx_init(int set) {
    uint32_t room;
    const uint8_t *f = machine_flash(&room);
    if (!have(set)) return machine_error = "Its graphics are not in the flash", false;
    cps_gfx = f + DATA_AT;
    if (!cps_blank) cps_blank = machine_alloc(BLANK_BYTES);
    if (!cps_blank) return machine_error = "Not enough memory", false;
    memcpy(cps_blank, f + BLANK_AT, BLANK_BYTES);
    return true;
}
