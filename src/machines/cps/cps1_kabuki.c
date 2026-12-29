/*
 * frank-arcade — "Kabuki", the Z80 of the last CPS-1 games: its program is
 * encrypted, what it runs another way than what it reads.
 *
 * Each byte: pairs of neighbouring bits swapped (or not, as the address says),
 * turned left, again, a key XORed, and once more.
 *
 * After MAME's kabuki.cpp (Nicola Salmoria and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

/* the pair k of `v` swapped where `select` has the bit that the key's digit k (or 3 - k) names */
static unsigned pairs(unsigned v, unsigned key, bool turned, unsigned select) {
    for (unsigned k = 0; k < 4; k++)
        if (select >> (key >> 4 * (turned ? 3 - k : k) & 7) & 1)
            v = (v & ~(3u << 2 * k)) | (v >> 2 * k & 1) << (2 * k + 1) | (v >> (2 * k + 1) & 1) << 2 * k;
    return v;
}
static unsigned left(unsigned v) { return (v << 1 | v >> 7) & 0xff; }

static uint8_t byte(unsigned v, unsigned select, uint32_t key1, uint32_t key2, unsigned flip) {
    v = left(pairs(v, key1 & 0xffff, false, select & 0xff));
    v = left(pairs(v, key1 >> 16, true, select & 0xff) ^ flip);
    v = left(pairs(v, key2 & 0xffff, true, select >> 8));
    return (uint8_t)pairs(v, key2 >> 16, false, select >> 8);
}

void cps1_kabuki(uint8_t *rom, uint8_t *op) {
    static const struct { uint32_t key1, key2; uint16_t at; uint8_t flip; } k = {KABUKI_KEYS};
    for (unsigned a = 0; a < 0x8000; a++) {
        const unsigned v = rom[a];
        op[a] = byte(v, (a + k.at) & 0xffff, k.key1, k.key2, k.flip);
        rom[a] = byte(v, ((a ^ 0x1fc0) + k.at + 1) & 0xffff, k.key1, k.key2, k.flip);
    }
}
