/*
 * frank-arcade — the flash after the firmware (flash_store.h), after
 * frank-neogeo's cart_write: 64 KB blocks erased as the writing comes to them.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "flash_store.h"

#include <stdio.h>
#include <string.h>

#include "frank/flash.h"
#include "frank/platform.h"
#include "hardware/xip_cache.h"
#include "machines/machine.h"
#include "pico/stdlib.h"
#include "video.h"

#define BLK 0x10000u

static frank_flash_mode_t mode = FRANK_FLASH_CORE1_LOCKOUT;
static uint32_t erased;       /* up to here, from the store's start */

/* at one place whatever the image's size (another build's keeps the store), while the image leaves it free */
#ifndef ARC_STORE_AT
#define ARC_STORE_AT 0xC0000u
#endif
#define BASE ARC_STORE_AT
static uint32_t base(void) {
    const uint32_t b = (frank_flash_free_offset() + BLK - 1) & ~(BLK - 1);
    return b > BASE ? b : BASE;
}

/* the last sector is the stamp's, the same for every machine's firmware */
static uint32_t stamp_at(void) { return ((frank_flash_free_offset() + frank_flash_free_size()) & ~4095u) - 4096; }

const uint8_t *machine_flash(uint32_t *room) {
    const uint32_t end = frank_flash_free_size() ? stamp_at() : 0;
    *room = end > base() ? end - base() : 0;
    return *room ? (const uint8_t *)(XIP_BASE + base()) : NULL;
}

/* A machine finds its store by the header at its start, but another machine's firmware may have its own begin further on:
 * the header stays and what it speaks of is gone. So some words of every sector are summed, too */
typedef struct { uint32_t magic, at, sum; } stamp_t;
#define STAMP 0x53435241u          /* "ARCS" */

static uint32_t sum(void) {
    uint32_t room, s = 2166136261u;
    const uint32_t *f = (const uint32_t *)(const void *)machine_flash(&room);
    for (uint32_t i = 0; i < room / 4; i += 256) s = (s ^ f[i]) * 16777619u;
    return s;
}

bool flash_store_whole(void) {
    uint32_t room;
    if (!machine_flash(&room)) return false;
    const stamp_t *t = (const stamp_t *)(XIP_BASE + stamp_at());
    return t->magic == STAMP && t->at == base() && t->sum == sum();
}

bool flash_store_stamp(void) {
    uint32_t s[1024];
    memset(s, 0xff, sizeof s);
    s[0] = STAMP, s[1] = base(), s[2] = sum();
    flash_store_begin(false);
    const frank_flash_result_t r = frank_flash_write_sector(stamp_at(), s, mode);
    flash_store_end();
    return (r == FRANK_FLASH_OK || r == FRANK_FLASH_UNCHANGED) && flash_store_whole();
}

static bool ok(frank_flash_result_t e) {
    if (e == FRANK_FLASH_OK || e == FRANK_FLASH_UNCHANGED) return true;
    printf("flash: %s\n", frank_flash_result_text(e));
    return false;
}

bool machine_flash_write(uint32_t at, const uint8_t *s) {
    uint32_t room;
    machine_flash(&room);
    if (at + 4096 > room) return false;
    frank_watchdog_feed();
    if (at < erased) {      /* the header and the index, written over */
        const bool r = ok(frank_flash_write_sector(base() + at, s, mode));
        return r;
    }
    while (at >= erased) {
        const uint32_t n = room - erased < BLK ? room - erased : BLK;
        if (!ok(frank_flash_erase(base() + erased, n, mode))) return false;
        erased += n;
    }
    return ok(frank_flash_program(base() + at, s, 4096, mode));
}

void flash_store_begin(bool first) {
    if (first) erased = 0;
    mode = video_core1_park(true) ? FRANK_FLASH_CORE1_IDLE : FRANK_FLASH_CORE1_LOCKOUT;
}

void flash_store_end(void) {
    video_core1_park(false);
    uint32_t room;
    machine_flash(&room);
    xip_cache_invalidate_range(base(), room + 4096);
}
