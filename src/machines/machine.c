/*
 * frank-arcade — save states as lists of memory blocks (machine.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "machine.h"

#include <string.h>

const char *machine_error;
uint8_t machine_fast[MACHINE_FAST] __attribute__((aligned(8)));

static uint32_t total(const machine_block_t *b, int n) {
    uint32_t t = 8;
    for (int i = 0; i < n; i++) t += b[i].n;
    return t;
}

size_t machine_blocks_save(uint32_t magic, const machine_block_t *b, int n, uint8_t *to, size_t max) {
    const uint32_t t = total(b, n), head[2] = {magic, t};
    if (t > max) return 0;
    memcpy(to, head, 8);
    to += 8;
    for (int i = 0; i < n; to += b[i].n, i++) memcpy(to, b[i].p, b[i].n);
    return t;
}

bool machine_blocks_load(uint32_t magic, const machine_block_t *b, int n, const uint8_t *from, size_t size) {
    uint32_t head[2];
    if (size < 8) return false;
    memcpy(head, from, 8);
    if (head[0] != magic || head[1] != total(b, n) || head[1] > size) return false;
    from += 8;
    for (int i = 0; i < n; from += b[i].n, i++) memcpy(b[i].p, from, b[i].n);
    return true;
}
