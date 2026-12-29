/*
 * frank-arcade — PSRAM into SRAM in the background, through the XIP's stream
 * FIFO: long bursts past the cache, and the only DMA from it the HDMI bears
 * (frank-sdk gotcha dma-and-psram-during-video). One user: core 1's drawing.
 * What is read must not sit unwritten in the cache.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifdef PICO_ON_DEVICE
#include "hardware/dma.h"
#include "hardware/structs/xip_ctrl.h"
#include "hardware/xip_cache.h"

typedef struct { int ch; uint32_t cfg; uint32_t from, words; } stream_t;   /* from, words: a second piece still to be asked for */

static inline void stream_init(stream_t *s) {
    if (s->cfg) return;
    s->ch = dma_claim_unused_channel(true);
    dma_channel_config c = dma_channel_get_default_config((uint)s->ch);
    channel_config_set_read_increment(&c, false);
    channel_config_set_write_increment(&c, true);
    channel_config_set_dreq(&c, DREQ_XIP_STREAM);
    s->cfg = channel_config_get_ctrl_value(&c);
    s->words = 0;
}
static inline __attribute__((always_inline)) void stream_piece(const void *from, uint32_t words) {
    xip_ctrl_hw->stream_addr = (uint32_t)(uintptr_t)from;
    xip_ctrl_hw->stream_ctr = words;
}
/* n1 words at a and then n2 (0: none) at b, to `to` */
static inline __attribute__((always_inline)) void stream_start(stream_t *s, uint32_t *to, const void *a, uint32_t n1, const void *b, uint32_t n2) {
    dma_channel_hw_t *const h = &dma_hw->ch[s->ch];
    h->read_addr = XIP_AUX_BASE;
    h->write_addr = (uint32_t)(uintptr_t)to;
    h->transfer_count = n1 + n2;
    h->ctrl_trig = s->cfg;
    stream_piece(a, n1);
    s->from = (uint32_t)(uintptr_t)b, s->words = n2;
}
static inline __attribute__((always_inline)) void stream_poll(stream_t *s) {
    if (s->words && (dma_hw->ch[s->ch].transfer_count & DMA_CH0_TRANS_COUNT_COUNT_BITS) <= s->words) {
        stream_piece((const void *)(uintptr_t)s->from, s->words);
        s->words = 0;
    }
}
static inline __attribute__((always_inline)) void stream_wait(stream_t *s) {
    while (dma_hw->ch[s->ch].ctrl_trig & DMA_CH0_CTRL_TRIG_BUSY_BITS) stream_poll(s);
    __asm__ volatile("dmb");
}

/* `n` bytes (8-aligned, both) into PSRAM past the cache, whose old lines of it go */
static inline __attribute__((always_inline)) void psram_put(uint8_t *to, const uint8_t *from, uint32_t n) {
    volatile uint32_t *d = (volatile uint32_t *)(void *)(to - XIP_BASE + XIP_NOCACHE_NOALLOC_BASE);
    const uint32_t *s = (const uint32_t *)(const void *)from;
    volatile uint8_t *const m = (volatile uint8_t *)(XIP_MAINTENANCE_BASE + ((uintptr_t)to - XIP_BASE) + 0x2u);   /* invalidate, by address */
    for (uint32_t i = 0; i < n; i += 8) m[i] = 0;
    __asm__ volatile("dmb");
    for (uint32_t i = 0; i < n / 4; i += 4) d[i] = s[i], d[i + 1] = s[i + 1], d[i + 2] = s[i + 2], d[i + 3] = s[i + 3];
    __asm__ volatile("dmb");
    for (uint32_t i = 0; i < n; i += 8) m[i] = 0;   /* (what the other core read of it meanwhile) */
}
#else
typedef struct { int ch; } stream_t;
static inline void stream_init(stream_t *s) { (void)s; }
static inline void stream_start(stream_t *s, uint32_t *to, const void *a, uint32_t n1, const void *b, uint32_t n2) {
    (void)s;
    memcpy(to, a, n1 * 4);
    if (n2) memcpy(to + n1, b, n2 * 4);
}
static inline void stream_poll(stream_t *s) { (void)s; }
static inline void stream_wait(stream_t *s) { (void)s; }
static inline void psram_put(uint8_t *to, const uint8_t *from, uint32_t n) { memcpy(to, from, n); }
#endif
