/*
 * frank-arcade — 1942's and 1943's sound: a Z80 with two AY-3-8910s, or two
 * YM2203s (each three FM channels and an AY).
 *
 * As TMNT's: the Z80 runs a frame at once from a list of what the main CPU
 * did to it, what it writes to the chips is logged with the sample it comes
 * before, and cap8_audio() plays the log, on the board's core 1.
 *
 * After MAME's 1942.cpp and 1943.cpp (BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "cap8.h"
#include "cores/ssg/ssg.h"
#include "cores/z80/z80_core.h"
#if !GAME_1942
#include "cores/ymfm/opn.h"
#endif

#define HOT ARC_HOT("cap8_sound")

extern uint8_t *arc_z80_rpage[32], *arc_z80_wpage[32];

/* ---- the Z80: 3 MHz; a sample each 64 clocks ---- */

static z80_t cpu;
static int run_for;
static struct {
    uint32_t now, frame_at;     /* its clock at the run's start, at the frame's */
    uint8_t latch[2], address[2];
    uint8_t held;
} Z;

HOT static uint32_t z_now(void) { return Z.now + (uint32_t)(run_for - (cpu.left + cpu.hold)); }

/* the log: sample << 20 | chip << 16 | register << 8 | value */
#define L_RESET 15u
#define LOG_N 2048u
#define FRAMES 4u
static uint32_t log_buf[LOG_N];
static volatile uint32_t log_head;
static uint32_t log_put;
static struct { uint32_t end; uint16_t samples; } queue[FRAMES];
static volatile uint32_t q_head, q_tail;
static uint16_t frame_samples;

HOT static void put(unsigned chip, unsigned reg, unsigned v) {
    uint32_t s = (z_now() >> 6) - (Z.frame_at >> 6);
    if (s > 0xfff) s = 0xfff;
    if (log_put - log_head < LOG_N) log_buf[log_put++ % LOG_N] = s << 20 | chip << 16 | reg << 8 | v;
}

HOT uint8_t cap8_sound_read(uint16_t a) {
#if GAME_1942
    if (a >> 12 == 6) return Z.latch[a & 1];
#else
    if (a == 0xc800) return Z.latch[0];
    if (a == 0xd800) return 0xff;   /* the 8751's other port, never written */
#endif
    return 0;
}

HOT void cap8_sound_write(uint16_t a, uint8_t v) {
#if GAME_1942
    if (a >> 12 != 8 && a >> 12 != 12) return;
    const unsigned c = a >> 12 == 12;
#else
    if (a < 0xe000 || a > 0xe003) return;
    const unsigned c = a >> 1 & 1;
#endif
    if (!(a & 1)) Z.address[c] = v;
    else put(c, Z.address[c], v);
}

/* ---- what the main CPU does to it ---- */

#define EVENTS 64
enum { E_IRQ = 0x200, E_HOLD, E_GO };   /* under those: a latch, << 8, and its value */
static struct { uint32_t at; uint16_t v; } ev[EVENTS];
static int n_ev;

HOT static void event(uint32_t at, unsigned v) {
    if (n_ev == EVENTS) n_ev--;
    ev[n_ev].at = at, ev[n_ev++].v = (uint16_t)v;
}
HOT void cap8_sound_latch(uint32_t at, int n, uint8_t v) { event(at, (unsigned)n << 8 | v); }
void cap8_sound_irq(uint32_t at) { event(at, E_IRQ); }
void cap8_sound_hold(uint32_t at, bool on) { event(at, on ? E_HOLD : E_GO); }

HOT static void run_to(uint32_t z) {
    const int32_t n = (int32_t)(z - Z.now);
    if (n <= 0) return;
    if (Z.held) {
        Z.now = z;
        return;
    }
    run_for = n;
    const int left = z80_core_run(&cpu, n);
    Z.now += (uint32_t)(n - left);
    run_for = 0, cpu.left = cpu.hold = 0;
}

static void restart(void) {
    z80_core_reset(&cpu);
    cpu.irq_once = 1;
}

HOT void cap8_sound_frame(uint32_t clocks) {
    cap8_fast_t *f = cap8_f;
    memset(arc_z80_rpage, 0, sizeof arc_z80_rpage);
    memset(arc_z80_wpage, 0, sizeof arc_z80_wpage);
    for (unsigned i = 0; i < (GAME_1942 ? 8 : 16); i++) arc_z80_rpage[i] = f->sound_rom + i * 0x800;
    arc_z80_rpage[GAME_1942 ? 8 : 24] = arc_z80_wpage[GAME_1942 ? 8 : 24] = f->sound_ram;

    const uint32_t start = Z.frame_at, end = start + clocks;
    for (int i = 0; i < n_ev; i++) {
        run_to(start + ev[i].at);
        switch (ev[i].v) {
        case E_IRQ: if (!Z.held) cpu.irq = Z80_IRQ(0xff); break;
        case E_HOLD: Z.held = 1; break;
        case E_GO: Z.held = 0, restart(); break;
        default: Z.latch[ev[i].v >> 8] = (uint8_t)ev[i].v; break;
        }
    }
    n_ev = 0;
    run_to(end);
    frame_samples = (uint16_t)((end >> 6) - (start >> 6));
    Z.frame_at = end;
}

/* ---- the chips ---- */

static ssg_t ssg[2];
static struct {
    int32_t was, is;       /* the FM's two samples around now */
    int32_t phase;         /* ninths between them */
    int32_t dc;            /* 16.8: what the output's capacitor holds */
} P;
static uint32_t voices = ~0u;
static unsigned a_pos;     /* samples of the frame at q_head made */

static void player_reset(void) {
    ssg_reset(&ssg[0]);
    ssg_reset(&ssg[1]);
    memset(&P, 0, sizeof P);
#if !GAME_1942
    opn_reset();
#endif
}

HOT static void apply(uint32_t e) {
    const unsigned c = e >> 16 & 15, r = e >> 8 & 0xff;
    if (c == L_RESET) player_reset();
    else if (r < 16) ssg_write(&ssg[c], r, (uint8_t)e);
#if !GAME_1942
    else opn_write((int)c, (uint8_t)r, (uint8_t)e);
#endif
}

bool cap8_audio_begin(void) {
    if (q_tail - q_head >= FRAMES) return false;
    queue[q_tail % FRAMES].end = log_put;
    queue[q_tail % FRAMES].samples = frame_samples;
    machine_barrier();
    q_tail = q_tail + 1;
    return true;
}

HOT int cap8_audio(int16_t *lr, int max) {
    if (q_head == q_tail) return 0;
    machine_barrier();
    const uint32_t end = queue[q_head % FRAMES].end;
    const unsigned total = queue[q_head % FRAMES].samples;
    int n = 0;
    uint32_t h = log_head;
    for (; n < max && a_pos < total; n++, a_pos++) {
        for (; h != end && log_buf[h % LOG_N] >> 20 <= a_pos; h++) apply(log_buf[h % LOG_N]);
        int32_t sum = 0;
#if GAME_1942
        const int32_t a = ssg_run(&ssg[0], 4), b = ssg_run(&ssg[1], 4);
        if (voices & 1) sum += a * 21;
        if (voices & 2) sum += b * 21;                    /* 0.33 of each of the six, four steps a sample */
#else
        const int32_t a = ssg_run(&ssg[0], 2) + ssg_run(&ssg[1], 2);
        if (voices & 2) sum += a * 38;                    /* 0.30 of each, two steps */
        P.phase += 4;                                     /* the FM: a sample each 72 clocks, this one's 32 */
        if (P.phase >= 9) P.phase -= 9, P.was = P.is, P.is = opn_sample();
        if (voices & 1) sum += (P.was + (P.is - P.was) * P.phase / 9) * 51;   /* 0.20 */
#endif
        P.dc += (sum - P.dc) >> 10;                       /* 7 Hz and up */
        sum = (sum - P.dc) >> 8;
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

void cap8_set_voices(uint32_t on) { voices = on; }

/* ---- */

void cap8_sound_init(void) { player_reset(); }

void cap8_sound_reset(void) {
    memset(&Z, 0, sizeof Z);
    restart();
    n_ev = 0;
    put(L_RESET, 0, 0);
}

/* ---- save states (with the player's queue empty) ---- */

#if !GAME_1942
static uint8_t opn_saved[2048] ARC_COLD_BSS;
#endif

int cap8_sound_blocks(machine_block_t *b) {
    int n = 0;
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(cpu); B(Z); B(ssg); B(P);
#if !GAME_1942
    B(opn_saved);
#endif
#undef B
    return n;
}

void cap8_sound_saving(void) {
#if !GAME_1942
    memset(opn_saved, 0, sizeof opn_saved);
    if (opn_state_size() <= sizeof opn_saved) opn_state(opn_saved, true);
#endif
}

void cap8_sound_loaded(void) {
#if !GAME_1942
    opn_state(opn_saved, false);
#endif
}
