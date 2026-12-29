/*
 * frank-arcade — a page's deflate stream (inflate.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "inflate.h"

#include <string.h>

#include "machines/machine.h"

#define HOT ARC_HOT("inflate")

static inline uint32_t rev32(uint32_t v) {
#ifdef __arm__
    __asm__("rbit %0, %1" : "=r"(v) : "r"(v));
    return v;
#else
    v = (v >> 1 & 0x55555555u) | (v & 0x55555555u) << 1;
    v = (v >> 2 & 0x33333333u) | (v & 0x33333333u) << 2;
    v = (v >> 4 & 0x0f0f0f0fu) | (v & 0x0f0f0f0fu) << 4;
    return __builtin_bswap32(v);
#endif
}
static inline uint32_t ld32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

/* the codes of `n` symbols: `tab` by their first `bits` bits, count/sym for the longer ones */
static void HOT table(const uint8_t *len, uint32_t n, uint16_t *tab, uint32_t bits, uint16_t *count, uint16_t *sym) {
    uint16_t at[16], code[16];
    memset(count, 0, 32);
    for (uint32_t i = 0; i < n; i++) count[len[i]]++;
    count[0] = 0;
    uint32_t c = 0, o = 0;
    for (uint32_t l = 1; l < 16; l++) {
        c = (c + count[l - 1]) << 1;
        code[l] = (uint16_t)c;
        at[l] = (uint16_t)o, o += count[l];
    }
    memset(tab, 0, 2u << bits);
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t l = len[i];
        if (!l) continue;
        sym[at[l]++] = (uint16_t)i;
        const uint32_t k = code[l]++;
        if (l > bits) continue;
        const uint16_t e = (uint16_t)(i << 4 | l);
        for (uint32_t r = rev32(k) >> (32 - l); r < 1u << bits; r += 1u << l) tab[r] = e;
    }
}

/* a code longer than the table's: its symbol << 4 | length */
static uint32_t HOT longer(uint32_t buf, const uint16_t *count, const uint16_t *sym) {
    int32_t code = 0, first = 0, index = 0;
    for (uint32_t l = 1; l < 16; l++) {
        code |= (int32_t)(buf & 1), buf >>= 1;
        const int32_t c = count[l];
        if (code - first < c) return (uint32_t)sym[index + code - first] << 4 | l;
        index += c, first = (first + c) << 1, code <<= 1;
    }
    return 0;
}

#define FILL() (buf |= ld32(p) << have, p += (31 - have) >> 3, have |= 24)
#define DROP(k) (buf >>= (k), have -= (k))
#define TAKE(v, k) ((v) = buf & ((1u << (k)) - 1), DROP(k))

bool HOT inflate_page(inflate_t *t, const uint8_t *p, uint8_t *to, uint32_t n) {
    static ARC_HOT_CONST uint16_t len_base[32] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59,
                                                  67, 83, 99, 115, 131, 163, 195, 227, 258};
    static ARC_HOT_CONST uint8_t len_extra[32] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
    static ARC_HOT_CONST uint16_t dist_base[32] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769,
                                                   1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    uint8_t *d = to, *const end = to + n;
    uint32_t buf = 0, have = 0, last, type, v;
    do {
        FILL();
        TAKE(last, 1);
        TAKE(type, 2);
        if (type == 0) {
            DROP(have & 7);
            p -= have >> 3;
            uint32_t k = p[0] | (uint32_t)p[1] << 8;
            p += 4;
            if (k > (uint32_t)(end - d)) return false;
            memcpy(d, p, k);
            d += k, p += k, buf = have = 0;
            continue;
        }
        if (type == 1) {
            memset(t->len, 8, 144), memset(t->len + 144, 9, 112), memset(t->len + 256, 7, 24), memset(t->len + 280, 8, 8);
            table(t->len, 288, t->lit, INF_LIT_BITS, t->lit_count, t->lit_sym);
            memset(t->len, 5, 30);
            table(t->len, 30, t->dist, INF_DIST_BITS, t->dist_count, t->dist_sym);
        } else if (type == 2) {
            uint32_t nl, nd, nc;
            TAKE(nl, 5);
            TAKE(nd, 5);
            TAKE(nc, 4);
            nl += 257, nd += 1, nc += 4;
            memset(t->len, 0, 19);
            for (uint32_t i = 0; i < nc; i++) {
                FILL();
                TAKE(v, 3);
                t->len[order[i]] = (uint8_t)v;
            }
            table(t->len, 19, t->dist, 7, t->dist_count, t->dist_sym);
            for (uint32_t i = 0; i < nl + nd;) {
                FILL();
                const uint32_t e = t->dist[buf & 127], s = e >> 4;
                if (!e) return false;
                DROP(e & 15);
                if (s < 16) {
                    t->len[i++] = (uint8_t)s;
                    continue;
                }
                uint32_t k;
                uint8_t of = 0;
                if (s == 16) { TAKE(k, 2); k += 3; if (!i) return false; of = t->len[i - 1]; }
                else if (s == 17) { TAKE(k, 3); k += 3; }
                else { TAKE(k, 7); k += 11; }
                if (i + k > nl + nd) return false;
                while (k--) t->len[i++] = of;
            }
            table(t->len, nl, t->lit, INF_LIT_BITS, t->lit_count, t->lit_sym);
            table(t->len + nl, nd, t->dist, INF_DIST_BITS, t->dist_count, t->dist_sym);
        } else return false;

        for (;;) {
            FILL();
            uint32_t e = t->lit[buf & ((1u << INF_LIT_BITS) - 1)];
            if (e - 1 < 0xfffu) {                /* a literal, and most often another */
                if (d >= end) return false;
                DROP(e & 15);
                *d++ = (uint8_t)(e >> 4);
                e = t->lit[buf & ((1u << INF_LIT_BITS) - 1)];
                if (e - 1 < 0xfffu) {
                    if (d >= end) return false;
                    DROP(e & 15);
                    *d++ = (uint8_t)(e >> 4);
                    continue;
                }
                FILL();
            }
            if (!e && !(e = longer(buf, t->lit_count, t->lit_sym))) return false;
            DROP(e & 15);
            e >>= 4;
            if (e < 256) {
                if (d >= end) return false;
                *d++ = (uint8_t)e;
                continue;
            }
            if (e == 256) break;
            e -= 257;
            TAKE(v, len_extra[e]);
            uint32_t k = len_base[e] + v;
            FILL();
            e = t->dist[buf & ((1u << INF_DIST_BITS) - 1)];
            if (!e && !(e = longer(buf, t->dist_count, t->dist_sym))) return false;
            DROP(e & 15);
            e >>= 4;
            const uint32_t x = e < 4 ? 0 : (e >> 1) - 1;
            if (have < x) FILL();
            TAKE(v, x);
            const uint32_t back = dist_base[e] + v;
            if (back > (uint32_t)(d - to) || k > (uint32_t)(end - d)) return false;
            const uint8_t *s = d - back;
            uint8_t *const e2 = d + k;
            if (back >= 4) do { memcpy(d, s, 4); d += 4, s += 4; } while (d < e2);
            else do *d++ = *s++; while (d < e2);
            d = e2;
        }
    } while (!last);
    return d == end;
}
