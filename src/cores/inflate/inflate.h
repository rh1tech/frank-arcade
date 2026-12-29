/*
 * frank-arcade — a page's deflate stream, whole and trusted, unpacked fast.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define INF_LIT_BITS 10
#define INF_DIST_BITS 8
typedef struct {
    uint16_t lit[1 << INF_LIT_BITS], dist[1 << INF_DIST_BITS];   /* symbol << 4 | length; 0: a longer code */
    uint16_t lit_count[16], lit_sym[288], dist_count[16], dist_sym[32];
    uint8_t len[320];
} inflate_t;

/* `n` bytes into `to` (3 more may be overwritten); reads up to 8 bytes past the stream */
bool inflate_page(inflate_t *t, const uint8_t *from, uint8_t *to, uint32_t n);
