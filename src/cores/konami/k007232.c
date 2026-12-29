/*
 * frank-arcade — Konami's 007232 (k007232.h). After MAME's k007232.cpp
 * (Nicola Salmoria, Hiromitsu Shioya).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "k007232.h"

#include <string.h>

#include "machines/machine.h"

void k007232_reset(k007232_t *k, const uint8_t *rom, uint32_t size) {
    memset(k, 0, sizeof *k);
    k->rom = rom;
    k->limit = size < 0x20000 ? size : 0x20000;
    for (int i = 0; i < 2; i++) k->ch[i].counter = 0x1000, k->ch[i].vol = 255;
}

void k007232_start(k007232_t *k, int c) {
    k007232_ch_t *ch = &k->ch[c];
    if (ch->start < k->limit) ch->play = 1, ch->addr = ch->start, ch->counter = 0x1000;
}

void k007232_write(k007232_t *k, unsigned reg, uint8_t v) {
    if (reg >= 14) return;
    k->reg[reg] = v;
    if (reg >= 12) return;
    const int c = reg >= 6;
    const uint8_t *r = k->reg + (c ? 6 : 0);
    k007232_ch_t *ch = &k->ch[c];
    switch (reg - (c ? 6 : 0)) {
    case 0:
    case 1: ch->step = (uint32_t)(r[1] & 15) << 8 | r[0]; break;
    case 2:
    case 3:
    case 4: ch->start = (uint32_t)(r[4] & 1) << 16 | (uint32_t)r[3] << 8 | r[2]; break;
    case 5: k007232_start(k, c); break;
    }
}

ARC_HOT("k007232") int k007232_sample(k007232_t *k) {
    int sum = 0;
    for (int i = 0; i < 2; i++) {
        k007232_ch_t *ch = &k->ch[i];
        if (!ch->play) continue;
        uint32_t a = ch->addr & 0x1ffff;
        while (ch->counter <= ch->step) {
            if (a >= k->limit || (k->rom[a++] & 0x80)) {   /* the sample's end */
                if (k->reg[13] >> i & 1) {
                    a = ch->start;
                } else {
                    ch->play = 0;
                    break;
                }
            }
            ch->counter += 0x1000 - ch->step;
        }
        ch->addr = a;
        if (!ch->play) break;   /* (MAME's: the other channel misses this sample) */
        ch->counter -= 32;
        sum += ((a < k->limit ? k->rom[a] & 0x7f : 0x40) - 0x40) * ch->vol * 2;
    }
    return sum;
}
