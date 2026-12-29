/* SPDX-License-Identifier: BSD-3-Clause (okim6295.h) */
#include "okim6295.h"

#include "machines/machine.h"

#define HOT ARC_HOT("oki")

static int16_t diff[49 * 16];

#ifdef OKI_BANKED
#define ROM(o, a) ((o)->half[(a) >> 17 & 1][(a) & 0x1ffff])
#else
#define ROM(o, a) ((o)->rom[(a) & 0x3ffff])
#endif

void okim6295_reset(okim6295_t *o, const uint8_t *rom) {
    static const int16_t steps[49] = {16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157,
                                      173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
                                      1166, 1282, 1411, 1552};   /* 16 * 1.1^n */
    for (int s = 0; s < 49; s++)
        for (int n = 0; n < 16; n++) {
            const int v = steps[s], d = (n & 4 ? v : 0) + (n & 2 ? v / 2 : 0) + (n & 1 ? v / 4 : 0) + v / 8;
            diff[s * 16 + n] = (int16_t)(n & 8 ? -d : d);
        }
    *o = (okim6295_t){.rom = rom, .command = -1};
}

void okim6295_write(okim6295_t *o, uint8_t v) {
    static const uint8_t volume[16] = {32, 22, 16, 11, 8, 6, 4, 3, 2};
    if (o->command >= 0) {
        for (int i = 0; i < 4; i++) {
            okim6295_ch_t *c = &o->ch[i];
            if (!(v >> (4 + i) & 1) || c->playing) continue;
            uint8_t h[6];
            for (uint32_t k = 0; k < 6; k++) h[k] = ROM(o, (uint32_t)o->command * 8 + k);
            const uint32_t from = (uint32_t)(h[0] << 16 | h[1] << 8 | h[2]) & 0x3ffff, to = (uint32_t)(h[3] << 16 | h[4] << 8 | h[5]) & 0x3ffff;
            if (from < to) *c = (okim6295_ch_t){.at = from, .count = 2 * (to - from + 1), .volume = volume[v & 15], .playing = 1};
        }
        o->command = -1;
    } else if (v & 0x80) {
        o->command = v & 0x7f;
    } else {
        for (int i = 0; i < 4; i++)
            if (v >> (3 + i) & 1) o->ch[i].playing = 0;
    }
}

HOT int okim6295_sample(okim6295_t *o) {
    static ARC_HOT_CONST int8_t shift[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
    int sum = 0;
    for (int i = 0; i < 4; i++) {
        okim6295_ch_t *c = &o->ch[i];
        if (!c->playing) continue;
        const unsigned nib = ROM(o, c->at + (c->n >> 1)) >> (c->n & 1 ? 0 : 4) & 15;
        int s = c->signal + diff[c->step * 16 + (int)nib];
        c->signal = (int16_t)(s = s > 2047 ? 2047 : s < -2048 ? -2048 : s);
        const int st = c->step + shift[nib & 7];
        c->step = (int8_t)(st > 48 ? 48 : st < 0 ? 0 : st);
        sum += s * c->volume;
        if (++c->n >= c->count) c->playing = 0;
    }
    return sum;
}

void okim6295_pass(okim6295_t *o, uint32_t n) {
    for (int i = 0; i < 4; i++) {
        okim6295_ch_t *c = &o->ch[i];
        if (c->playing && (c->n += n) >= c->count) c->playing = 0;
    }
}

uint8_t okim6295_status(const okim6295_t *o) {
    unsigned v = 0xf0;
    for (int i = 0; i < 4; i++) v |= (unsigned)o->ch[i].playing << i;
    return (uint8_t)v;
}
