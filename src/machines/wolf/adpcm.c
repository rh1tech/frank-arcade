/*
 * frank-arcade — Williams's ADPCM sound board: a 6809 with a YM2151, an
 * MSM6295 and a DAC. (Mortal Kombat, NBA Jam.)
 *
 * The 6809 runs on core 0, as far as the main CPU is; it sees the chips'
 * timers and flags only, and what it writes to them is logged with the sample
 * it comes before, for adpcm_audio() to play - on the board, on core 1.
 *
 * After MAME's williamssound.cpp (Aaron Giles; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "sound.h"

#ifdef SOUND_ADPCM
#include <string.h>

#include "cores/m6809/m6809.h"
#include "cores/oki/okim6295.h"
#include "cores/ymfm/opm.h"

#define HOT ARC_HOT("adpcm")

#define CYCLE 50                     /* 2 MHz, in 10 ns */
#define OPM_K 7687014355ull          /* the YM2151's clocks to a cycle: 3579545 / 2000000 * 2^32 */

static const uint8_t *prog, *samples;
uint8_t adpcm_ram[0x2000];
#define ram adpcm_ram
static uint8_t hidden[256];          /* the page of the program some of which is RAM, the board's protection */

static struct {
    int64_t t;                       /* the 6809's time */
    uint32_t opm, opm_frac;          /* the YM2151's, at the slice's start */
    uint32_t oki_at, oki_frac;
    uint32_t frame_at;               /* the YM2151's at the frame's start */
    uint8_t latch, bank, held;
} Z;
static opm_bus_t opm;
static okim6295_t oki_bus;
static int slice;                    /* cycles asked for, while it runs */

static uint32_t HOT opm_now(void) {
    return Z.opm + (uint32_t)(((uint64_t)(uint32_t)(slice - m6809.icount) * OPM_K + Z.opm_frac) >> 32);
}

/* ---- the log: sample << 20 | kind << 16 | register << 8 | value ---- */

enum { L_OPM, L_OKI, L_BANK, L_DAC, L_RESET };
#define LOG_N 4096u
#define FRAMES 4u
static uint32_t log_buf[LOG_N] ARC_COLD_BSS;
static volatile uint32_t log_head;   /* the player's */
static uint32_t log_put;
static struct { uint32_t end, samples; } queue[FRAMES];
static volatile uint32_t q_head, q_tail;

static void HOT put(unsigned kind, unsigned reg, unsigned v) {
    uint32_t s = (opm_now() >> 6) - (Z.frame_at >> 6);
    if (s > 0xfff) s = 0xfff;
    if (log_put - log_head >= LOG_N) return;
    log_buf[log_put++ % LOG_N] = s << 20 | kind << 16 | reg << 8 | v;
}

/* the MSM6295 (1 MHz / 132 samples) as the 6809 sees it, up to now */
static void oki_sync(void) {
    const uint32_t now = opm_now(), per = 472500;       /* the YM2151's clocks * 1000 to a sample */
    const uint64_t c = (uint64_t)(now - Z.oki_at) * 1000u + Z.oki_frac;
    Z.oki_at = now;
    Z.oki_frac = (uint32_t)(c % per);
    okim6295_pass(&oki_bus, (uint32_t)(c / per));
}

/* a chip is less than the half of the ROMs' room it has, and there again after itself */
static const uint8_t *oki_part(uint32_t at) { return samples + (at & 0x80000) + (at & (OKI_CHIP - 1)); }
static void oki_bank(okim6295_t *o, unsigned v) {
    static const uint32_t at[8] = {0x40000, 0x40000, 0x20000, 0, 0xe0000, 0xc0000, 0xa0000, 0x80000};
    o->half[0] = oki_part(at[v & 7]);
    o->half[1] = oki_part(0x60000);
    o->bank = (uint8_t)v;
}

static inline const uint8_t *rom_at(uint32_t a) {
    return prog + ((a < 0xc000 ? Z.bank * 0x8000u + a - 0x4000 : 0x3c000 + a - 0xc000) & (SND_SIZE - 1));
}

const uint8_t *HOT m6809_code(uint16_t a) {
    if (a < 0x2000) return ram + (a & 0x1f00);
    if (a < 0x4000) return NULL;
    if (a >> 8 == HIDDEN_AT >> 8) return hidden;
    return rom_at(a & 0xff00);
}

uint8_t HOT m6809_read(uint16_t a) {
    if (a < 0x2000) return ram[a];
    if (a >= 0x4000) return a >> 8 == HIDDEN_AT >> 8 ? hidden[a & 255] : *rom_at(a);
    switch (a >> 10) {
    case 0x2400 >> 10: return a & 1 ? opm_bus_status(&opm, opm_now()) : 0xff;
    case 0x2c00 >> 10: oki_sync(); return okim6295_status(&oki_bus);
    case 0x3000 >> 10: m6809.irq = 0; return Z.latch;
    }
    return 0xff;
}

void HOT m6809_write(uint16_t a, uint8_t v) {
    if (a < 0x2000) {
        ram[a] = v;
        return;
    }
    if (a >= 0x4000) {
        if ((uint16_t)(a - HIDDEN_AT) < 43) hidden[a & 255] = v;
        return;
    }
    switch (a >> 10) {
    case 0x2000 >> 10: Z.bank = v & 7; break;
    case 0x2400 >> 10:
        if (!(a & 1)) {
            opm.address = v;
            break;
        }
        put(L_OPM, opm.address, v);
        opm_bus_data(&opm, opm_now(), v);
        if (opm.address == 0x14) {   /* the timers: when the next one is over has changed */
            m6809.firq = opm_bus_irq(&opm, opm_now());
            slice -= m6809.icount;
            m6809.icount = 0;
        }
        break;
    case 0x2800 >> 10: put(L_DAC, 0, v); break;
    case 0x2c00 >> 10:
        oki_sync();
        okim6295_write(&oki_bus, v);
        put(L_OKI, 0, v);
        break;
    case 0x3400 >> 10:
        oki_sync();
        oki_bank(&oki_bus, v);
        put(L_BANK, 0, v);
        break;
    }
}

void HOT adpcm_sync(int64_t now) {
    while (Z.t < now) {
        int n = (int)((now - Z.t + CYCLE - 1) / CYCLE);
        const uint32_t most = (uint32_t)(((uint64_t)(uint32_t)n * OPM_K) >> 32) + 1;
        const uint32_t next = opm_bus_next(&opm, Z.opm, most);
        if (next < most) {
            const int k = (int)(next * 0.558730285f) + 1;
            if (k < n) n = k;
        }
        slice = n;
        if (Z.held) m6809.icount = 0;
        else m6809_run(n);
        const int ran = slice - m6809.icount;
        const uint64_t c = (uint64_t)(uint32_t)ran * OPM_K + Z.opm_frac;
        Z.opm += (uint32_t)(c >> 32), Z.opm_frac = (uint32_t)c;
        Z.t += (int64_t)ran * CYCLE;
        slice = m6809.icount = 0;
        m6809.firq = opm_bus_irq(&opm, Z.opm);
    }
}

/* ---- the main CPU's side ---- */

void adpcm_reset_line(bool on) {
    if (on == Z.held) return;
    Z.held = on;
    if (on) Z.bank = 0;
    else m6809_reset();
}

void adpcm_write(int64_t now, uint32_t v) {
    adpcm_sync(now);
    Z.latch = (uint8_t)v;
    m6809.irq = 1;
}

/* ---- the chips that sound ---- */

/* a two-pole low-pass, as MAME's filter_biquad_device: b0 (1 2 1), a1, a2 */
typedef struct { float b, a1, a2; } lp_t;
#ifdef OKI_A14732                    /* the board with these parts: both at 3360 Hz, Q 0.717 */
static ARC_HOT_CONST lp_t lp[2] = {{0.02800137f, -1.47906432f, 0.59106981f}, {0.02800137f, -1.47906432f, 0.59106981f}};
#else                                /* 3442 Hz, Q 3.542; 1791 Hz, Q 0.78 */
static ARC_HOT_CONST lp_t lp[2] = {{0.03504960f, -1.75871518f, 0.89891358f}, {0.00894087f, -1.73711983f, 0.77288331f}};
#endif

static okim6295_t oki;
static struct {
    uint32_t at;                     /* between the MSM6295's last sample and its next, of 65536 */
    int32_t a;
    float s[2][2];
    int32_t dac, dc;                 /* the DAC's level; its middle, << 14 */
} P;
static uint32_t voices = ~0u;
/* the board's mixer, of 256: MAME's levels, twice as loud and some */
#define MIX_FM 60                   /* a side */
#define MIX_OKI 58                  /* a voice at its loudest: 1 */
#define MIX_DAC 52
static unsigned a_pos;               /* samples of the frame at q_head made */

static void player_reset(void) {
    opm_reset();
    okim6295_reset(&oki, samples);
    oki_bank(&oki, 0);
    memset(&P, 0, sizeof P);
}

static void HOT apply(uint32_t e) {
    const uint8_t v = (uint8_t)e;
    switch (e >> 16 & 15) {
    case L_OPM: opm_write((uint8_t)(e >> 8), v); break;
    case L_OKI: okim6295_write(&oki, v); break;
    case L_BANK: oki_bank(&oki, v); break;
    case L_DAC: P.dac = v * 256 - 32768; break;
    case L_RESET: player_reset(); break;
    }
}

bool adpcm_audio_begin(void) {
    if (q_tail - q_head >= FRAMES) return false;
    queue[q_tail % FRAMES].end = log_put;
    queue[q_tail % FRAMES].samples = (Z.opm >> 6) - (Z.frame_at >> 6);
    Z.frame_at = Z.opm;
    machine_barrier();
    q_tail = q_tail + 1;
    return true;
}

int HOT adpcm_audio(int16_t *lr, int max) {
    if (q_head == q_tail) return 0;
    machine_barrier();
    const uint32_t end = queue[q_head % FRAMES].end;
    const unsigned total = queue[q_head % FRAMES].samples;
    int n = 0;
    uint32_t h = log_head;
    for (; n < max && a_pos < total; n++, a_pos++) {
        for (; h != end && log_buf[h % LOG_N] >> 20 <= a_pos; h++) apply(log_buf[h % LOG_N]);
        int32_t fm[2], sum = 0;
        opm_generate(fm, 1);
        if (voices & 1) sum += (fm[0] + fm[1]) * MIX_FM;
        P.at += (uint32_t)(65536.0 * 1000000 / 132 / (3579545.0 / 64));
        if (P.at >> 16) P.at &= 0xffff, P.a = okim6295_sample(&oki);
        float x = (float)P.a;
#pragma GCC unroll 2
        for (int k = 0; k < 2; k++) {
            const float in = x - lp[k].a1 * P.s[k][0] - lp[k].a2 * P.s[k][1];
            x = lp[k].b * (in + 2 * P.s[k][0] + P.s[k][1]);
            P.s[k][1] = P.s[k][0], P.s[k][0] = in;
        }
        if (voices & 2) sum += (int32_t)x / 2 * MIX_OKI;
        P.dc += P.dac - (P.dc >> 14);
        if (voices & 4) sum += (P.dac - (P.dc >> 14)) * MIX_DAC;
        sum >>= 8;
        lr[2 * n] = lr[2 * n + 1] = (int16_t)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
    }
    if (a_pos >= total && n < max) {   /* the frame's end: the last instruction's writes too */
        for (; h != end; h++) apply(log_buf[h % LOG_N]);
        a_pos = 0;
        machine_barrier();
        log_head = h;
        q_head = q_head + 1;
    } else log_head = h;
    return n;
}

void adpcm_set_voices(uint32_t on) { voices = on; }

/* ---- */

void adpcm_init(const uint8_t *program, const uint8_t *s) {
    prog = program, samples = s;
    player_reset();
}

void adpcm_reset(void) {
    memset(&Z, 0, sizeof Z);
    memset(ram, 0, sizeof ram);
    memcpy(hidden, rom_at(HIDDEN_AT & 0xff00), sizeof hidden);
    memset(hidden + (HIDDEN_AT & 255), 0, 43);
    m6809_reset();
    opm_bus_reset(&opm);
    okim6295_reset(&oki_bus, samples);
    oki_bank(&oki_bus, 0);
    put(L_RESET, 0, 0);
}

/* ---- save states (with the player's queue empty) ---- */

static uint8_t opm_saved[2048] ARC_COLD_BSS;

int adpcm_blocks(machine_block_t *b) {
    int n = 0;
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(m6809); B(ram); B(hidden); B(Z); B(opm); B(oki_bus); B(oki); B(P); B(opm_saved);
#undef B
    return n;
}

void adpcm_saving(void) {
    memset(opm_saved, 0, sizeof opm_saved);
    if (opm_state_size() <= sizeof opm_saved) opm_state(opm_saved, true);
}

void adpcm_restored(void) {
    opm_state(opm_saved, false);
    oki_bus.rom = oki.rom = samples;
    oki_bank(&oki_bus, oki_bus.bank), oki_bank(&oki, oki.bank);
}
#endif
