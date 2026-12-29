/*
 * frank-arcade — GX065's sound: a Z80 with a YM2151 and a 054539.
 *
 * As GX063's (gx_sound.c): the Z80 is run up to the 68000 whenever the one
 * talks to the other, with only what it sees of the chips; what it writes to
 * them is logged, and gx_audio() plays the log - on the board, on core 1. The
 * chips' samples come 62500 (the YM2151's) and 48000 times a second.
 *
 * After MAME's xmen.cpp and k054321.cpp (Nicola Salmoria, Olivier Galibert;
 * BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <math.h>
#include <string.h>

#include "cores/konami/k054539.h"
#include "cores/ymfm/opm.h"
#include "cores/z80/z80_core.h"
#include "gx063.h"

#define HOT ARC_HOT("gx_sound")
#define MIX_ALL 1.0f

#define OPM_K 0x80000000ull          /* the YM2151's clocks to a Z80 cycle: a half, * 2^32 */

static z80_t cpu;
uint8_t *arc_z80_rpage[32], *arc_z80_wpage[32];

static struct {
    uint32_t now;                    /* the Z80's cycles into the frame, at the run's start */
    uint32_t opm, opm_frac;          /* the chips' clock then */
    uint32_t frame_at;               /* and at the frame's start */
    uint32_t chip_at, chip_frac;     /* the 054539's clock, and 1/250 of a sample of it */
    uint8_t bank, port[3];           /* port: two bytes from the 68000, one to it */
} Z;
static opm_bus_t opm;
static k054539_t bus;
static uint8_t bus_ram[0x8000] ARC_COLD_BSS;   /* the 054539's, as its data port sees it: for the test at the start */
static int run_for;

HOT static uint32_t opm_now(void) {
    const uint32_t c = (uint32_t)(run_for - (cpu.left + cpu.hold));
    return Z.opm + (uint32_t)(((uint64_t)c * OPM_K + Z.opm_frac) >> 32);
}

/* ---- the log: sample << 20 | kind << 18 | register << 8 | value ---- */

enum { L_OPM, L_K054539, L_VOLUME, L_RESET };
#define LOG_N 4096u
#define FRAMES 4u
static uint32_t log_buf[LOG_N] ARC_COLD_BSS;
static volatile uint32_t log_head;   /* the player's */
static uint32_t log_put;
static struct { uint32_t end, samples; } queue[FRAMES];
static volatile uint32_t q_head, q_tail;

HOT static void put(unsigned kind, unsigned reg, unsigned v) {
    uint32_t s = (opm_now() >> 6) - (Z.frame_at >> 6);
    if (s > 0xfff) s = 0xfff;
    if (log_put - log_head >= LOG_N) return;
    log_buf[log_put++ % LOG_N] = s << 20 | kind << 18 | reg << 8 | v;
}

/* the 054539 as the Z80 sees it, up to now */
HOT static void chip_sync(void) {
    const uint32_t t = opm_now(), d = (t - Z.chip_at) * 3 + Z.chip_frac;
    Z.chip_at = t, Z.chip_frac = d % 250;
    k054539_pass(&bus, d / 250, gx_rom[R_SAMPLES]);
}

HOT static void bank_set(void) {
    for (int i = 0; i < 8; i++) arc_z80_rpage[16 + i] = gx_rom[R_Z80] + Z.bank * 0x4000u + i * 0x800;
}

HOT uint8_t arc_z80_cb_read(uint16_t a) {
    if (a < 0xe230) {
        a -= 0xe000;
        if (a != 0x22d) chip_sync();
        return k054539_read(&bus, a, gx_rom[R_SAMPLES], bus_ram);
    }
    switch (a >> 10) {
    case 0xe800 >> 10:
    case 0xec00 >> 10: return a & 1 ? opm_bus_status(&opm, opm_now()) : 0xff;
    case 0xf000 >> 10: return a == 0xf002 || a == 0xf003 ? Z.port[a & 1] : 0xff;
    default: return 0xff;
    }
}

HOT void arc_z80_cb_write(uint16_t a, uint8_t v) {
    if (a < 0xe230) {
        a -= 0xe000;
        if (a == 0x22d) {
            if (bus.bank == 0x80) bus_ram[(bus.ptr & 0x3fff) | (bus.ptr & 0x10000) >> 2] = v;
        } else {
            /* its pitch, its place, what plays */
            if (a >= 0x200 || (a & 31) < 3 || (a & 31) >= 8) chip_sync();
            put(L_K054539, a, v);
        }
        k054539_write(&bus, a, v);
        return;
    }
    switch (a >> 10) {
    case 0xe800 >> 10:
    case 0xec00 >> 10:
        if (a & 1) {
            put(L_OPM, opm.address, v);
            opm_bus_data(&opm, opm_now(), v);
        } else {
            opm.address = v;
        }
        break;
    case 0xf000 >> 10:
        if (a == 0xf000) Z.port[2] = v;
        break;
    case 0xf800 >> 10:
        if (a == 0xf800) Z.bank = v & 7, bank_set();
        break;
    default: break;
    }
}

uint8_t arc_z80_cb_in(uint16_t p) { (void)p; return 0xff; }
void arc_z80_cb_out(uint16_t p, uint8_t v) { (void)p, (void)v; }
void arc_z80_cb_iff(z80_t *z) { (void)z; }

HOT static void run_to(uint32_t at) {
    while ((int32_t)(at - Z.now) > 0) {
        const int n = (int)(at - Z.now);
        run_for = n;
        const int left = z80_core_run(&cpu, n);
        const uint32_t ran = (uint32_t)(run_for - left);
        const uint64_t c = (uint64_t)ran * OPM_K + Z.opm_frac;
        Z.opm += (uint32_t)(c >> 32), Z.opm_frac = (uint32_t)c;
        Z.now += ran;
        run_for = 0, cpu.left = cpu.hold = 0;
    }
}

/* ---- the 68000's side ---- */

HOT void gx_sound_port(uint32_t at, unsigned port, uint8_t v) {
    run_to(at);
    Z.port[port] = v;
}
HOT uint8_t gx_sound_read(uint32_t at, unsigned port) {
    (void)port;
    run_to(at);
    return Z.port[2];
}
HOT void gx_sound_irq(uint32_t at) {
    run_to(at);
    cpu.irq = Z80_IRQ(0xff);
}
void gx_sound_volume(uint32_t at, unsigned on, unsigned v) {
    run_to(at);
    put(L_VOLUME, on & 3, v);
}
static uint32_t frame_samples;
HOT void gx_sound_frame(uint32_t cycles) {
    run_to(cycles);
    chip_sync();
    Z.now -= cycles;
    frame_samples = (Z.opm >> 6) - (Z.frame_at >> 6);
    Z.frame_at = Z.opm;
}

/* ---- the chips that sound ---- */

static struct {
    int32_t was[2], now[2];          /* the 054539's last two samples */
    int32_t gain[2];                 /* of 4096: the 054321's, left and right */
    uint32_t phase;                  /* of 125: from the one to the other */
} P;
static k054539_t chip;
static int16_t echo[K054539_ECHO] ARC_COLD_BSS;
static uint32_t voices = ~0u;
static unsigned a_pos;     /* samples of the frame at q_head made */
#define MIX_FM 51                    /* of 256 */

static void player_reset(void) {
    opm_reset();
    k054539_reset(&chip, SAMPLES_SIZE);
    memset(echo, 0, sizeof echo);
    memset(&P, 0, sizeof P);
}

HOT static void apply(uint32_t e) {
    switch (e >> 18 & 3) {
    case L_OPM: opm_write((uint8_t)(e >> 8), (uint8_t)e); break;
    case L_K054539: k054539_write(&chip, e >> 8 & 0x3ff, (uint8_t)e); break;
    case L_VOLUME: {
        const int32_t g = (int32_t)(powf(2.0f, ((float)(e & 0xff) - 40.0f) / 10.0f) * 4096.0f * MIX_ALL);
        P.gain[0] = e >> 8 & 2 ? g : 0, P.gain[1] = e >> 8 & 1 ? g : 0;
        break;
    }
    case L_RESET: player_reset(); break;
    }
}

bool gx_audio_begin(void) {
    if (q_tail - q_head >= FRAMES) return false;
    queue[q_tail % FRAMES].end = log_put;
    queue[q_tail % FRAMES].samples = frame_samples;
    machine_barrier();
    q_tail = q_tail + 1;
    return true;
}

static inline int16_t clamp(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }

HOT int gx_audio(int16_t *lr, int max) {
    if (q_head == q_tail) return 0;
    machine_barrier();
    const uint32_t end = queue[q_head % FRAMES].end;
    const unsigned total = queue[q_head % FRAMES].samples;
    int n = 0;
    uint32_t h = log_head;
    for (; n < max && a_pos < total; n++, a_pos++) {
        for (; h != end && log_buf[h % LOG_N] >> 20 <= a_pos; h++) apply(log_buf[h % LOG_N]);
        int32_t fm[2];
        opm_generate(fm, 1);
        P.phase += 96;                       /* 48000 to 62500 */
        if (P.phase >= 125) {
            P.phase -= 125;
            P.was[0] = P.now[0], P.was[1] = P.now[1];
            k054539_sample(&chip, gx_rom[R_SAMPLES], echo, P.now);
        }
        const int32_t f = (int32_t)(P.phase * 131) >> 6;      /* of 256 */
        for (int i = 0; i < 2; i++) {        /* both the other way round on the board */
            int32_t v = voices & 1 ? fm[!i] * MIX_FM / 256 : 0;
            if (voices & 2) v += P.was[!i] + (((P.now[!i] - P.was[!i]) * f) >> 8);
            lr[2 * n + i] = clamp((v >> 2) * P.gain[i] >> 10);
        }
    }
    if (a_pos >= total && n < max) {   /* the frame's end: the last instruction's writes too */
        for (; h != end; h++) apply(log_buf[h % LOG_N]);
        a_pos = 0;
        machine_barrier();
        log_head = h;
        q_head = q_head + 1;
    } else {
        log_head = h;
    }
    return n;
}

void gx_set_voices(uint32_t on) { voices = on; }

/* ---- */

void gx_sound_init(void) {
    for (int i = 0; i < 16; i++) arc_z80_rpage[i] = gx_rom[R_Z80] + i * 0x800;
    for (int i = 0; i < 4; i++) arc_z80_rpage[24 + i] = arc_z80_wpage[24 + i] = gx_z80_ram + i * 0x800;
    bank_set();
    player_reset();
}

void gx_sound_reset(void) {
    z80_core_reset(&cpu);
    cpu.irq_once = 1;
    memset(&Z, 0, sizeof Z);
    memset(gx_z80_ram, 0, 0x2000);
    opm_bus_reset(&opm);
    k054539_reset(&bus, SAMPLES_SIZE);
    bank_set();
    put(L_RESET, 0, 0);
}

/* ---- save states (with the player's queue empty) ---- */

static uint8_t opm_saved[2048] ARC_COLD_BSS;

int gx_sound_blocks(machine_block_t *b) {
    int n = 0;
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(cpu); B(Z); B(opm); B(bus); B(chip); B(P); B(echo); B(opm_saved);
#undef B
    return n;
}

void gx_sound_saving(void) {
    memset(opm_saved, 0, sizeof opm_saved);
    if (opm_state_size() <= sizeof opm_saved) opm_state(opm_saved, true);
}

void gx_sound_loaded(void) {
    opm_state(opm_saved, false);
    bank_set();
}
