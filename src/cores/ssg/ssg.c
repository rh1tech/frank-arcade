/*
 * frank-arcade — the AY-3-8910 (ssg.h).
 *
 * After ymfm's ssg_engine (Aaron Giles; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ssg.h"

#include <string.h>

#include "machines/machine.h"

#define HOT ARC_HOT("ssg")

static ARC_HOT_CONST int16_t level[32] = {
    0,    32,   78,   141,  178,  222,  262,  306,  369,  441,  509,  585,  701,  836,   965,   1112,
    1334, 1595, 1853, 2146, 2576, 3081, 3576, 4135, 5000, 6006, 7023, 8155, 9963, 11976, 14132, 16382,
};

void ssg_reset(ssg_t *s) {
    memset(s, 0, sizeof *s);
    s->noise = 1;
}

HOT void ssg_write(ssg_t *s, unsigned r, uint8_t v) {
    r &= 15;
    s->reg[r] = v;
    if (r < 6) s->period[r >> 1] = s->reg[r & ~1u] | (uint32_t)(s->reg[r | 1] & 15) << 8;
    if (r == 13) s->env = 0;
}

HOT int32_t ssg_run(ssg_t *s, int steps) {
    const uint8_t *const r = s->reg;
    const unsigned off = r[7], noise_period = r[6] & 31, env_period = r[11] | (unsigned)r[12] << 8, shape = r[13];
    int32_t sum = 0;
    int vol[3];
    unsigned enveloped = 0;
    for (int c = 0; c < 3; c++) {
        const unsigned a = r[8 + c];
        vol[c] = level[a & 15 ? (a & 15) * 2 + 1 : 0];
        if (a & 16) enveloped |= 1u << c;
    }
    for (; steps--;) {
        for (int c = 0; c < 3; c++)
            if (++s->count[c] >= s->period[c]) s->state ^= (uint8_t)(1u << c), s->count[c] = 0;
        s->noise_count++;
        if (s->noise_count >> 1 >= noise_period && s->noise_count != 1) {
            s->noise ^= ((s->noise ^ s->noise >> 3) & 1) << 17;
            s->noise >>= 1;
            s->noise_count = 0;
        }
        if (++s->env_count >= env_period) s->env++, s->env_count = 0;
        if (enveloped) {
            unsigned e;
            if (((shape & 1) || !(shape & 8)) && s->env >= 32) {
                s->env = 32;
                e = (shape >> 2 ^ shape >> 1) & shape >> 3 & 1 ? 31 : 0;
            } else {
                const unsigned up = (shape >> 2 & 1) ^ (shape >> 1 & s->env >> 5 & 1);
                e = (s->env & 31) ^ (up ? 0 : 31);
            }
            for (int c = 0; c < 3; c++)
                if (enveloped >> c & 1) vol[c] = level[e];
        }
        const unsigned on = (off | s->state) & (off >> 3 | (s->noise & 1 ? 7u : 0u));
        if (on & 1) sum += vol[0];
        if (on & 2) sum += vol[1];
        if (on & 4) sum += vol[2];
    }
    return sum;
}
