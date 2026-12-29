/*
 * frank-arcade — save states and the cabinet's memory (states.h).
 *
 * /arcade/saves/<set>.s<N>: "ARS1", the picture (THUMB_W x THUMB_H of the
 * shot's 64 colours), the state's size, the state.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "states.h"

#include <stdio.h>
#include <string.h>

#include "app/settings.h"
#include "ff.h"
#include "frank/platform.h"
#include "machines/machine.h"
#include "ui/ingame.h"

#define MAGIC 0x31535241u   /* "ARS1" */
#define SAVES ARC_DIR "/saves"
#define NVRAM ARC_DIR "/nvram"
#define PIECE 0x8000u

static char set_name[24];
static uint8_t *now;          /* PSRAM: the state taken, or one read from the card over it */
static size_t now_n, from_n;
static uint8_t *thumb_now;
static machine_block_t blk[16];   /* the state: `now`, or the machine's own memory */
static int n_blk;
static uint32_t blk_magic;
static bool broken;

void states_begin(const char *set) { snprintf(set_name, sizeof set_name, "%s", set); }

static void slot_path(int slot, char *p, size_t n) { snprintf(p, n, SAVES "/%s.s%d", set_name, slot + 1); }

/* in pieces, the watchdog fed between them */
static bool put(FIL *f, const void *p, size_t n) {
    for (size_t at = 0; at < n; at += PIECE) {
        const UINT k = (UINT)(n - at < PIECE ? n - at : PIECE);
        UINT bw = 0;
        if (f_write(f, (const uint8_t *)p + at, k, &bw) != FR_OK || bw != k) return false;
        frank_watchdog_feed();
    }
    return true;
}
static bool get(FIL *f, void *p, size_t n) {
    for (size_t at = 0; at < n; at += PIECE) {
        const UINT k = (UINT)(n - at < PIECE ? n - at : PIECE);
        UINT br = 0;
        if (f_read(f, (uint8_t *)p + at, k, &br) != FR_OK || br != k) return false;
        frank_watchdog_feed();
    }
    return true;
}

bool states_take(const uint8_t *shot) {
    from_n = 0;
    now_n = 0;
    if (!thumb_now) thumb_now = frank_psram_malloc(THUMB_W * THUMB_H);
    if (machine.pause) {     /* (always: the machine gives its SRAM up here) */
        n_blk = machine.pause(blk, &blk_magic);
        for (int i = 0; i < n_blk; i++) now_n += blk[i].n;
    } else {
        if (!machine.save) return false;
        if (!now) now = frank_psram_malloc(machine.state_max);
        if (!now) return false;
        blk[0].p = now, n_blk = 1;
        now_n = machine.save(now, machine.state_max);
        blk[0].n = (uint32_t)now_n;
        blk_magic = MAGIC;
    }
    if (!thumb_now) now_n = 0;
    else ingame_make_thumb(shot, thumb_now);
    return now_n > 0;
}

bool states_thumb(int slot, uint8_t *thumb) {
    char p[64];
    FIL f;
    uint32_t magic = 0;
    slot_path(slot, p, sizeof p);
    if (f_open(&f, p, FA_READ) != FR_OK) return false;
    const bool ok = get(&f, &magic, 4) && magic == MAGIC && get(&f, thumb, THUMB_W * THUMB_H);
    f_close(&f);
    return ok;
}

bool states_save(int slot) {
    if (!now_n) return false;
    char p[64];
    FIL f;
    const uint32_t magic = MAGIC, head[2] = {blk_magic, (uint32_t)now_n};
    f_mkdir(ARC_DIR);
    f_mkdir(SAVES);
    slot_path(slot, p, sizeof p);
    if (f_open(&f, p, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return false;
    bool ok = put(&f, &magic, 4) && put(&f, thumb_now, THUMB_W * THUMB_H) && put(&f, head, 8);
    for (int i = 0; ok && i < n_blk; i++) ok = put(&f, blk[i].p, blk[i].n);
    ok = f_close(&f) == FR_OK && ok;
    if (!ok) f_unlink(p);   /* (half a file is no state) */
    printf("save: %s, %lu bytes: %s\n", p, (unsigned long)now_n, ok ? "ok" : "FAILED");
    return ok;
}

/* over the state of now: the buffer's, or the machine's own */
bool states_load(int slot) {
    if (!now_n) return false;
    char p[64];
    FIL f;
    uint32_t magic = 0, head[2] = {0};
    slot_path(slot, p, sizeof p);
    if (f_open(&f, p, FA_READ) != FR_OK) return false;
    const uint32_t at = 4 + THUMB_W * THUMB_H + 8;
    bool ok = get(&f, &magic, 4) && magic == MAGIC && f_lseek(&f, at - 8) == FR_OK && get(&f, head, 8) &&
              head[0] == blk_magic && head[1] == now_n && f_size(&f) == at + now_n;
    if (ok) {
        for (int i = 0; ok && i < n_blk; i++) ok = get(&f, blk[i].p, blk[i].n);
        broken = !ok;
        if (broken) now_n = 0;   /* the card failed half way: the machine starts again */
        else from_n = now_n;
    }
    f_close(&f);
    printf("load: %s, %lu bytes: %s\n", p, (unsigned long)head[1], ok ? "ok" : "FAILED");
    return ok;
}

bool states_give(void) {
    const size_t n = from_n;
    const bool bad = broken;
    from_n = 0, broken = false;
    if (machine.wake) {
        machine.wake(n > 0);
        if (bad) machine.reset();
        return n > 0;
    }
    if (!n) return false;
    const bool ok = machine.load(now, n);
    if (!ok) printf("load: the machine refused it\n");
    return ok;
}

/* ---- the cabinet's memory ---- */

static uint32_t nv_sum;

static uint32_t sum(void) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < machine.nvram_size; i++) h = (h ^ machine.nvram[i]) * 16777619u;
    return h;
}

void nvram_load(void) {
    if (!machine.nvram) return;
    char p[64];
    FIL f;
    snprintf(p, sizeof p, NVRAM "/%s.nv", set_name);
    if (f_open(&f, p, FA_READ) == FR_OK) {
        if (f_size(&f) == machine.nvram_size) get(&f, machine.nvram, machine.nvram_size);
        f_close(&f);
    }
    nv_sum = sum();
}

void nvram_save(void) {
    if (!machine.nvram || !set_name[0]) return;
    const uint32_t s = sum();
    if (s == nv_sum) return;
    char p[64];
    FIL f;
    f_mkdir(ARC_DIR);
    f_mkdir(NVRAM);
    snprintf(p, sizeof p, NVRAM "/%s.nv", set_name);
    if (f_open(&f, p, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK) return;
    const bool ok = put(&f, machine.nvram, machine.nvram_size);
    if (f_close(&f) == FR_OK && ok) nv_sum = s;
}
