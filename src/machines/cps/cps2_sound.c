/*
 * frank-arcade — CPS-2's sound, and the last CPS-1 games': a Z80 and Capcom's
 * QSound (qsound.h).
 *
 * The 68000 and the Z80 talk through a RAM they share, both ways, so the Z80
 * is brought up to the 68000's time whenever that one looks there, and to the
 * frame's end. What it writes to the QSound is logged with the sample it comes
 * before, for cps2_audio() to play - on the board, on core 1.
 *
 * After MAME's cps2.cpp and cps1.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "cps_qsound.h"

#include "cores/qsound/qsound.h"
#include "cores/z80/z80_core.h"

#define HOT ARC_HOT("cps2_sound")

#define PERIOD 32000u          /* the Z80's interrupt: 250 Hz of its 8 MHz */
#define PER 1664u              /* 5 samples are so many of its cycles */

static const uint8_t *z_rom;
static uint8_t *z_none;        /* no ROM there: zeros */
static z80_t cpu;
#define z_ram cps2_z_ram
uint8_t cps2_z_ram[0x1000];
uint8_t cps2_shared[0x1000];
uint8_t *arc_z80_rpage[32], *arc_z80_wpage[32];
#ifdef ARC_Z80_SPLIT
uint8_t *arc_z80_opage[32];
#endif

static struct {
    uint32_t now;              /* the Z80's clock at the run's start, from the frame's start on */
    uint32_t next_irq;
    uint32_t frac;             /* the frame's start past a sample's: fifths of a cycle */
    uint32_t base;             /* samples before the frame */
    uint32_t wrote;            /* the sample the last write to the QSound came before */
    uint16_t data;
    uint8_t bank, held;
} Z;
static int run_for;

HOT static uint32_t z_now(void) { return Z.now + (uint32_t)(run_for - (cpu.left + cpu.hold)); }
HOT static uint32_t sample_at(uint32_t t) { return (t * 5 + Z.frac) / PER; }

/* ---- the log ---- */

typedef struct { uint16_t s, v; uint8_t reg, reset; } entry_t;
#define LOG_N 1024u
#define FRAMES 4u
static entry_t log_buf[LOG_N];
static volatile uint32_t log_head;             /* the player's */
static uint32_t log_put, log_lost;
static struct { uint32_t end; uint16_t samples; } queue[FRAMES];
static volatile uint32_t q_head, q_tail;
static uint16_t frame_samples;

HOT static void put(unsigned reg, unsigned v, bool reset) {
    if (log_put - log_head >= LOG_N) {
        log_lost++;
        return;
    }
    log_buf[log_put++ % LOG_N] = (entry_t){(uint16_t)sample_at(z_now()), (uint16_t)v, (uint8_t)reg, reset};
}

static void bank(void) {
    for (unsigned i = 0; i < 8; i++)
        arc_z80_rpage[16 + i] = Z.bank < (Z80_SIZE - 0x8000) / 0x4000 ? (uint8_t *)(uintptr_t)z_rom + 0x8000 + Z.bank * 0x4000 + i * 0x800 : z_none;
#ifdef ARC_Z80_SPLIT
    memcpy(arc_z80_opage + 16, arc_z80_rpage + 16, 16 * sizeof *arc_z80_rpage);
#endif
}
#ifdef ARC_Z80_SPLIT
void cps2_sound_opcodes(const uint8_t *op) {
    for (int i = 0; i < 16; i++) arc_z80_opage[i] = (uint8_t *)(uintptr_t)op + i * 0x800;
}
#endif

HOT uint8_t arc_z80_cb_read(uint16_t a) {
    if (a == 0xd007) return Z.base + sample_at(z_now()) != Z.wrote ? 0x80 : 0;
    return 0xff;
}

HOT void arc_z80_cb_write(uint16_t a, uint8_t v) {
    switch (a) {
    case 0xd000: Z.data = (uint16_t)((Z.data & 0xff) | v << 8); break;
    case 0xd001: Z.data = (uint16_t)((Z.data & 0xff00) | v); break;
    case 0xd002:
        put(v, Z.data, false);
        Z.wrote = Z.base + sample_at(z_now());
        break;
    case 0xd003:
        Z.bank = v & 15;
        bank();
        break;
    default: break;
    }
}

uint8_t arc_z80_cb_in(uint16_t p) { (void)p; return 0xff; }
void arc_z80_cb_out(uint16_t p, uint8_t v) { (void)p, (void)v; }
void arc_z80_cb_iff(z80_t *z) { (void)z; }

HOT static void run_to(uint32_t z) {
    for (int32_t n; (n = (int32_t)(z - Z.now)) > 0; ) {
        if (Z.now >= Z.next_irq) {
            Z.next_irq += PERIOD;
            if (!Z.held) cpu.irq = Z80_IRQ(0xff);
        }
        if (Z.next_irq - Z.now < (uint32_t)n) n = (int32_t)(Z.next_irq - Z.now);
        if (Z.held) {
            Z.now += (uint32_t)n;
            continue;
        }
        run_for = n;
        const int left = z80_core_run(&cpu, run_for);
        Z.now += (uint32_t)(run_for - left);
        run_for = 0, cpu.left = cpu.hold = 0;
    }
}

HOT void cps2_sound_to(uint32_t at) { run_to(Z80_AT(at)); }

void cps2_sound_hold(uint32_t at, bool reset) {
    if (reset == Z.held) return;
    cps2_sound_to(at);
    Z.held = reset;
    if (reset) z80_core_reset(&cpu), cpu.irq_once = 1;
}

HOT void cps2_sound_frame(uint32_t cycles) {
    const uint32_t end = Z80_AT(cycles), n = sample_at(end);
    run_to(end);
    frame_samples = (uint16_t)n;
    Z.frac = end * 5 + Z.frac - n * PER;
    Z.base += n;
    Z.now -= end, Z.next_irq -= end;
}

/* ---- the chip ---- */

static qsound_t qs;
static unsigned a_pos;     /* samples of the frame at q_head made */

bool cps2_audio_begin(void) {
    if (q_tail - q_head >= FRAMES) return false;
    queue[q_tail % FRAMES].end = log_put;
    queue[q_tail % FRAMES].samples = frame_samples;
    machine_barrier();
    q_tail = q_tail + 1;
    return true;
}

HOT static void apply(const entry_t *e) {
    if (e->reset) qsound_reset(&qs);
    else qsound_write(&qs, e->reg, e->v);
}

HOT int cps2_audio(int16_t *lr, int max) {
    if (q_head == q_tail) return 0;
    machine_barrier();
    const uint32_t end = queue[q_head % FRAMES].end;
    const unsigned total = queue[q_head % FRAMES].samples;
    int n = 0;
    uint32_t h = log_head;
    for (; n < max && a_pos < total; n++, a_pos++) {
        for (; h != end && log_buf[h % LOG_N].s <= a_pos; h++) apply(&log_buf[h % LOG_N]);
        qsound_sample(&qs, lr + 2 * n);
    }
    if (a_pos >= total && n < max) {   /* the frame's end: the last instruction's writes too */
        for (; h != end; h++) apply(&log_buf[h % LOG_N]);
        a_pos = 0;
        machine_barrier();
        log_head = h;
        q_head = q_head + 1;
    } else {
        log_head = h;
    }
    return n;
}

void cps2_set_voices(uint32_t on) { qs.mute = (uint8_t)~on; }

/* ---- */

void cps2_sound_init(const uint8_t *z80, const uint8_t *samples, uint32_t samples_size, uint16_t *dsp, bool have_dsp) {
    static uint8_t none[0x800] ARC_COLD_BSS;
    z_rom = z80, z_none = none;
    for (int i = 0; i < 16; i++) arc_z80_rpage[i] = (uint8_t *)(uintptr_t)z_rom + i * 0x800;
    for (int i = 0; i < 2; i++) {
        arc_z80_rpage[24 + i] = arc_z80_wpage[24 + i] = cps2_shared + i * 0x800;
        arc_z80_rpage[30 + i] = arc_z80_wpage[30 + i] = z_ram + i * 0x800;
    }
    qsound_init(&qs, samples, samples_size, dsp, have_dsp);   /* (samples NULL: packed ones) */
}

void cps2_sound_reset(void) {
    z80_core_reset(&cpu);
    cpu.irq_once = 1;
    memset(&Z, 0, sizeof Z);
    Z.next_irq = PERIOD, Z.wrote = ~0u;
    memset(z_ram, 0, sizeof z_ram);
    memset(cps2_shared, 0, sizeof cps2_shared);
    bank();
    put(0, 0, true);
}

/* ---- save states (with the player's queue empty) ---- */

int cps2_sound_blocks(machine_block_t *b) {
    int n = 0;
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(cpu); B(z_ram); B(cps2_shared); B(Z); B(qs);
#undef B
    return n;
}

void cps2_sound_loaded(void) {
    qsound_loaded(&qs);
    bank();
}
