/*
 * frank-arcade — Konami's 053260. After MAME's k053260.cpp (Ernesto Corvi,
 * Alex W. Jackson).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "k053260.h"

#include <string.h>

#include "machines/machine.h"

#define HOT ARC_HOT("k053260")

static const uint8_t pan_mul[8][2] = {{0, 0}, {127, 0}, {116, 52}, {104, 73}, {90, 90}, {73, 104}, {52, 116}, {0, 127}};
static ARC_HOT_CONST int8_t step[16] = {0, 1, 2, 4, 8, 16, 32, 64, -128, -64, -32, -16, -8, -4, -2, -1};

static void volume(k053260_voice_t *v) {
    v->mul[0] = v->volume * pan_mul[v->pan][0];
    v->mul[1] = v->volume * pan_mul[v->pan][1];
}

void k053260_reset(k053260_t *k, const uint8_t *rom, uint32_t size) {
    memset(k, 0, sizeof *k);
    k->rom = rom, k->mask = size - 1;
}

void k053260_write(k053260_t *k, unsigned r, uint8_t d) {
    r &= 0x3f;
    if (r >= 8 && r < 0x28) {
        k053260_voice_t *v = &k->v[(r - 8) / 8];
        switch (r & 7) {
        case 0: v->pitch = (uint16_t)((v->pitch & 0xf00) | d); break;
        case 1: v->pitch = (uint16_t)((v->pitch & 0xff) | (d & 15) << 8); break;
        case 2: v->length = (uint16_t)((v->length & 0xff00) | d); break;
        case 3: v->length = (uint16_t)((v->length & 0xff) | d << 8); break;
        case 4: v->start = (v->start & 0x1fff00) | d; break;
        case 5: v->start = (v->start & 0x1f00ff) | (uint32_t)d << 8; break;
        case 6: v->start = (v->start & 0xffff) | (d & 0x1fu) << 16; break;
        case 7: v->volume = d & 0x7f, volume(v); break;
        }
        return;
    }
    switch (r) {
    case 2:
    case 3: k->port[r] = d; break;
    case 0x28:
        for (int i = 0; i < 4; i++) {
            k053260_voice_t *v = &k->v[i];
            v->reverse = d >> (4 + i) & 1;
            if ((d & ~k->keyon) >> i & 1) {
                v->position = v->adpcm;          /* (a nibble's number, and the first is passed) */
                v->counter = 0x1000 - 64;
                v->output = 0;
                v->playing = 1;
            } else if (!(d >> i & 1)) {
                v->position = 0, v->output = 0, v->playing = 0;
            }
        }
        k->keyon = d;
        break;
    case 0x2a:
        for (int i = 0; i < 4; i++) k->v[i].loop = d >> i & 1, k->v[i].adpcm = d >> (4 + i) & 1;
        break;
    case 0x2c:
    case 0x2d:
        for (int i = 0; i < 2; i++) {
            k053260_voice_t *v = &k->v[(r - 0x2c) * 2 + (unsigned)i];
            v->pan = d >> (3 * i) & 7;
            volume(v);
        }
        break;
    case 0x2f: k->mode = d; break;
    default: break;
    }
}

uint8_t k053260_read(k053260_t *k, unsigned r) {
    r &= 0x3f;
    if (r < 2) return k->port[r];
    if (r == 0x29) return (uint8_t)(k->v[0].playing | k->v[1].playing << 1 | k->v[2].playing << 2 | k->v[3].playing << 3);
    if (r == 0x2e && (k->mode & 1)) {
        const uint8_t b = k->rom[(k->v[0].start + k->v[0].position) & k->mask];
        k->v[0].position = (k->v[0].position + 1) & 0xffff;
        return b;
    }
    return 0;
}

HOT void k053260_pass(k053260_t *k, uint32_t n) {
    if (!(k->mode & 2) || !n) return;
    for (int i = 0; i < 4; i++) {
        k053260_voice_t *v = &k->v[i];
        if (!v->playing) continue;
        const uint32_t per = 0x1000u - v->pitch, c = v->counter + n * 64;
        if (c < 0x1000) {
            v->counter = (uint16_t)c;
            continue;
        }
        const uint32_t steps = (c - 0x1000) / per + 1;
        v->counter = (uint16_t)(c - steps * per);
        v->position += steps;
        if (v->position >> v->adpcm > v->length) {
            if (v->loop) v->position %= ((uint32_t)v->length + 1) << v->adpcm;
            else v->playing = 0;
        }
    }
}

HOT void k053260_sample(k053260_t *k, int32_t *lr) {
    if (!(k->mode & 2)) return;
    for (int i = 0; i < 4; i++) {
        k053260_voice_t *v = &k->v[i];
        if (!v->playing) continue;
        uint32_t c = v->counter + 64u;
        while (c >= 0x1000) {
            c = c - 0x1000 + v->pitch;
            uint32_t at = ++v->position >> v->adpcm;
            if (at > v->length) {
                if (!v->loop) {
                    v->playing = 0;
                    break;
                }
                v->position = at = 0, v->output = 0;
            }
            uint8_t b = k->rom[(v->reverse ? v->start - at : v->start + at) & k->mask];
            if (v->adpcm) v->output = (int8_t)(v->output + step[v->position & 1 ? b >> 4 : b & 15]);
            else v->output = (int8_t)b;
        }
        v->counter = (uint16_t)c;
        if (!v->playing) continue;
        lr[0] += v->output * v->mul[0] >> 6;
        lr[1] += v->output * v->mul[1] >> 6;
    }
}
