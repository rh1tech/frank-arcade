/*
 * frank-arcade — GX063's sound: a Z80 with a YM2151 and a 053260.
 *
 * The Z80 is run up to the 68000 whenever the one looks at the other. It
 * needs of the chips their timers, flags and what plays only (opm_bus, a
 * 053260 of its own): what it writes to them is logged with the sample it
 * comes before, and gx_audio() plays the log on the chips that sound - on the
 * board, on core 1.
 *
 * The 053260 pulls the Z80's NMI once a sample, if the last one was answered.
 *
 * After MAME's tmnt2.cpp (Nicola Salmoria and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "cores/konami/k053260.h"
#include "cores/ymfm/opm.h"
#include "cores/z80/z80_core.h"
#include "gx063.h"

#define HOT ARC_HOT("gx_sound")

#define OPM_K 1921753589ull          /* the chips' clocks to a Z80 cycle: 3579545 / 8000000 * 2^32 */

static z80_t cpu;
static uint8_t z_ram[0x800];
uint8_t *arc_z80_rpage[32], *arc_z80_wpage[32];

static struct {
    uint32_t now;                    /* the Z80's cycles into the frame, at the run's start */
    uint32_t opm, opm_frac;          /* the chips' clock then */
    uint32_t frame_at;               /* and at the frame's start */
    uint32_t nmi_at;                 /* the next NMI, if armed */
    uint32_t chip_at;                /* the 053260's samples passed */
    uint8_t armed, irq;              /* irq: an interrupt waits for an NMI to be taken first */
} Z;
static opm_bus_t opm;
static k053260_t bus;
static int run_for;

HOT static uint32_t opm_now(void) {
    const uint32_t c = (uint32_t)(run_for - (cpu.left + cpu.hold));
    return Z.opm + (uint32_t)(((uint64_t)c * OPM_K + Z.opm_frac) >> 32);
}

/* ---- the log: sample << 20 | kind << 16 | register << 8 | value ---- */

enum { L_OPM, L_K053260, L_RESET };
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
    log_buf[log_put++ % LOG_N] = s << 20 | kind << 16 | reg << 8 | v;
}

/* the 053260 as the Z80 sees it, up to now */
HOT static void chip_sync(void) {
    const uint32_t s = opm_now() >> 6;
    k053260_pass(&bus, s - Z.chip_at);
    Z.chip_at = s;
}

HOT uint8_t arc_z80_cb_read(uint16_t a) {
    switch (a >> 9) {
    case 0xf800 >> 9: return a & 1 ? opm_bus_status(&opm, opm_now()) : 0xff;
    case 0xfa00 >> 9:
        if ((a & 0x3f) == 0x29) chip_sync();
        return k053260_read(&bus, a);
    default: return 0xff;
    }
}

HOT void arc_z80_cb_write(uint16_t a, uint8_t v) {
    switch (a >> 9) {
    case 0xf800 >> 9:
        if (a & 1) {
            put(L_OPM, opm.address, v);
            opm_bus_data(&opm, opm_now(), v);
        } else {
            opm.address = v;
        }
        break;
    case 0xfa00 >> 9:
        a &= 0x3f;
        if (a >= 8) {
            chip_sync();
            put(L_K053260, a, v);
        }
        k053260_write(&bus, a, v);
        break;
    case 0xfc00 >> 9:                /* the next sample's NMI, but not before the HALT that comes after this instruction */
        Z.nmi_at = ((opm_now() + 8) | 63) + 1;
        Z.armed = 1;
        run_for -= cpu.left + cpu.hold;
        cpu.left = cpu.hold = 0;
        break;
    default: break;
    }
}

uint8_t arc_z80_cb_in(uint16_t p) { (void)p; return 0xff; }
void arc_z80_cb_out(uint16_t p, uint8_t v) { (void)p, (void)v; }
void arc_z80_cb_iff(z80_t *z) { (void)z; }

HOT static void run_to(uint32_t at) {
    while ((int32_t)(at - Z.now) > 0) {
        int n = (int)(at - Z.now);
        if (Z.armed) {
            const int32_t w = (int32_t)(Z.nmi_at - Z.opm);
            if (w <= 0) {
                Z.armed = 0;
                if (cpu.irq != Z80_IRQ_NONE && cpu.irq != Z80_IRQ_NMI) Z.irq = 1;
                cpu.irq = Z80_IRQ_NMI;
            } else {
                const int c = (int)((float)w * 2.2349209f) + 1;     /* 8000000 / 3579545 */
                if (c < n) n = c;
            }
        }
        if (Z.irq) {
            if (cpu.irq == Z80_IRQ_NONE) cpu.irq = Z80_IRQ(0xff), Z.irq = 0;
            else if (n > 40) n = 40;
        }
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
    bus.port[port] = v;
}
HOT uint8_t gx_sound_read(uint32_t at, unsigned port) {
    run_to(at);
    return bus.port[2 + port];
}
HOT void gx_sound_irq(uint32_t at) {
    run_to(at);
    if (cpu.irq == Z80_IRQ_NMI) Z.irq = 1;
    else cpu.irq = Z80_IRQ(0xff);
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

static k053260_t chip;
static uint32_t voices = ~0u;
static unsigned a_pos;     /* samples of the frame at q_head made */
#define MIX_FM 176                   /* of 256 */

static void player_reset(void) {
    opm_reset();
    k053260_reset(&chip, gx_rom[R_SAMPLES], SAMPLES_SIZE);
}

HOT static void apply(uint32_t e) {
    switch (e >> 16 & 15) {
    case L_OPM: opm_write((uint8_t)(e >> 8), (uint8_t)e); break;
    case L_K053260: k053260_write(&chip, e >> 8 & 0xff, (uint8_t)e); break;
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
        int32_t fm[2], k[2] = {0, 0};
        opm_generate(fm, 1);
        if (!(voices & 1)) fm[0] = fm[1] = 0;
        k053260_sample(&chip, k);
        if (!(voices & 2)) k[0] = k[1] = 0;
        for (int i = 0; i < 2; i++) lr[2 * n + i] = clamp((fm[i] * MIX_FM + k[i] * (MIX_FM * MIX_K053260 / 100)) >> 8);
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
    for (int i = 0; i < 30; i++) arc_z80_rpage[i] = gx_rom[R_Z80] + i * 0x800;
    arc_z80_rpage[30] = arc_z80_wpage[30] = z_ram;
    player_reset();
}

void gx_sound_reset(void) {
    z80_core_reset(&cpu);
    cpu.irq_once = 1;
    memset(&Z, 0, sizeof Z);
    memset(z_ram, 0, sizeof z_ram);
    opm_bus_reset(&opm);
    k053260_reset(&bus, gx_rom[R_SAMPLES], SAMPLES_SIZE);
    Z.nmi_at = 64, Z.armed = 1;
    put(L_RESET, 0, 0);
}

/* ---- save states (with the player's queue empty) ---- */

static uint8_t opm_saved[2048] ARC_COLD_BSS;

int gx_sound_blocks(machine_block_t *b) {
    int n = 0;
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(cpu); B(z_ram); B(Z); B(opm); B(bus); B(chip); B(opm_saved);
#undef B
    return n;
}

void gx_sound_saving(void) {
    memset(opm_saved, 0, sizeof opm_saved);
    if (opm_state_size() <= sizeof opm_saved) opm_state(opm_saved, true);
}

void gx_sound_loaded(void) {
    opm_state(opm_saved, false);
    bus.rom = chip.rom = gx_rom[R_SAMPLES];
}
