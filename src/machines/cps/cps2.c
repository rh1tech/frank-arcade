/*
 * frank-arcade — Capcom's CPS-2 board.
 *
 * A 68000 at 16 MHz whose program is encrypted (cps2crypt.c: what it runs is
 * not what it reads), CPS-1's two picture chips with objects of their own
 * (cps_video.c), interrupts at chosen lines of the picture, a serial EEPROM
 * for the settings, and a Z80 with Capcom's QSound (cps2_sound.c). A frame
 * runs from the vertical blank's start to the next.
 *
 * After MAME's cps2.cpp, cps1.cpp and cps1_v.cpp (Paul Leaman, Razoola and
 * others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>

#include "m68k.h"
#include "m68kcpu.h"
#include "m68k_state.h"
#include "cps2.h"
#include "eeprom.h"

#define HOT ARC_HOT("cps2")

const rom_region_t cps2_regions[R_COUNT] = {
    [R_GFX] = {"graphics, samples", TILES_SIZE + SAMPLES_SIZE}, [R_MAIN] = {"program", MAIN_SIZE}, [R_Z80] = {"sound program", Z80_SIZE},
    [R_KEY] = {"key", 0x20}, [R_DSP] = {"QSound tables", 0x6000},
};

#define LINE (CPS_PIXELS * 2)          /* 68000 cycles: 512 pixels at 8 MHz, 16 MHz */
#define LINES 262u
#define VBLANK 240u                    /* the line it starts at, where our frame does */
#define SHOWN 16u                      /* and the picture */

m68k_fast_t m68k_fast[M68K_FAST_N];
const unsigned char *m68k_fast_op[M68K_FAST_N];

#define FB_BYTES (CPS_W * CPS_H * 2u)
#define RAM_SIZE 0x10000u
#define ram (machine_fast + MACHINE_FAST - RAM_SIZE)
#define OBJ_BANK 0x2000u
#define EXTRA 0x4000u
#define EXTRA_SLOW (M68K_FAST_SHIFT > 14)  /* no page of its own */
#ifdef PAUSE_ASIDE
static uint8_t *ram_aside;
#endif
static uint8_t *objram;                /* two banks */
static uint8_t *extra;                 /* 660000-663fff */
static uint8_t *opcodes;               /* the encrypted part as it runs, what of it is not in a hole */
#define OP_PAGE (1u << M68K_FAST_SHIFT)
#if M68K_FAST_SHIFT == 16
/* pages of the program with nothing in them: the first is read for all of them, the others are memory for the taking */
#define HOLES 8
static uint8_t *hole[HOLES];
static unsigned n_holes;
#endif
#ifdef OP_SIZE
/* A program encrypted from end to end, most of it data that is only read. What runs is its first OP_SIZE bytes and a
 * routine here and there: OP_MORE, their KBs (they stand out by how often the 68000's words are in them). What a page of
 * OP_PAGE has besides is not there. A page without any would be decrypted when it is run, in a place kept for one */
static const uint16_t op_more[] = {OP_MORE};
#define OP_MORES (sizeof op_more / sizeof *op_more)
#define OP_BYTES (OP_SIZE + OP_MORES * CPS2_BLOCK)
static const uint8_t *op_rom, *op_key;
static uint8_t **op_at;                /* the KBs' places */
static uint8_t *op_spare;
static int op_late = -1;
#endif

static struct {
    uint32_t at;           /* 68000 cycles into the frame at the run's start */
    int32_t over;          /* past the frame's end by its last instruction */
    uint8_t running, irq, bank;
    uint16_t in[3];
    uint16_t word;         /* 664000 */
    uint16_t count[2], load[3];
    uint32_t raster_at;    /* the line's interrupt; ~0: none */
} M;

HOT static uint32_t now(void) { return M.at + (M.running ? (uint32_t)m68k_cycles_run() : 0); }

int m68k_host_int_ack(int level) {
    (void)level;
    M.irq = 0;
    m68k_set_irq(0);
    return M68K_INT_ACK_AUTOVECTOR;
}
HOT static void irq(unsigned line) {
    M.irq |= (uint8_t)line;
    m68k_set_irq(M.irq);
}

/* ---- the 68000's memory past its ROM and RAMs (m68k_fast[]) ---- */

HOT static unsigned cps_b_read(unsigned r) {
    const uint16_t *b = cps_v.b;
    switch (r) {
    case B_MUL_LO: return (uint16_t)(b[B_MUL1] * (uint32_t)b[B_MUL2]);
    case B_MUL_HI: return (uint16_t)((b[B_MUL1] * (uint32_t)b[B_MUL2]) >> 16);
    case 0x0e / 2: return ((M.load[2] - now() % LINE / 4) << 1 & 0x1fe) | (b[0x0e / 2] & 1);
    case 0x10 / 2: case 0x12 / 2: return M.count[r & 1];
    default: return 0xffff;
    }
}

/* the bank the 68000 does not show: at 708000 */
HOT static inline uint8_t *obj_at(unsigned a) { return objram + ((a >> 15 & 1) ^ M.bank) * OBJ_BANK + (a & (OBJ_BANK - 2)); }

#ifdef OP_SIZE
static void op_page(unsigned page) {
    uint8_t *const to = op_spare;
    if (op_late >= 0) m68k_fast_op[op_late] = NULL;
    op_late = (int)page;
    memset(op_at, 0, MAIN_SIZE / CPS2_BLOCK * sizeof *op_at);
    for (uint32_t i = 0; i < OP_PAGE / CPS2_BLOCK; i++) op_at[page * (OP_PAGE / CPS2_BLOCK) + i] = to + i * CPS2_BLOCK;
    cps2_decrypt(op_rom, op_at, MAIN_SIZE, op_key, page * OP_PAGE % 0x20000, page * OP_PAGE % 0x20000 + OP_PAGE);
    m68k_fast_op[page] = to - page * OP_PAGE;
    printf("cps2: a page of the program run late: %x\n", page * OP_PAGE);
}
#endif

HOT unsigned m68k_read_memory_16(unsigned a) {
#ifdef OP_SIZE
    if (a < MAIN_SIZE) {                   /* (its data never comes here) */
        op_page(a >> M68K_FAST_SHIFT);
        return m68kf_be16(m68k_fast_op[a >> M68K_FAST_SHIFT] + a);
    }
#endif
    switch (a >> 16) {
    case 0x61:
        if (a >> 13 != 0x618000 >> 13) return 0xffff;
        cps2_sound_to(now());
        return 0xff00u | cps2_shared[a >> 1 & 0xfff];
    case 0x66: return a >> 1 == 0x664000 >> 1 ? M.word : EXTRA_SLOW && (a & 0xffff) < EXTRA ? m68kf_be16(extra + (a & (EXTRA - 2))) : 0xffff;
    case 0x70: return (a & 0x8000) ? m68kf_be16(obj_at(a)) : 0xffff;
    case 0x80: break;
    default: return 0xffff;
    }
    const unsigned r = a & 0xfffe;
    switch (r) {
    case 0x4000: return M.in[0];
    case 0x4010: return M.in[1];
    case 0x4020: return M.in[2] | ee_read();
    case 0x4030: return 0xe021;        /* the volume, all of it */
    default: break;
    }
    if (r >= 0x4140 && r < 0x4180) return cps_b_read((r - 0x4140) / 2);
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
    const unsigned r = a & 0xfffe;
    switch (a >> 16) {
    case 0x40:
        if (r < 12) cps_v.o[r / 2] = (uint16_t)((cps_v.o[r / 2] & ~m) | (v & m));
        return;
    case 0x61:
        if (a >> 13 != 0x618000 >> 13 || !(m & 0xff)) return;
        cps2_sound_to(now());
        cps2_shared[a >> 1 & 0xfff] = (uint8_t)v;
        return;
    case 0x66:
        if (r == 0x4000) M.word = (uint16_t)((M.word & ~m) | (v & m));
        if (EXTRA_SLOW && r < EXTRA) {
            if (m & 0xff00) extra[r] = (uint8_t)(v >> 8);
            if (m & 0xff) extra[r + 1] = (uint8_t)v;
        }
        return;
    case 0x70: {
        uint8_t *const p = obj_at(a);
        if (m & 0xff00) p[0] = (uint8_t)(v >> 8);
        if (m & 0xff) p[1] = (uint8_t)v;
        return;
    }
    case 0x80: break;
    default: return;
    }
    if (r == 0x4040) {
        if (m & 0xff00) ee_write(v >> 12 & 1, v >> 13 & 1, v >> 14 & 1);
        if (m & 0xff) cps2_sound_hold(now(), !(v & 8));
        return;
    }
    if (r == 0x40e0) {
        if (m & 0xff) M.bank = v & 1;
        return;
    }
    const unsigned k = r >= 0x4000 ? r - 0x4000 : r;
    if (k >= 0x100 && k < 0x140) {
        const unsigned i = (k - 0x100) / 2;
        cps_a_write(i, (uint16_t)((cps_v.a[i] & ~m) | (v & m)));
    } else if (k >= 0x140 && k < 0x180) {
        const unsigned i = (k - 0x140) / 2;
        const uint16_t w = cps_v.b[i] = (uint16_t)((cps_v.b[i] & ~m) | (v & m));
        if (i == 0x0e / 2) M.load[2] = w >> 1 & 0xff;
        if (i == 0x10 / 2 || i == 0x12 / 2) {
            M.load[i & 1] = w & 0x1ff;
            if (w & 0x8000) M.count[i & 1] = w & 0x1ff;
        }
    }
}
HOT void m68k_write_memory_16(unsigned a, unsigned v) { write16(a, v, 0xffff); }
HOT void m68k_write_memory_8(unsigned a, unsigned v) { write16(a, (v & 0xff) * 0x101, a & 1 ? 0xff : 0xff00); }
HOT void m68k_write_memory_32(unsigned a, unsigned v) {
    write16(a, v >> 16, 0xffff);
    write16(a + 2, v & 0xffff, 0xffff);
}

/* ---- */

#if defined PAUSE_ASIDE || defined OP_SIZE
/* `n` bytes, no more than a page: a hole of the program's, or other memory */
static inline uint8_t *a_page(uint32_t n) {
#ifdef HOLES
    if (n_holes) return hole[--n_holes];
#endif
    return machine_alloc(n);
}
#endif

static bool cps2_init(int set, uint8_t *const *region) {
    if (!cps_gfx_init(set)) return false;
    if (FB_BYTES + cps_video_bytes() + RAM_SIZE > MACHINE_FAST) return machine_error = "The picture's memory", false;
    uint32_t coded = cps2_encrypted(region[R_KEY]);
    if (coded > MAIN_SIZE) coded = MAIN_SIZE;
#ifdef OP_SIZE
    uint32_t kept = OP_BYTES, holes = OP_SIZE / OP_PAGE;
#else
    uint32_t kept = coded, holes = coded / OP_PAGE;   /* how many of its pages can go into holes */
#endif
    if (coded > MAIN_SIZE && coded != 0x800000) return machine_error = "The key is not a CPS-2 key", false;
    if (!cps_gfxram) cps_gfxram = machine_alloc(GFXRAM_SIZE);
    if (!objram) objram = machine_alloc(2 * OBJ_BANK);
    if (!extra) extra = machine_alloc(EXTRA);
    uint8_t *const rom = region[R_MAIN];
#ifdef HOLES
    const uint8_t *blank = NULL;
    static uint8_t is_blank[MAIN_SIZE / OP_PAGE];
    n_holes = 0;
    for (unsigned p = 0; p < MAIN_SIZE / OP_PAGE; p++) {
        uint8_t *const at = rom + p * OP_PAGE;
        const uint32_t *w = (const uint32_t *)(const void *)at, *const end = w + OP_PAGE / 4;
        while (w < end && *w == ~0u) w++;
        is_blank[p] = w == end;
        if (!is_blank[p]) continue;
        if (!blank) blank = at;
        else if (n_holes < HOLES) hole[n_holes++] = at;
    }
#endif
#ifdef PAUSE_ASIDE
    if (!ram_aside && !(ram_aside = a_page(RAM_SIZE))) return machine_error = "Not enough memory", false;
#endif
#ifdef OP_SIZE
    if (!op_spare && !(op_spare = a_page(OP_PAGE))) return machine_error = "Not enough memory", false;
#endif
#ifdef HOLES
    if (holes > n_holes) holes = n_holes;
#else
    holes = 0;
#endif
    if (!opcodes) opcodes = machine_alloc(kept - holes * OP_PAGE);
    if (!cps_gfxram || !objram || !extra || !opcodes) return machine_error = "Not enough memory for its program", false;
    for (uint32_t *w = (uint32_t *)(void *)rom; w < (uint32_t *)(void *)(rom + MAIN_SIZE); w++) *w = (*w & 0xff00ff) << 8 | (*w >> 8 & 0xff00ff);
    uint8_t **const at = machine_alloc(MAIN_SIZE / CPS2_BLOCK * sizeof *at);
    if (!at) return machine_error = "Not enough memory", false;
    for (uint32_t i = 0; i < MAIN_SIZE / CPS2_BLOCK; i++) at[i] = i < kept / CPS2_BLOCK ? opcodes + i * CPS2_BLOCK - holes * OP_PAGE : NULL;
#ifdef HOLES
    for (uint32_t i = 0; i < holes * (OP_PAGE / CPS2_BLOCK); i++) at[i] = hole[i / (OP_PAGE / CPS2_BLOCK)] + i % (OP_PAGE / CPS2_BLOCK) * CPS2_BLOCK;
#endif
#ifdef OP_SIZE
    for (uint32_t i = OP_SIZE / CPS2_BLOCK; i < MAIN_SIZE / CPS2_BLOCK; i++) at[i] = NULL;
    for (unsigned i = 0; i < OP_MORES; i++) at[op_more[i]] = opcodes + OP_SIZE - holes * OP_PAGE + i * CPS2_BLOCK;
    op_rom = rom, op_key = region[R_KEY], op_late = -1, op_at = at;
#endif
    if (!cps2_decrypt(rom, at, coded, region[R_KEY], 0, 0x20000)) return machine_error = "Not enough memory", false;
    cps_video_init(machine_fast + FB_BYTES, MACHINE_FAST - FB_BYTES - RAM_SIZE);
    bool dsp = false;
    for (int i = 0; i < 0x2000 && !dsp; i++) dsp = region[R_DSP][i] != 0;
    cps2_sound_init(region[R_Z80], NULL, SAMPLES_SIZE, (uint16_t *)(void *)region[R_DSP], dsp);
    for (unsigned p = 0; p < M68K_FAST_N; p++) {
        const unsigned a = p << M68K_FAST_SHIFT;
        m68k_fast[p].rd = m68k_fast[p].wr = NULL;
        if (a < MAIN_SIZE) m68k_fast[p].rd = rom;
        if (!EXTRA_SLOW && a == 0x660000) m68k_fast[p].rd = m68k_fast[p].wr = extra - 0x660000;
        if (a >= 0x900000 && a < 0x930000) m68k_fast[p].rd = m68k_fast[p].wr = cps_gfxram - 0x900000;
        if (a >= 0xff0000) m68k_fast[p].rd = m68k_fast[p].wr = ram - 0xff0000;
#ifdef HOLES
        if (a < MAIN_SIZE && is_blank[p]) m68k_fast[p].rd = blank - a;
#endif
        m68k_fast_op[p] = m68k_fast[p].rd;
        if (a >= coded) continue;
#ifdef HOLES
        if (is_blank[p]) continue;     /* (it may be no more: never decrypted from) */
#endif
        m68k_fast_op[p] = NULL;
        for (uint32_t i = OP_PAGE / CPS2_BLOCK; i--;)
            if (at[a / CPS2_BLOCK + i]) m68k_fast_op[p] = at[a / CPS2_BLOCK + i] - a - i * CPS2_BLOCK;
    }
#ifndef OP_SIZE
    free(at);
#endif
#ifdef PACKED_CELLS
    if (!cps2_cache_init()) return machine_error = "Not enough memory for a cache", false;
#endif
    m68k_init();
    m68k_set_cpu_type(M68K_CPU_TYPE_68000);
    return true;
}

static void cps2_reset(void) {
    memset(&M, 0, sizeof M);
    memset(&E, 0, sizeof E);
    M.raster_at = ~0u;
    memset(ram, 0, RAM_SIZE);
    memset(objram, 0, 2 * OBJ_BANK);
    memset(extra, 0, EXTRA);
    cps_video_reset();
    cps2_sound_reset();
    m68k_set_irq(0);
    m68k_pulse_reset();
}

HOT static void run_to(uint32_t at) {
    while ((int32_t)(at - M.at) > 0) {
        M.running = 1;
        const int n = m68k_execute((int)(at - M.at));
        M.running = 0;
        M.at += (uint32_t)n;
    }
}

static void inputs(const machine_in_t *in) {
    unsigned v[2] = {0xffff, 0xffff}, s = 0xfffe;
    for (int p = 0; p < 4; p++) {
        const unsigned b = in->p[p];
        unsigned w = 0;
        if (b & IN_RIGHT) w |= 1;
        if (b & IN_LEFT) w |= 2;
        if (b & IN_DOWN) w |= 4;
        if (b & IN_UP) w |= 8;
        w |= (b >> 8 & (GAME_BUTTONS > 4 ? 7 : 15)) << 4;
        v[p >> 1] &= ~(w << 8 * (p & 1));
#if GAME_BUTTONS > 4
        if (p < 2) {
            v[1] &= ~((b >> 11 & (p ? 3 : 7)) << 4 * p);                  /* the kicks */
            if (p && b & IN_B(5)) s &= ~0x4000u;
        }
#endif
        if (b & IN_START) s &= ~(0x100u << p);
        if (b & IN_COIN) s &= ~(0x1000u << p);
    }
    if (in->service) s &= ~4u;
    if (in->test) s &= ~2u;
    M.in[0] = (uint16_t)v[0], M.in[1] = (uint16_t)v[1], M.in[2] = (uint16_t)s;
}

HOT static void cps2_frame(const machine_in_t *in, bool draw) {
    (void)draw;
    inputs(in);
    M.at = (uint32_t)M.over;
    cps_objects(objram + M.bank * OBJ_BANK);
    irq(2);
    for (unsigned k = 0; k < LINES; k++) {
        const unsigned line = (k + VBLANK) % LINES;
        const uint32_t from = k * LINE;
        bool hit = false;
        for (int i = 0; i < 2; i++) {
            M.count[i] = line ? (M.count[i] - 1) & 0x1ff : M.load[i];
            hit |= !M.count[i];
        }
        if (hit) {
            run_to(from + M.load[2] * 4u);
            if (line >= SHOWN && line < VBLANK) cps_rows((int)(line - SHOWN) + 1);
            irq(4);
        }
        run_to(from + LINE);
    }
    M.over = (int32_t)(M.at - LINES * LINE);
    cps2_sound_frame(LINES * LINE);
}

static void cps2_draw(uint16_t *to) {
    (void)to;
    cps_show();
}

/* ---- save states ---- */

#define STATE_MAGIC 0x32535043u   /* "CPS2" */
static uint32_t cpu_words[M68K_STATE_WORDS];

static int blocks(machine_block_t *b) {
    int n = cps2_sound_blocks(b);
#define B(at, bytes) b[n].p = (at), b[n++].n = (bytes)
    B(cpu_words, sizeof cpu_words); B(&M, sizeof M); B(&E, sizeof E); B(&cps_v, sizeof cps_v);
    B(ram, RAM_SIZE); B(objram, 2 * OBJ_BANK); B(extra, EXTRA); B(cps_gfxram, GFXRAM_SIZE);
#undef B
    return n;
}

#ifdef PAUSE_ASIDE
/* no memory for copies of it all: the menus get the SRAM for the work RAM's 64 KB */
static int cps2_pause(machine_block_t *b, uint32_t *magic) {
    memcpy(ram_aside, ram, RAM_SIZE);
    m68k_state_get(cpu_words);
    *magic = STATE_MAGIC;
    const int n = blocks(b);
    for (int i = 0; i < n; i++)
        if (b[i].p == (void *)ram) b[i].p = ram_aside;
    return n;
}
static void cps2_wake(bool loaded) {
    memcpy(ram, ram_aside, RAM_SIZE);
#ifdef PACKED_CELLS
    cps2_cache_empty();                /* the menus had its memory */
#endif
    cps_video_wake();
    if (!loaded) return;
    m68k_state_set(cpu_words);
    cps_video_loaded();
    cps2_sound_loaded();
}
#endif

static size_t cps2_save(uint8_t *to, size_t max) {
    machine_block_t b[20];
    m68k_state_get(cpu_words);
    return machine_blocks_save(STATE_MAGIC, b, blocks(b), to, max);
}

static bool cps2_load(const uint8_t *from, size_t n) {
    machine_block_t b[20];
    if (!machine_blocks_load(STATE_MAGIC, b, blocks(b), from, n)) return false;
    m68k_state_set(cpu_words);
    cps_video_loaded();
    cps2_sound_loaded();
    return true;
}

static const char *const voices[] = {"Voices", "ADPCM"};

const machine_t machine = {
    .id = GAME_ID,
    .title = GAME_TITLE,
    .maker = GAME_MAKER,
    .hardware = "CPS-2: 68000 16 MHz, Z80, QSound",
    .accent = GAME_ACCENT,
    .sets = cps2_sets,
    .n_sets = CPS2_SETS,
    .regions = cps2_regions,
    .n_regions = R_COUNT,
#ifdef GAME_UPRIGHT
    .w = CPS_H,
    .h = CPS_W,
#else
    .w = CPS_W,
    .h = CPS_H,
#endif
    .mhz_refresh = 59637,      /* 8 MHz / 512 / 262 */
    .rgb444 = true,
    .n_fb = 1,
    .display = DISPLAY_800,
    .audio_rate = 24038,       /* 60 MHz / 2496 */
    .players = GAME_PLAYERS,
    .buttons = GAME_BUTTONS,
    .button = GAME_BUTTON,
    .voices = voices,
    .n_voices = 2,
    .init = cps2_init,
    .reset = cps2_reset,
    .frame = cps2_frame,
    .draw = cps2_draw,
    .work = cps_work,
    .stat = cps_video_stat,
    .store = &cps_store,
    .audio_begin = cps2_audio_begin,
    .audio = cps2_audio,
    .set_voices = cps2_set_voices,
#ifdef PAUSE_ASIDE
    .pause = cps2_pause,
    .wake = cps2_wake,
#endif
    .state_max = 0x60000,
#ifdef SOUND_CORE0
    .sound_core0 = true,
#endif
    .save = cps2_save,
    .load = cps2_load,
    .nvram = nvram,
    .nvram_size = sizeof nvram,
};
