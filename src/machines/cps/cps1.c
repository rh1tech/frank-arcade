/*
 * frank-arcade — Capcom's CPS-1 board; the game is its header's (cps1.h).
 *
 * A 68000 at 10 or 12 MHz, the CPS-A and CPS-B (cps_video.c), a Z80 with a
 * YM2151 and an MSM6295 (cps1_sound.c) or a QSound (cps2_sound.c). A frame runs from the vertical blank's start
 * to the next: the objects latched and the interrupt, 38 lines of blank, 224
 * lines, then the picture.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "m68k.h"
#include "m68kcpu.h"
#include "m68k_state.h"
#include "cps1.h"
#ifdef KABUKI_KEYS
#define EE_BYTES 1
#include "eeprom.h"
#endif

#define HOT ARC_HOT("cps1")

#define LINE (CPS_PIXELS * (M68K_HZ / 1000000u) / 8)      /* 68000 cycles: 512 pixels at 8 MHz */

m68k_fast_t m68k_fast[M68K_FAST_N];

/* the 68000's 64 KB, behind the frame buffer and the picture's */
#define FB_BYTES (CPS_W * CPS_H * 2u)
#define RAM_SIZE 0x10000u
#define ram (machine_fast + MACHINE_FAST - RAM_SIZE)

#if GAME_PLAYERS > 2
#define PORTS 4
#else
#define PORTS 3
#endif
static struct {
    uint32_t at;           /* 68000 cycles into the frame at the run's start */
    int32_t over;          /* past the frame's end by its last instruction */
    uint8_t running, first;
    uint8_t dsw[3];
    uint16_t in[PORTS];    /* coins and starts, the players, their kicks or players 3 and 4 */
} M;

HOT static uint32_t now(void) { return M.at + (M.running ? (uint32_t)m68k_cycles_run() : 0); }

int m68k_host_int_ack(int level) {
    (void)level;
    m68k_set_irq(0);
    return M68K_INT_ACK_AUTOVECTOR;
}

/* ---- the 68000's memory past its ROM and RAMs (m68k_fast[]) ---- */

#ifdef KABUKI_KEYS
static uint8_t *z80_raw;   /* the sound program as it is in its ROM: the 68000 sees it (Slam Masters looks: a protection) */
#endif

HOT static unsigned cps_b_read(unsigned r) {
    const uint16_t *b = cps_v.b;
    switch (r) {
    case B_MUL_LO: return (uint16_t)(b[B_MUL1] * (uint32_t)b[B_MUL2]);
    case B_MUL_HI: return (uint16_t)((b[B_MUL1] * (uint32_t)b[B_MUL2]) >> 16);
#ifdef B_IN2
    case B_IN2: return M.in[2];
#endif
#ifdef B_IN3
    case B_IN3: return M.in[3];
#endif
#ifdef B_ID
    case B_ID: return B_ID_IS;
#endif
    default: return 0xffff;
    }
}

HOT unsigned m68k_read_memory_16(unsigned a) {
#ifdef KABUKI_KEYS
    if (a >> 16 == 0xf0) return 0xff00u | z80_raw[a >> 1 & 0x7fff];
    if (a >> 16 == 0xf1) {
        const unsigned at = a & 0xfffe;
        if (at >= 0xe000 || at - 0x8000 < 0x2000) {
            cps2_sound_to(now());
            return 0xff00u | (at >= 0xe000 ? cps2_z_ram : cps2_shared)[at >> 1 & 0xfff];
        }
        if (at == 0xc006) return ee_read();
#if GAME_PLAYERS > 2
        if (at == 0xc000) return M.in[2];
        if (at == 0xc002) return M.in[3];
#endif
        return 0xff;
    }
#endif
    if (a >> 16 != 0x80) return 0;
    const unsigned r = a & 0xfffe;
    if (r < 0x18) return M.in[1];
    if (r < 0x20) return (unsigned)(r == 0x18 ? M.in[0] : M.dsw[(r - 0x1a) / 2]) << 8 | 0xff;
    if (r >= 0x140 && r < 0x180) return cps_b_read((r - 0x140) / 2);
    return 0xffff;
}
HOT unsigned m68k_read_memory_8(unsigned a) {
    const unsigned v = m68k_read_memory_16(a & ~1u);
    return a & 1 ? v & 0xff : v >> 8;
}
HOT unsigned m68k_read_memory_32(unsigned a) { return m68k_read_memory_16(a) << 16 | m68k_read_memory_16(a + 2); }

/* `m`: the bits written */
HOT static void write16(unsigned a, unsigned v, unsigned m) {
#ifdef KABUKI_KEYS
    if (a >> 16 == 0xf1 && m & 0xff) {
        const unsigned at = a & 0xfffe;
        if (at >= 0xe000 || at - 0x8000 < 0x2000) {
            cps2_sound_to(now());
            (at >= 0xe000 ? cps2_z_ram : cps2_shared)[at >> 1 & 0xfff] = (uint8_t)v;
        } else if (at == 0xc006) {
            ee_write(v & 1, v >> 6 & 1, v >> 7 & 1);
        }
        return;
    }
#endif
    if (a >> 16 != 0x80) return;
    const unsigned r = a & 0xfffe;
    if (r >= 0x100 && r < 0x140) {
        const unsigned i = (r - 0x100) / 2;
        cps_a_write(i, (uint16_t)((cps_v.a[i] & ~m) | (v & m)));
    } else if (r >= 0x140 && r < 0x180) {
        uint16_t *b = &cps_v.b[(r - 0x140) / 2];
        *b = (uint16_t)((*b & ~m) | (v & m));
    }
#ifndef KABUKI_KEYS
    else if (r >= 0x180 && r < 0x190 && m & 0xff) cps1_sound_latch(now(), r >> 3 & 1, (uint8_t)v);
#endif
}
HOT void m68k_write_memory_16(unsigned a, unsigned v) { write16(a, v, 0xffff); }
HOT void m68k_write_memory_8(unsigned a, unsigned v) { write16(a, (v & 0xff) * 0x101, a & 1 ? 0xff : 0xff00); }
HOT void m68k_write_memory_32(unsigned a, unsigned v) {
    write16(a, v >> 16, 0xffff);
    write16(a + 2, v & 0xffff, 0xffff);
}

/* ---- */

const uint32_t cps_gfx_size = GFX_SIZE;

static bool cps1_init(int set, uint8_t *const *region) {
    if (!cps_gfx_init(set)) return false;
    if (FB_BYTES + cps_video_bytes() + RAM_SIZE > MACHINE_FAST) return machine_error = "The picture's memory", false;
    if (!cps_gfxram && !(cps_gfxram = machine_alloc(GFXRAM_SIZE))) return machine_error = "Not enough memory", false;
    uint8_t *const rom = region[R_MAIN];
    for (uint32_t *w = (uint32_t *)(void *)rom; w < (uint32_t *)(void *)(rom + MAIN_SIZE); w++) *w = (*w & 0xff00ff) << 8 | (*w >> 8 & 0xff00ff);
#ifdef MAIN_BE_AT
    for (uint8_t *p = rom + MAIN_BE_AT; p < rom + MAIN_BE_AT + MAIN_BE_SIZE; p += 2) *(uint16_t *)(void *)p = __builtin_bswap16(*(uint16_t *)(void *)p);
#endif
#ifdef STARS_ON
    if (!cps_stars_init()) return machine_error = "Not enough memory", false;
#endif
    cps_video_init(machine_fast + FB_BYTES, MACHINE_FAST - FB_BYTES - RAM_SIZE);
#ifdef KABUKI_KEYS
    static uint8_t *op;
    if (!op) op = machine_alloc(0x8000);
    if (!z80_raw) z80_raw = machine_alloc(0x8000);
    if (!op || !z80_raw) return machine_error = "Not enough memory", false;
    memcpy(z80_raw, region[R_Z80], 0x8000);
    cps1_kabuki(region[R_Z80], op);
    bool dsp = false;
    for (int i = 0; i < 0x2000 && !dsp; i++) dsp = region[R_DSP][i] != 0;
    cps2_sound_init(region[R_Z80], region[R_OKI], SAMPLES_SIZE, (uint16_t *)(void *)region[R_DSP], dsp);
    cps2_sound_opcodes(op);
    memset(nvram, 0xff, sizeof nvram);   /* a new one */
    memset(M.dsw, 0xff, sizeof M.dsw);
#else
    cps1_sound_init(region[R_Z80], region[R_OKI]);
#endif
    for (unsigned p = 0; p < M68K_FAST_N; p++) {
        const unsigned a = p << M68K_FAST_SHIFT;
        m68k_fast[p].rd = m68k_fast[p].wr = NULL;
        if (a < MAIN_SIZE) m68k_fast[p].rd = rom;
        if (a >= 0x900000 && a < 0x930000) m68k_fast[p].rd = m68k_fast[p].wr = cps_gfxram - 0x900000;
        if (a >= 0xff0000) m68k_fast[p].rd = m68k_fast[p].wr = ram - 0xff0000;
    }
    m68k_init();
    m68k_set_cpu_type(M68K_CPU_TYPE_68000);
    return true;
}

static void cps1_reset(void) {
    uint8_t dsw[3];
    memcpy(dsw, M.dsw, sizeof dsw);
    memset(&M, 0, sizeof M);
    memcpy(M.dsw, dsw, sizeof dsw);
    M.first = 1;
    memset(ram, 0, RAM_SIZE);
    cps_video_reset();
#ifdef KABUKI_KEYS
    memset(&E, 0, sizeof E);
    cps2_sound_reset();
#else
    cps1_sound_reset();
#endif
    m68k_set_irq(0);
    m68k_pulse_reset();
}

HOT static void run_to(uint32_t at) {
    while (M.at < at) {
        M.running = 1;
        const int n = m68k_execute((int)(at - M.at));
        M.running = 0;
        M.at += (uint32_t)n;
    }
}

static void inputs(const machine_in_t *in) {
    unsigned c = 0xff, v[2] = {0xffff, 0xffff};
#ifdef GAME_KICKS
    unsigned k = 0x77;
#endif
    for (int p = 0; p < GAME_PLAYERS; p++) {
        const unsigned b = in->p[p];
        unsigned w = 0;
        if (b & IN_RIGHT) w |= 1;
        if (b & IN_LEFT) w |= 2;
        if (b & IN_DOWN) w |= 4;
        if (b & IN_UP) w |= 8;
        w |= (b >> 8 & (GAME_BUTTONS > 2 ? 7 : 3)) << 4;
#ifdef GAME_KICKS
        k &= ~((b >> 11 & 7) << 4 * p);
#endif
        if (p < 2) {
            if (b & IN_COIN) c &= ~(1u << p);
            if (b & IN_START) c &= ~(0x10u << p);
        } else {               /* (these have theirs beside the buttons) */
            if (b & IN_COIN) w |= 0x40;
            if (b & IN_START) w |= 0x80;
#if GAME_BUTTONS > 2
            w &= ~0x40u | (b & IN_COIN ? 0x40u : 0);
            if (b >> 10 & 1) v[0] &= ~(0x80u << 8 * (p & 1));   /* (its third button is beside the first players') */
#endif
        }
        v[p >> 1] &= ~(w << 8 * (p & 1));
    }
    if (in->service) c &= ~4u;
    if (in->test) c &= ~0x40u;
    M.in[0] = (uint16_t)c, M.in[1] = (uint16_t)v[0];
#ifdef GAME_KICKS
    M.in[2] = (uint16_t)(k | 0x88);
#else
    M.in[2] = v[1] & 0xff;
#endif
#if GAME_PLAYERS > 2
    M.in[3] = (uint16_t)(v[1] >> 8);
#endif
}

HOT static void cps1_frame(const machine_in_t *in, bool draw) {
    (void)draw;
    inputs(in);
    M.at = (uint32_t)M.over;
    uint32_t end = CPS_H * LINE;
    if (M.first) {   /* the power comes on at the picture's first line */
        M.first = 0;
    } else {
        end += CPS_BLANK * LINE;
        cps_objects(NULL);
        m68k_set_irq(2);
    }
    run_to(end);
    M.over = (int32_t)(M.at - end);
#ifdef KABUKI_KEYS
    cps2_sound_frame(end);
#else
    cps1_sound_frame(end);
#endif
}

static void cps1_draw(uint16_t *fb) {
    (void)fb;
    cps_show();
}

/* ---- the DIP switches ---- */

#if GAME_DIPS
static void set_dips(const uint8_t *o) {
    M.dsw[0] = M.dsw[1] = M.dsw[2] = 0xff;
    for (int i = 0; i < GAME_DIPS; i++) {
        const machine_dip_t *d = &cps1_dips[i];
        const unsigned k = o && o[i] < d->count ? o[i] : d->def;
        M.dsw[d->port] = (uint8_t)((M.dsw[d->port] & ~d->mask) | d->values[k]);
    }
}

#endif

/* ---- save states ---- */

#ifdef KABUKI_KEYS
#define STATE_MAGIC 0x31533251u   /* "Q2S1" */
#define sound_blocks cps2_sound_blocks
#define sound_loaded cps2_sound_loaded
#else
#define STATE_MAGIC 0x31533243u   /* "C2S1" */
#define sound_blocks cps1_sound_blocks
#define sound_loaded cps1_sound_loaded
#endif
static uint32_t cpu_words[M68K_STATE_WORDS];

static int blocks(machine_block_t *b) {
    int n = sound_blocks(b);
#ifdef KABUKI_KEYS
    b[n].p = &E, b[n++].n = sizeof E;
#endif
    b[n].p = cpu_words, b[n++].n = sizeof cpu_words;
    b[n].p = &M, b[n++].n = sizeof M;
    b[n].p = &cps_v, b[n++].n = sizeof cps_v;
    b[n].p = ram, b[n++].n = RAM_SIZE;
    b[n].p = cps_gfxram, b[n++].n = GFXRAM_SIZE;
    return n;
}

static size_t cps1_save(uint8_t *to, size_t max) {
    machine_block_t b[16];
    m68k_state_get(cpu_words);
#ifndef KABUKI_KEYS
    cps1_sound_saving();
#endif
    return machine_blocks_save(STATE_MAGIC, b, blocks(b), to, max);
}

static bool cps1_load(const uint8_t *from, size_t n) {
    machine_block_t b[16];
    uint8_t dsw[3];
    memcpy(dsw, M.dsw, sizeof dsw);
    if (!machine_blocks_load(STATE_MAGIC, b, blocks(b), from, n)) return false;
    memcpy(M.dsw, dsw, sizeof dsw);   /* the switches are as they are set now */
    m68k_state_set(cpu_words);
    cps_video_loaded();
    sound_loaded();
    return true;
}

static const rom_region_t regions[R_COUNT] = {
    [R_GFX] = {"graphics", GFX_SIZE}, [R_MAIN] = {"program", MAIN_SIZE},
#ifdef KABUKI_KEYS
    [R_Z80] = {"sound program", Z80_SIZE}, [R_OKI] = {"samples", SAMPLES_SIZE}, [R_DSP] = {"QSound tables", 0x6000},
#else
    [R_Z80] = {"sound program", 0x10000}, [R_OKI] = {"samples", 0x40000},
#endif
};

#ifdef KABUKI_KEYS
static const char *const voices[] = {"Voices", "ADPCM"};
#else
static const char *const voices[] = {"FM (YM2151)", "Samples (MSM6295)"};
#endif

const machine_t machine = {
    .id = GAME_ID,
    .title = GAME_TITLE,
    .maker = GAME_MAKER,
    .hardware = GAME_HARDWARE,
    .accent = GAME_ACCENT,
    .sets = cps1_sets,
    .n_sets = GAME_SETS,
    .regions = regions,
    .n_regions = R_COUNT,
#ifdef GAME_UPRIGHT
    .w = CPS_H,                /* (turned: cps_video.c) */
    .h = CPS_W,
#else
    .w = CPS_W,
    .h = CPS_H,
#endif
    .mhz_refresh = 59637,      /* 8 MHz / 512 / 262 */
    .rgb444 = true,
    .n_fb = 1,
    .display = DISPLAY_800,
    .players = GAME_PLAYERS,
    .buttons = GAME_BUTTONS,
    .button = GAME_BUTTON,
#if GAME_DIPS
    .dips = cps1_dips,
    .n_dips = GAME_DIPS,
    .set_dips = set_dips,
#endif
    .voices = voices,
    .n_voices = 2,
    .init = cps1_init,
    .reset = cps1_reset,
    .frame = cps1_frame,
    .draw = cps1_draw,
    .work = cps_work,
    .stat = cps_video_stat,
    .store = &cps_store,
#ifdef KABUKI_KEYS
    .audio_rate = 24038,       /* 60 MHz / 2496 */
    .audio_begin = cps2_audio_begin,
    .audio = cps2_audio,
    .set_voices = cps2_set_voices,
    .nvram = nvram,
    .nvram_size = sizeof nvram,
    .state_max = 0x50000,
#else
    .audio_rate = 55930,       /* 3579545 / 64 */
    .audio_begin = cps1_audio_begin,
    .audio = cps1_audio,
    .set_voices = cps1_set_voices,
    .state_max = 0x48000,
#endif
    .save = cps1_save,
    .load = cps1_load,
};
