/*
 * frank-arcade — TMNT's sound: a Z80 with a YM2151, a 007232, a uPD7759 and
 * the title's music, a 20 kHz recording.
 *
 * Nothing goes back to the 68000, so the Z80 runs a whole frame after it, from
 * a list of when it was written to. The Z80 needs the chips' timers and busy
 * flags only (opm_bus, a uPD7759 of its own): what it writes to them is
 * logged with the sample it comes before, and tmnt_audio() plays the log on
 * the chips that sound - on the board, on core 1.
 *
 * After MAME's tmnt.cpp (Nicola Salmoria and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "cores/konami/k007232.h"
#include "cores/konami/upd7759.h"
#include "cores/ymfm/opm.h"
#include "cores/z80/z80_core.h"
#include "tmnt.h"

#define HOT ARC_HOT("tmnt_sound")

#define Z80_HZ 3579545u
#define M68K_HZ 8000000u
#define UPD_HZ 640000u
#define TITLE_HZ 20000u
#define TITLE_N 0x40000u

#ifdef PICO_ON_DEVICE
#include "hardware/sync.h"
#define BARRIER() __dmb()
#else
#define BARRIER() __sync_synchronize()
#endif

/* ---- the Z80 ---- */

static z80_t cpu;
static uint8_t z_ram[0x800];
uint8_t *arc_z80_rpage[32], *arc_z80_wpage[32];

static struct {
    uint32_t now;          /* the Z80's clock at the run's start */
    uint32_t frame_at;     /* at the frame's */
    uint32_t frac;         /* 68000 cycles to Z80 ones: the rest */
    uint32_t upd_at, upd_frac;
    uint8_t latch, sres, sounding;   /* sounding: the title's music */
    uint32_t title_end;
} Z;
static opm_bus_t opm;
static upd7759_t upd_bus;
static int run_for;

HOT static uint32_t z_now(void) { return Z.now + (uint32_t)(run_for - (cpu.left + cpu.hold)); }

/* ---- the log: sample << 20 | kind << 16 | register << 8 | value ---- */

enum { L_OPM, L_K007232, L_KSTART, L_UPD_PORT, L_UPD_START, L_UPD_RESET, L_TITLE, L_RESET };
#define LOG_N 2048u
#define FRAMES 4u
static uint32_t log_buf[LOG_N];
static volatile uint32_t log_head, log_tail;   /* the player's, the Z80's */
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

/* the uPD7759 as the Z80 sees it, up to now */
static void upd_sync(void) {
    const uint32_t now = z_now();
    const uint64_t c = (uint64_t)(now - Z.upd_at) * UPD_HZ + Z.upd_frac;
    Z.upd_at = now;
    Z.upd_frac = (uint32_t)(c % Z80_HZ);
    upd7759_run(&upd_bus, (int)(c / Z80_HZ));
}

HOT uint8_t arc_z80_cb_read(uint16_t a) {
    switch (a >> 12) {
    case 0x9: return Z.sres;
    case 0xa: return Z.latch;
    case 0xb:
        if (a == 0xb005 || a == 0xb00b) put(L_KSTART, a == 0xb00b, 0);
        return 0;
    case 0xc: return a & 1 ? opm_bus_status(&opm, z_now()) : 0xff;
    case 0xf: upd_sync(); return (uint8_t)upd7759_idle(&upd_bus);
    default: return 0;
    }
}

HOT void arc_z80_cb_write(uint16_t a, uint8_t v) {
    switch (a >> 12) {
    case 0x9:
        if ((v ^ Z.sres) & 2) {
            upd_sync();
            upd7759_reset_w(&upd_bus, v >> 1 & 1);
            put(L_UPD_RESET, 0, v >> 1 & 1);
        }
        if ((v ^ Z.sres) & 4 || v & 4) {   /* set again while it plays: nothing; once it is over: again */
            const bool over = (int32_t)(z_now() - Z.title_end) >= 0;
            if (!(v & 4)) {
                if (Z.sounding) put(L_TITLE, 0, 0);
                Z.sounding = 0;
            } else if (!Z.sounding || over) {
                Z.sounding = 1;
                Z.title_end = z_now() + (uint32_t)((uint64_t)TITLE_N * Z80_HZ / TITLE_HZ);
                put(L_TITLE, 0, 1);
            }
        }
        Z.sres = v;
        break;
    case 0xb:
        if (a <= 0xb00d) put(L_K007232, a & 15, v);
        break;
    case 0xc:
        if (a & 1) {
            put(L_OPM, opm.address, v);
            opm_bus_data(&opm, z_now(), v);
        } else {
            opm.address = v;
        }
        break;
    case 0xd:
        upd_sync();
        upd7759_port_w(&upd_bus, v);
        put(L_UPD_PORT, 0, v);
        break;
    case 0xe:
        upd_sync();
        upd7759_start_w(&upd_bus, !(v & 1));
        put(L_UPD_START, 0, !(v & 1));
        break;
    default: break;
    }
}

uint8_t arc_z80_cb_in(uint16_t p) { (void)p; return 0xff; }
void arc_z80_cb_out(uint16_t p, uint8_t v) { (void)p, (void)v; }
void arc_z80_cb_iff(z80_t *z) { (void)z; }

/* ---- what the 68000 does to it ---- */

#define EVENTS 32
static struct { uint32_t at; int16_t v; } ev[EVENTS];   /* v: the latch's value, -1 an interrupt */
static int n_ev;

static void event(uint32_t at, int v) {
    if (n_ev < EVENTS) ev[n_ev].at = at, ev[n_ev++].v = (int16_t)v;
    else if (v < 0) ev[EVENTS - 1].v = -1;
}
void tmnt_sound_latch(uint32_t at, uint8_t v) { event(at, v); }
void tmnt_sound_irq(uint32_t at) { event(at, -1); }

HOT static void run_to(uint32_t z) {
    const int32_t n = (int32_t)(z - Z.now);
    if (n <= 0) return;
    run_for = n;
    const int left = z80_core_run(&cpu, n);
    Z.now += (uint32_t)(n - left);
    run_for = 0, cpu.left = cpu.hold = 0;
}

HOT void tmnt_sound_frame(uint32_t cycles) {
    const uint32_t exact = Z.frame_at;   /* the frame's start; the Z80 may be past it by an instruction */
    for (int i = 0; i < n_ev; i++) {
        run_to(exact + (uint32_t)(((uint64_t)ev[i].at * Z80_HZ + Z.frac) / M68K_HZ));
        if (ev[i].v < 0) cpu.irq = Z80_IRQ(0xff);
        else Z.latch = (uint8_t)ev[i].v;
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

static k007232_t k7232;
static upd7759_t upd;
static struct {
    uint32_t title_pos;    /* 20.12; TITLE_N << 12 and over: silent */
    uint32_t title_frac, upd_frac;
    int16_t k_out, k_half;
} P;
static uint32_t voices = ~0u;
static unsigned a_pos;     /* samples of the frame at q_head made */

static void player_reset(void) {
    opm_reset();
    k007232_reset(&k7232, tmnt_rom[R_K007232], 0x20000);
    upd7759_init(&upd, tmnt_rom[R_UPD]);
    memset(&P, 0, sizeof P);
    P.title_pos = TITLE_N << 12;
    k7232.ch[0].vol = 0, k7232.ch[1].vol = 0;
    upd7759_start_w(&upd, 1);
    upd7759_reset_w(&upd, 0);
}

HOT static void apply(uint32_t e) {
    const unsigned r = e >> 8 & 0xff;
    const uint8_t v = (uint8_t)e;
    switch (e >> 16 & 15) {
    case L_OPM: opm_write((uint8_t)r, v); break;
    case L_K007232:
        k007232_write(&k7232, r, v);
        if (r == 12) k7232.ch[0].vol = (uint16_t)((v >> 4) * 0x11), k7232.ch[1].vol = (uint16_t)((v & 15) * 0x11);
        break;
    case L_KSTART: k007232_start(&k7232, (int)r); break;
    case L_UPD_PORT: upd7759_port_w(&upd, v); break;
    case L_UPD_START: upd7759_start_w(&upd, v); break;
    case L_UPD_RESET: upd7759_reset_w(&upd, v); break;
    case L_TITLE: P.title_pos = v ? 0 : TITLE_N << 12; break;
    case L_RESET: player_reset(); break;
    }
}

/* Yamaha's 3.10 floating point, inverted (ymfm's decode_fp) */
HOT static inline int title_sample(uint32_t i) {
    const uint8_t *s = tmnt_rom[R_TITLE] + i * 2;
    const uint16_t v = (uint16_t)(((s[0] | s[1] << 8) >> 3) ^ 0x1e00);
    return (int16_t)(v << 6) >> (v >> 10 & 7);
}

bool tmnt_audio_begin(void) {
    if (q_tail - q_head >= FRAMES) return false;
    queue[q_tail % FRAMES].end = log_put;
    queue[q_tail % FRAMES].samples = frame_samples;
    BARRIER();
    log_tail = log_put;
    q_tail = q_tail + 1;
    return true;
}

HOT int tmnt_audio(int16_t *lr, int max) {
    if (q_head == q_tail) return 0;
    BARRIER();
    const uint32_t end = queue[q_head % FRAMES].end;
    const unsigned total = queue[q_head % FRAMES].samples;
    int n = 0;
    uint32_t h = log_head;
    for (; n < max && a_pos < total; n++, a_pos++) {
        for (; h != end && log_buf[h % LOG_N] >> 20 <= a_pos; h++) apply(log_buf[h % LOG_N]);
        int32_t fm[2], sum = 0;
        opm_generate(fm, 1);
        if (voices & 1) sum += (fm[0] + fm[1]) * 102;                       /* 0.40 each, of 256 */
        P.k_half ^= 1;
        if (P.k_half) P.k_out = (int16_t)(k007232_sample(&k7232) >> 1);
        if (voices & 2) sum += P.k_out * 77;                                /* 0.15 */
        P.upd_frac += UPD_HZ * 64;
        const uint32_t c = P.upd_frac / Z80_HZ;
        P.upd_frac -= c * Z80_HZ;
        upd7759_run(&upd, (int)c);
        if (voices & 4) sum += upd7759_out(&upd) * 128 * 77;                /* 0.30 */
        if (P.title_pos < TITLE_N << 12) {
            const uint32_t i = P.title_pos >> 12, f = P.title_pos & 0xfff;
            const int a = title_sample(i), b = i + 1 < TITLE_N ? title_sample(i + 1) : 0;
            if (voices & 8) sum += (a + ((b - a) * (int)f >> 12)) * 64;     /* 0.25 */
            P.title_frac += (uint32_t)(((uint64_t)TITLE_HZ * 64 << 12) % Z80_HZ);
            P.title_pos += (uint32_t)(((uint64_t)TITLE_HZ * 64 << 12) / Z80_HZ);
            if (P.title_frac >= Z80_HZ) P.title_frac -= Z80_HZ, P.title_pos++;
        }
        sum >>= 8;
        lr[2 * n] = lr[2 * n + 1] = (int16_t)(sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum);
    }
    if (a_pos >= total && n < max) {   /* the frame's end: the last instruction's writes too */
        for (; h != end; h++) apply(log_buf[h % LOG_N]);
        a_pos = 0;
        BARRIER();
        log_head = h;
        q_head = q_head + 1;
    } else {
        log_head = h;
    }
    return n;
}

void tmnt_set_voices(uint32_t on) { voices = on; }

/* ---- */

void tmnt_sound_init(void) {
    for (int i = 0; i < 16; i++) arc_z80_rpage[i] = tmnt_rom[R_Z80] + i * 0x800;
    arc_z80_rpage[16] = arc_z80_wpage[16] = z_ram;
    player_reset();
}

void tmnt_sound_reset(void) {
    cpu.irq_once = 1;
    z80_core_reset(&cpu);
    cpu.irq_once = 1;
    memset(&Z, 0, sizeof Z);
    memset(z_ram, 0, sizeof z_ram);
    opm_bus_reset(&opm);
    upd7759_init(&upd_bus, tmnt_rom[R_UPD]);
    upd7759_reset_w(&upd_bus, 0);
    n_ev = 0;
    put(L_RESET, 0, 0);
}

/* ---- save states (with the player's queue empty) ---- */

static uint8_t opm_saved[2048] ARC_COLD_BSS;

int tmnt_sound_blocks(machine_block_t *b) {
    int n = 0;
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(cpu); B(z_ram); B(Z); B(opm); B(upd_bus); B(k7232); B(upd); B(P); B(opm_saved);
#undef B
    return n;
}

void tmnt_sound_saving(void) {
    memset(opm_saved, 0, sizeof opm_saved);
    if (opm_state_size() <= sizeof opm_saved) opm_state(opm_saved, true);
}

void tmnt_sound_loaded(void) {
    opm_state(opm_saved, false);
    upd_bus.rom = upd.rom = tmnt_rom[R_UPD];
    k7232.rom = tmnt_rom[R_K007232];
}
