/*
 * frank-arcade — CPS-1's sound: a Z80 with a YM2151 and an MSM6295.
 *
 * As TMNT's (tmnt_sound.c): the Z80 runs a frame after the 68000, from a list
 * of what was written to its latches; it sees the chips' timers, interrupts
 * and flags only, and what it writes to them is logged with the sample it
 * comes before, for cps1_audio() to play - on the board, on core 1.
 *
 * After MAME's cps1.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps1.h"

#include "cores/oki/okim6295.h"
#include "cores/ymfm/opm.h"
#include "cores/z80/z80_core.h"

#define HOT ARC_HOT("cps1_sound")

#define Z80_HZ 3579545u
#define OKI_HZ 1000000u

static const uint8_t *z_rom, *oki_rom;
static z80_t cpu;
static uint8_t z_ram[0x800];
uint8_t *arc_z80_rpage[32], *arc_z80_wpage[32];

static struct {
    uint32_t now;          /* the Z80's clock at the run's start */
    uint32_t frame_at;     /* at the frame's */
    uint32_t frac;         /* 68000 cycles to Z80 ones: the rest */
    uint32_t oki_at, oki_frac;
    uint8_t latch[2], bank, pin7;
} Z;
static opm_bus_t opm;
static okim6295_t oki_bus;
static int run_for;

HOT static uint32_t z_now(void) { return Z.now + (uint32_t)(run_for - (cpu.left + cpu.hold)); }
HOT static void irq(uint32_t now) { cpu.irq = opm_bus_irq(&opm, now) ? Z80_IRQ(0xff) : Z80_IRQ_NONE; }

/* ---- the log: sample << 20 | kind << 16 | register << 8 | value ---- */

enum { L_OPM, L_OKI, L_PIN7, L_RESET };
#define LOG_N 2048u
#define FRAMES 4u
static uint32_t log_buf[LOG_N];
static volatile uint32_t log_head;             /* the player's */
static uint32_t log_put, log_lost;
static struct { uint32_t end; uint16_t samples; } queue[FRAMES];
static volatile uint32_t q_head, q_tail;
static uint16_t frame_samples;

HOT static void put(unsigned kind, unsigned reg, unsigned v) {
    uint32_t s = (z_now() >> 6) - (Z.frame_at >> 6);
    if (s > 0xfff) s = 0xfff;
    if (log_put - log_head >= LOG_N) {
        log_lost++;
        return;
    }
    log_buf[log_put++ % LOG_N] = s << 20 | kind << 16 | reg << 8 | v;
}

/* the MSM6295 as the Z80 sees it, up to now */
static void oki_sync(void) {
    const uint32_t now = z_now(), per = Z80_HZ / 1000 * (Z.pin7 ? 132u : 165u);   /* Z80 clocks * 1000 to a sample */
    const uint64_t c = (uint64_t)(now - Z.oki_at) * 1000u + Z.oki_frac;
    Z.oki_at = now;
    Z.oki_frac = (uint32_t)(c % per);
    okim6295_pass(&oki_bus, (uint32_t)(c / per));
}

static void bank(void) {
    for (int i = 0; i < 8; i++) arc_z80_rpage[16 + i] = (uint8_t *)(uintptr_t)z_rom + 0x8000 + (Z.bank & 1) * 0x4000 + i * 0x800;
}

HOT uint8_t arc_z80_cb_read(uint16_t a) {
    switch (a) {
    case 0xf001: return opm_bus_status(&opm, z_now());
    case 0xf002: oki_sync(); return okim6295_status(&oki_bus);
    case 0xf008: return Z.latch[0];
    case 0xf00a: return Z.latch[1];
    default: return 0xff;
    }
}

HOT void arc_z80_cb_write(uint16_t a, uint8_t v) {
    switch (a) {
    case 0xf000: opm.address = v; break;
    case 0xf001:
        put(L_OPM, opm.address, v);
        opm_bus_data(&opm, z_now(), v);
        if (opm.address == 0x14) {     /* the timers: when the next one is over has changed */
            irq(z_now());
            run_for -= cpu.left + cpu.hold;
            cpu.left = cpu.hold = 0;
        }
        break;
    case 0xf002:
        oki_sync();
        okim6295_write(&oki_bus, v);
        put(L_OKI, 0, v);
        break;
    case 0xf004:
        Z.bank = v & 1;
        bank();
        break;
    case 0xf006:
        oki_sync();
        Z.pin7 = v & 1;
        put(L_PIN7, 0, v & 1);
        break;
    default: break;
    }
}

uint8_t arc_z80_cb_in(uint16_t p) { (void)p; return 0xff; }
void arc_z80_cb_out(uint16_t p, uint8_t v) { (void)p, (void)v; }
void arc_z80_cb_iff(z80_t *z) { (void)z; }

/* ---- what the 68000 does to it ---- */

#define EVENTS 64
static struct { uint32_t at; uint8_t which, v; } ev[EVENTS];
static int n_ev;

void cps1_sound_latch(uint32_t at, int which, uint8_t v) {
    if (n_ev && ev[n_ev - 1].which == which && ev[n_ev - 1].v == v) return;   /* (written over and over) */
    if (n_ev == EVENTS) n_ev--;
    ev[n_ev].at = at, ev[n_ev].which = (uint8_t)which, ev[n_ev++].v = v;
}

HOT static void run_to(uint32_t z) {
    for (int32_t n; (n = (int32_t)(z - Z.now)) > 0; ) {
        run_for = (int)opm_bus_next(&opm, Z.now, (uint32_t)n);
        const int left = z80_core_run(&cpu, run_for);
        Z.now += (uint32_t)(run_for - left);
        run_for = 0, cpu.left = cpu.hold = 0;
        irq(Z.now);
    }
}

HOT void cps1_sound_frame(uint32_t cycles) {
    const uint32_t exact = Z.frame_at;   /* the frame's start; the Z80 may be past it by an instruction */
    for (int i = 0; i < n_ev; i++) {
        run_to(exact + (uint32_t)(((uint64_t)ev[i].at * Z80_HZ + Z.frac) / M68K_HZ));
        Z.latch[ev[i].which] = ev[i].v;
    }
    n_ev = 0;
    const uint64_t c = (uint64_t)cycles * Z80_HZ + Z.frac;
    const uint32_t end = exact + (uint32_t)(c / M68K_HZ);
    run_to(end);
    Z.frac = (uint32_t)(c % M68K_HZ);
    frame_samples = (uint16_t)((end >> 6) - (Z.frame_at >> 6));
    Z.frame_at = end;
}

/* ---- the chips that sound ---- */

static okim6295_t oki;
static struct {
    uint32_t at, step;     /* between the MSM6295's last sample and its next, of 65536 */
    int32_t a, b;
} P;
static uint32_t voices = ~0u;
static unsigned a_pos;     /* samples of the frame at q_head made */

static void pin7(int v) { P.step = (uint32_t)(((uint64_t)OKI_HZ * 64 << 16) / Z80_HZ / (v ? 132 : 165)); }

static void player_reset(void) {
    opm_reset();
    okim6295_reset(&oki, oki_rom);
    memset(&P, 0, sizeof P);
    pin7(1);
}

HOT static void apply(uint32_t e) {
    const uint8_t v = (uint8_t)e;
    switch (e >> 16 & 15) {
    case L_OPM: opm_write((uint8_t)(e >> 8), v); break;
    case L_OKI: okim6295_write(&oki, v); break;
    case L_PIN7: pin7(v); break;
    case L_RESET: player_reset(); break;
    }
}

bool cps1_audio_begin(void) {
    if (q_tail - q_head >= FRAMES) return false;
    queue[q_tail % FRAMES].end = log_put;
    queue[q_tail % FRAMES].samples = frame_samples;
    machine_barrier();
    q_tail = q_tail + 1;
    return true;
}

HOT int cps1_audio(int16_t *lr, int max) {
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
        if (voices & 1) sum += (fm[0] + fm[1]) * 90;                                  /* 0.35 each, of 256 */
        P.at += P.step;
        if (P.at >> 16) P.at &= 0xffff, P.a = P.b, P.b = okim6295_sample(&oki);
        if (voices & 2) sum += (P.a + ((P.b - P.a) >> 4) * (int32_t)(P.at >> 4) / 256) / 2 * 77;   /* 0.30 */
        sum >>= 8;
        lr[2 * n] = lr[2 * n + 1] = (int16_t)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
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

void cps1_set_voices(uint32_t on) { voices = on; }

/* ---- */

void cps1_sound_init(const uint8_t *z80, const uint8_t *samples) {
    z_rom = z80, oki_rom = samples;
    for (int i = 0; i < 16; i++) arc_z80_rpage[i] = (uint8_t *)(uintptr_t)z_rom + i * 0x800;
    arc_z80_rpage[26] = arc_z80_wpage[26] = z_ram;
    player_reset();
}

void cps1_sound_reset(void) {
    cpu.irq_once = 0;
    z80_core_reset(&cpu);
    cpu.irq_once = 0;
    memset(&Z, 0, sizeof Z);
    Z.pin7 = 1;
    memset(z_ram, 0, sizeof z_ram);
    bank();
    opm_bus_reset(&opm);
    okim6295_reset(&oki_bus, oki_rom);
    n_ev = 0;
    put(L_RESET, 0, 0);
}

/* ---- save states (with the player's queue empty) ---- */

static uint8_t opm_saved[2048] ARC_COLD_BSS;

int cps1_sound_blocks(machine_block_t *b) {
    int n = 0;
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(cpu); B(z_ram); B(Z); B(opm); B(oki_bus); B(oki); B(P); B(opm_saved);
#undef B
    return n;
}

void cps1_sound_saving(void) {
    memset(opm_saved, 0, sizeof opm_saved);
    if (opm_state_size() <= sizeof opm_saved) opm_state(opm_saved, true);
}

void cps1_sound_loaded(void) {
    opm_state(opm_saved, false);
    oki_bus.rom = oki.rom = oki_rom;
    bank();
}
