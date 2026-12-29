/*
 * frank-arcade — the Wolf Unit's graphics ROM (24 MB, 20 of them used), more
 * than the board's memories hold: kept in flash as 4 KB pages, each deflated,
 * and unpacked into a cache of pages in PSRAM when a picture needs them.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "cores/inflate/inflate.h"
#include "wolf.h"

#define PG_SHIFT 12
#define PG_SIZE (1u << PG_SHIFT)
#define PG_COUNT (GFX_SIZE >> PG_SHIFT)
#define PG_NONE 0xffffu
#define GFX_WINDOW 0x400000u    /* what the installer puts at once: four chips' */

extern const machine_store_t wolf_store;

/* the cache: `tab`, PG_COUNT entries of SRAM (a page's slot); `work`: STORE_WORK */
bool store_begin(uint16_t *tab, void *work);
#define STORE_WORK (sizeof(inflate_t) + 4096 + 8)   /* its tables, a page, what may be written past that */
/* the page's bytes, unpacked now if they are not in (core 0) */
const uint8_t *store_page(uint32_t page);
/* pages first..last kept until store_free(log), and unpacked by store_ready(log): the game
 * shows a picture a frame after it drew it, which leaves the idle time of two (core 0) */
void store_keep(uint32_t first, uint32_t last, unsigned log);
void store_free(unsigned log);
void store_ready(unsigned log);
bool store_idle(void);          /* one of those that wait; false: none does */

/* every page out (what `tab` held is lost); no log needs one */
void store_drop(void);

/* a page that is in (either core) */
extern uint16_t *store_tab;
extern uint8_t *store_mem;
static inline const uint8_t *store_ptr(uint32_t page) {
    const uint32_t s = store_tab[page];
    return s == PG_NONE ? store_mem : store_mem + (s << PG_SHIFT);
}

typedef struct { uint32_t loads, us, most_us, full; } store_stat_t;
extern store_stat_t store_stat;
