/*
 * frank-arcade — the DCS board around its ADSP-2105 (see dcs.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "dcs.h"

#include <string.h>

#include "adsp2105.h"
#ifdef WOLF_GAME
#include WOLF_GAME
#endif

#define DSP16 10            /* 100 ns in our 10 ns units */
#define SAMPLE16 3200       /* 1/31250 s */
#define OUTPUT_EMPTY 0x400u
#define INPUT_EMPTY 0x800u
#define FIFO 8192

/* control registers, from 3fe0 */
enum { S1_AUTOBUF = 0x0f, S1_SCLKDIV = 0x11, S1_CONTROL = 0x12, TIMER_SCALE = 0x1b, TIMER_COUNT = 0x1c,
       TIMER_PERIOD = 0x1d, SYSCONTROL = 0x1f };

uint32_t adsp_pgm[0x1000], adsp_pgm_high[0x1000] ARC_COLD_BSS;
uint16_t adsp_dm[0x800];
static const uint8_t *rom;
static uint32_t rom_mask;
#ifdef DCS_CHIP
#define BANK(b) ((b) % (DCS_SIZE / DCS_CHIP << 8))
#define ROM_AT(a) dcs_rom_at(a)       /* a chip has less than its megabyte, and is there again after itself */
static inline uint32_t dcs_rom_at(uint32_t a) { return (a >> 20) * DCS_CHIP + (a & (DCS_CHIP - 1)); }
#else
#define BANK(b) (b)
#define ROM_AT(a) ((a) & rom_mask)
#endif
static int16_t fifo[FIFO] ARC_COLD_BSS;
static uint32_t voices = 1;

static struct {
    uint16_t iram[0x200], ctl[0x20];
    uint32_t bank, latch;
    uint8_t in, out, held;
    int64_t t;                       /* the DSP's time */
    int64_t tx_next, tx_period;      /* the next half of the buffer goes; 0: no sound */
    int32_t ireg, incs, size, ibase;
    uint32_t wr, rd;                 /* samples made; played */
    int64_t played;                  /* the time up to which they are */
} D;
uint16_t *const adsp_iram = D.iram;
static uint32_t frame_n;

#ifdef ADSP_PROFILE
uint64_t adsp_ops;
uint32_t adsp_pc_count[0x2000];
void adsp_profile(uint32_t pc) { adsp_ops++; adsp_pc_count[pc & 0x1fff]++; }
#endif

static void boot(void) {
    const uint8_t *b = rom + ROM_AT(D.bank * 0x1000u);
    const int n = (b[3] + 1) * 8;
    for (int i = 0; i < n; i++) adsp_pgm[i] = (uint32_t)b[i * 4] << 16 | (uint32_t)b[i * 4 + 1] << 8 | b[i * 4 + 2];
    adsp_unmark();
}

static void dsp_reset(void) {
    D.bank = 0;
    D.size = D.incs = D.ireg = 0;
    D.tx_period = 0;
    memset(D.ctl, 0, sizeof D.ctl);
    D.latch = INPUT_EMPTY | OUTPUT_EMPTY;
    adsp_reset();
    boot();
}

uint32_t ARC_HOT("dcs") adsp_data_read(uint32_t a) {
    a &= 0x3fff;
    if (a < 0x800) return adsp_dm[a];
    if (a < 0x2000) return *ADSP_PGM(a) >> 8 & 0xffff;
    if (a < 0x3000) return rom[ROM_AT(D.bank * 0x1000u + (a - 0x2000))] | 0xff00u;
    if (a >= 0x3800 && a < 0x3a00) return D.iram[a - 0x3800];
    if (a >= 0x3400 && a < 0x3404) {
        D.latch |= INPUT_EMPTY;
        adsp_irq(ADSP_IRQ2, false);
        return D.in;
    }
    if (a >= 0x3fe0) return D.ctl[a - 0x3fe0];
    return 0xffff;
}

static int slice;                    /* the DSP's cycles asked for, while it runs */

void ARC_HOT("dcs") adsp_data_write(uint32_t a, uint32_t v) {
    a &= 0x3fff;
    if (a < 0x800) adsp_dm[a] = (uint16_t)v;
    else if (a < 0x2000) adsp_word_write(a, v);
    else if (a == 0x3000) D.bank = BANK(v & 0x7ff);
    else if (a >= 0x3400 && a < 0x3404) D.out = (uint8_t)v, D.latch &= ~OUTPUT_EMPTY;
    else if (a >= 0x3800 && a < 0x3a00) D.iram[a - 0x3800] = (uint16_t)v;
    else if (a >= 0x3fe0) {
        a -= 0x3fe0;
        D.ctl[a] = (uint16_t)v;
        if (a == SYSCONTROL) {
            if (v & 0x200) {
                adsp_reset();
                boot();
                D.ctl[SYSCONTROL] = 0;
            }
            if (!(v & 0x800)) D.tx_period = 0;
        } else if (a == S1_AUTOBUF && !(v & 2)) D.tx_period = 0;
    }
}

/* its timer only refreshes a DRAM this board has not */
void adsp_timer_enable(bool on) { (void)on; }

void adsp_sport_tx(int port, uint32_t v) {
    (void)v;
    if (port != 1) return;
    if (!(D.ctl[SYSCONTROL] & 0x800) || !(D.ctl[S1_AUTOBUF] & 2)) {
        D.tx_period = 0;
        return;
    }
    /* autobuffer: the serial port takes the samples by itself from here on */
    D.ireg = (D.ctl[S1_AUTOBUF] >> 9) & 7;
    const int mreg = ((D.ctl[S1_AUTOBUF] >> 7) & 3) | (D.ireg & 4);
    D.incs = adsp.m[mreg];
    D.size = (int32_t)adsp.l[D.ireg];
    D.ibase = (int32_t)(adsp.i[D.ireg] & ~15u);
    adsp.i[D.ireg] = (uint32_t)D.ibase;
    int64_t sample = SAMPLE16;
    if (D.ctl[S1_CONTROL] & 0x4000) sample = 2 * (D.ctl[S1_SCLKDIV] + 1) * 16 * DSP16;
    if (D.incs) {
        D.tx_period = sample * D.size / (2 * D.incs);
        D.tx_next = D.t + (int64_t)(slice - adsp.icount) * DSP16 + D.tx_period;   /* (from this instruction on, not the slice's start) */
    }
}

static void ARC_HOT("dcs") tx(void) {
    int32_t reg = (int32_t)adsp.i[D.ireg];
    for (int n = D.size / (2 * D.incs); n > 0; n--, reg += D.incs) fifo[D.wr++ & (FIFO - 1)] = (int16_t)adsp_data_read((uint32_t)reg);
    D.ibase = (int32_t)adsp.base[D.ireg];
    if (reg >= D.ibase + D.size) {
        reg = D.ibase;
        adsp_irq(ADSP_IRQ1, true);
        adsp_irq(ADSP_IRQ1, false);
    }
    adsp.i[D.ireg] = (uint32_t)reg;
}

void ARC_HOT("dcs") dcs_sync(int64_t now) {
    while (D.t < now) {
        int64_t end = now;
        if (D.tx_period && D.tx_next < end) end = D.tx_next;
        if (D.held) D.t = end;
        else if (end > D.t) {
            const int n = (int)((end - D.t + DSP16 - 1) / DSP16);
            adsp.icount = slice = n;
            adsp_run();
            D.t += (int64_t)(n - adsp.icount) * DSP16;
            slice = adsp.icount = 0;
        }
        if (D.tx_period && D.t >= D.tx_next) {
            D.tx_next += D.tx_period;
            tx();
        }
    }
}

/* ---- the main CPU's side ---- */

void dcs_reset_line(bool on) {
    if (on == D.held) return;
    D.held = on;
    if (on) dsp_reset();
}

void dcs_write(int64_t now, uint32_t v) {
    dcs_sync(now);
    D.in = (uint8_t)v;
    D.latch &= ~INPUT_EMPTY;
    adsp_irq(ADSP_IRQ2, true);
}

uint32_t dcs_read(int64_t now, bool *empty) {
    dcs_sync(now);
    *empty = D.latch & OUTPUT_EMPTY;
    D.latch |= OUTPUT_EMPTY;
    return D.out;
}

uint32_t ARC_HOT("dcs") dcs_control(void) { return D.latch; }

void dcs_init(const uint8_t *r, uint32_t size) {
    rom = r;
    rom_mask = size - 1;
    adsp_init();
}

void dcs_reset(void) {
    memset(&D, 0, sizeof D);
    memset(adsp_pgm, 0, sizeof adsp_pgm);
    memset(adsp_pgm_high, 0, sizeof adsp_pgm_high);
    memset(adsp_dm, 0, sizeof adsp_dm);
    frame_n = 0;
    dsp_reset();
}

/* ---- the sound ---- */

bool dcs_audio_begin(void) {
    const int64_t n = (D.t - D.played) / SAMPLE16;
    D.played += n * SAMPLE16;
    frame_n += (uint32_t)n;
    return true;
}

int dcs_audio(int16_t *lr, int max) {
    const int n = frame_n < (uint32_t)max ? (int)frame_n : max;
    for (int i = 0; i < n; i++) {
        int v = 0;
        if (D.rd != D.wr) v = fifo[D.rd++ & (FIFO - 1)];
        if (!voices) v = 0;
        lr[2 * i] = lr[2 * i + 1] = (int16_t)v;
    }
    frame_n -= (uint32_t)n;
    return n;
}

void dcs_set_voices(uint32_t on) { voices = on & 1; }

int dcs_blocks(machine_block_t *b) {
    b[0].p = &D, b[0].n = sizeof D;
    b[1].p = &adsp, b[1].n = ADSP_STATE_BYTES;
    b[2].p = adsp_pgm, b[2].n = sizeof adsp_pgm;
    b[3].p = fifo, b[3].n = sizeof fifo;
    b[4].p = adsp_pgm_high, b[4].n = sizeof adsp_pgm_high;
    b[5].p = adsp_dm, b[5].n = sizeof adsp_dm;
    return 6;
}
void dcs_restored(void) {
    frame_n = 0;
    adsp_unmark();
}
