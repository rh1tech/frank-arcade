/*
 * frank-arcade — Konami's 054539. After MAME's k054539.cpp (Olivier Galibert).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "k054539.h"

#include <math.h>
#include <string.h>

#include "machines/machine.h"

#define HOT ARC_HOT("k054539")
#define KEYS 0x22c
#define CTRL 0x22f

static ARC_COLD_BSS int32_t volume[256];      /* of the volume registers', 14 fraction bits: 0x40 is -36 dB */
static ARC_COLD_BSS int32_t pan_of[15];

void k054539_reset(k054539_t *k, uint32_t size) {
    memset(k, 0, sizeof *k);
    k->mask = size - 1;
    k->dirty = 0xff;
    for (int i = 0; i < 256; i++) volume[i] = (int32_t)(powf(10.0f, -36.0f * (float)i / 64.0f / 20.0f) * 4096.0f + 0.5f);
    for (int i = 0; i < 15; i++) pan_of[i] = (int32_t)(sqrtf((float)i / 14.0f) * 16384.0f + 0.5f);
}

HOT void k054539_write(k054539_t *k, unsigned r, uint8_t v) {
    if (r >= sizeof k->regs) return;
    const bool latch = k->regs[CTRL] & 1, update = !(k->regs[CTRL] & 0x80);
    if (r < 0x100) {
        const unsigned c = r >> 5, o = r & 31;
        if (latch && o >= 12 && o <= 14) {
            k->latch[c][o - 12] = v;
            return;
        }
        if (o >= 3 && o <= 5) k->dirty |= (uint8_t)(1u << c);
    } else {
        switch (r) {
        case 0x214:
            for (unsigned c = 0; c < 8; c++)
                if (v >> c & 1) {
                    if (latch) memcpy(k->regs + c * 32 + 12, k->latch[c], 3);
                    if (update) k->regs[KEYS] |= (uint8_t)(1u << c);
                }
            break;
        case 0x215:
            if (update) k->regs[KEYS] &= (uint8_t)~v;
            break;
        case 0x22d: k->ptr = (k->ptr + 1) & 0x1ffff; break;
        case 0x22e: k->bank = v, k->ptr = 0; break;
        default: break;
        }
    }
    k->regs[r] = v;
}

uint8_t k054539_read(k054539_t *k, unsigned r, const uint8_t *rom, const uint8_t *ram) {
    if (r >= sizeof k->regs) return 0xff;
    if (r != 0x22d) return k->regs[r];
    if (!(k->regs[CTRL] & 0x10)) return 0;
    const uint32_t p = k->ptr;
    k->ptr = (p + 1) & 0x1ffff;
    if (k->bank == 0x80) return ram ? ram[(p & 0x3fff) | (p & 0x10000) >> 2] : 0;
    return rom[(0x20000u * k->bank + p) & k->mask];
}

static inline uint32_t reg24(const uint8_t *r) { return r[0] | (uint32_t)r[1] << 8 | (uint32_t)r[2] << 16; }

HOT void k054539_pass(k054539_t *k, uint32_t n, const uint8_t *rom) {
    if (!n || !(k->regs[CTRL] & 1)) return;
    const uint32_t mask = k->mask;
    for (unsigned c = 0; c < 8; c++) {
        if (!(k->regs[KEYS] >> c & 1)) continue;
        uint8_t *const r = k->regs + 32 * c;
        const uint8_t *const m = k->regs + 0x200 + 2 * c;
        k054539_voice_t *const v = &k->v[c];
        uint32_t pos = reg24(r + 12);
        if (pos != v->pos) v->pfrac = 0;
        const unsigned kind = m[0] >> 2 & 3;
        const uint32_t dir = m[0] & 0x20 ? ~0u : 1u;
        uint64_t f = (uint64_t)reg24(r) * n;
        bool off = false;
        if (kind == 3) continue;
        if (kind == 2) {             /* halves of a byte: the fraction's top bit says which */
            f += ((uint32_t)v->pfrac << 1) & 0xffff;
            pos = pos << 1 | ((uint32_t)v->pfrac >> 15 & 1);
        } else {
            f += (uint32_t)v->pfrac;
        }
        for (uint32_t s = (uint32_t)(f >> 16); s; s--) {
            pos += kind == 1 ? 2 * dir : dir;
            for (int again = 0;; again++) {
                const uint32_t a = kind == 2 ? pos >> 1 : pos;
                const bool end = kind == 0 ? rom[a & mask] == 0x80 : kind == 2 ? rom[a & mask] == 0x88 :
                                                                  !rom[a & mask] && rom[(a + 1) & mask] == 0x80;
                if (!end) break;
                if (again || !(m[1] & 1)) {
                    off = true;
                    break;
                }
                pos = reg24(r + 8) << (kind == 2);
            }
            if (off) break;
        }
        v->pfrac = (int32_t)(f & 0xffff);
        if (kind == 2) v->pfrac = v->pfrac >> 1 | (int32_t)(pos & 1) << 15, pos >>= 1;
        v->pos = pos;
        if (k->regs[CTRL] & 0x80) continue;
        if (off) k->regs[KEYS] &= (uint8_t)~(1u << c);
        r[12] = (uint8_t)pos, r[13] = (uint8_t)(pos >> 8), r[14] = (uint8_t)(pos >> 16);
    }
}

HOT static void volumes(k054539_t *k, unsigned c) {
    const uint8_t *r = k->regs + 32 * c;
    k054539_voice_t *v = &k->v[c];
    const unsigned e = r[3] + r[4], p = r[5];
    const unsigned pan = p >= 0x81 && p <= 0x8f ? p - 0x81 : p >= 0x11 && p <= 0x1f ? p - 0x11 : 7;
    v->lvol = (volume[r[3]] * pan_of[pan] + 8192) >> 14;
    v->rvol = (volume[r[3]] * pan_of[14 - pan] + 8192) >> 14;
    v->evol = volume[e > 255 ? 255 : e] / 2;
}

HOT void k054539_sample(k054539_t *k, const uint8_t *rom, int16_t *echo, int32_t *lr) {
    static ARC_HOT_CONST int16_t dpcm[16] = {0, 0x100, 0x200, 0x400, 0x800, 0x1000, 0x2000, 0x4000,
                                             0, -0x4000, -0x2000, -0x1000, -0x800, -0x400, -0x200, -0x100};
    if (!(k->regs[CTRL] & 1)) {
        lr[0] = lr[1] = 0;
        return;
    }
    const uint32_t mask = k->mask;
    const unsigned at = k->echo_at;
    int32_t left = echo[at] * 16384, right = left;
    echo[at] = 0;
    for (unsigned c = 0; c < 8; c++) {
        if (!(k->regs[KEYS] >> c & 1)) continue;
        if (k->dirty >> c & 1) volumes(k, c), k->dirty &= (uint8_t)~(1u << c);
        uint8_t *const r = k->regs + 32 * c;
        const uint8_t *const m = k->regs + 0x200 + 2 * c;
        k054539_voice_t *const v = &k->v[c];
        uint32_t pos = reg24(r + 12);
        const uint32_t dir = m[0] & 0x20 ? ~0u : 1u;
        if (pos != v->pos) v->pfrac = v->val = v->pval = 0;
        int32_t f = v->pfrac, val = v->val, pval = v->pval;
        const int32_t delta = (int32_t)reg24(r);
        bool off = false;
        switch (m[0] >> 2 & 3) {
        case 0:
            for (f += delta; f & ~0xffff; f -= 0x10000) {
                pos += dir, pval = val;
                val = (int16_t)(rom[pos & mask] << 8);
                if (val == -32768 && m[1] & 1) pos = reg24(r + 8), val = (int16_t)(rom[pos & mask] << 8);
                if (val == -32768) {
                    off = true, val = 0, f -= 0x10000;
                    break;
                }
            }
            break;
        case 1:
            for (f += delta; f & ~0xffff; f -= 0x10000) {
                pos += 2 * dir, pval = val;
                val = (int16_t)(rom[pos & mask] | rom[(pos + 1) & mask] << 8);
                if (val == -32768 && m[1] & 1) pos = reg24(r + 8), val = (int16_t)(rom[pos & mask] | rom[(pos + 1) & mask] << 8);
                if (val == -32768) {
                    off = true, val = 0, f -= 0x10000;
                    break;
                }
            }
            break;
        case 2:
            pos = pos << 1 | (uint32_t)(f >> 15 & 1);
            f = (f << 1) & 0xffff;
            for (f += delta; f & ~0xffff; f -= 0x10000) {
                pos += dir, pval = val;
                unsigned b = rom[(pos >> 1) & mask];
                if (b == 0x88 && m[1] & 1) pos = reg24(r + 8) << 1, b = rom[(pos >> 1) & mask];
                if (b == 0x88) {
                    off = true, val = 0, f -= 0x10000;
                    break;
                }
                val = pval + dpcm[pos & 1 ? b >> 4 : b & 15];
                val = val > 32767 ? 32767 : val < -32768 ? -32768 : val;
            }
            f = f >> 1 | (int32_t)(pos & 1) << 15;
            pos >>= 1;
            break;
        default: break;
        }
        left += val * v->lvol, right += val * v->rvol;
        int16_t *const e = echo + ((((r[6] | r[7] << 8) >> 3) + 2 * at) & (K054539_ECHO - 1));
        *e = (int16_t)(*e + val * v->evol / 16384);
        v->pos = pos, v->pfrac = f, v->val = val, v->pval = pval;
        if (k->regs[CTRL] & 0x80) continue;
        if (off) k->regs[KEYS] &= (uint8_t)~(1u << c);
        r[12] = (uint8_t)pos, r[13] = (uint8_t)(pos >> 8), r[14] = (uint8_t)(pos >> 16);
    }
    k->echo_at = (uint16_t)((at + 1) & (K054539_ECHO - 1));
    lr[0] = left >> 14, lr[1] = right >> 14;
}
