/*
 * frank-arcade — Konami's boards of 1991: TMNT: Turtles in Time, Sunset Riders.
 *
 * A 68000 at 16 MHz, a Z80 at 8 MHz (gx_sound.c), Konami's 052109, 053245 and
 * 053251 (gx_video.c), a protection chip. A frame runs from the vertical
 * blank's start to the next: the interrupt, 40 lines of blank, the scroll
 * registers latched, 224 lines, then the picture.
 *
 * After MAME's tmnt2.cpp (Nicola Salmoria and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <math.h>
#include <string.h>

#include "m68k.h"
#include "m68kcpu.h"
#include "m68k_state.h"
#include "gx063.h"

#define EE_BYTES 1
#define EE_ER5911 1
#include "machines/cps/eeprom.h"

#define HOT ARC_HOT("gx063")

#define LINE 1024u         /* 68000 cycles: 384 pixels at 6 MHz, 16 MHz */
#define BLANK 40u
#define SHOWN 224u

uint8_t *gx_rom[R_COUNT];
m68k_fast_t m68k_fast[M68K_FAST_N];
static bool starts;

static struct {
    uint32_t at;           /* 68000 cycles into the frame at the run's start */
    int32_t over;          /* past the frame's end by its last instruction */
    uint8_t running, first, blank;
    uint8_t in[6];         /* the ports: four players, coins, the test switch */
    uint8_t blit[0x80];    /* RAM of TMNT 2's, at 1c0500 */
    uint16_t prot[16];
} M;

/* where the 68000 is in the frame */
HOT static uint32_t now(void) { return M.at + (M.running ? (uint32_t)m68k_cycles_run() : 0); }

int m68k_host_int_ack(int level) {
    (void)level;
    return M68K_INT_ACK_AUTOVECTOR;
}

static inline unsigned ram16(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }

/* ---- the protection ---- */

#ifdef PROT_SSRIDERS
#define WORK(a) ram16(gx_ram + (a) - 0x104000)

HOT static unsigned prot_read(void) {
    const unsigned d = WORK(0x105a0a);
    switch (WORK(0x1058fc)) {
    case 0x100b: return 0x64;
    case 0x6003: return d & 0x0f;
    case 0x6004: return d & 0x1f;
    case 0x6000: return d & 1;
    case 0x0000:
    case 0x6007: return d & 0xff;
    case 0x8abc: {   /* where in the collision table; 1040c8 is the scroll */
        const int y = -(int)WORK(0x105818), x = (int)WORK(0x105cb0) + (int)WORK(0x1040c8) - 6;
        return (unsigned)(((y / 8 - 4) & 0x1f) * 0x40 + ((x / 8 + 12) & 0x3f));
    }
    default: return 0xffff;
    }
}

/* the sprites' order by the hardware from the game's */
HOT static void prot_write(unsigned a, unsigned v, bool high, bool low) {
    (void)v, (void)high, (void)low;
    if ((a & 0x1e) != 2) return;
    unsigned n = 1;
    for (unsigned p = 1; p < 0x100; p <<= 1)
        for (unsigned i = 0; i < 128; i++)
            if (gx_spr[128 * i + 6] == p) gx_spr[128 * i + 1] = (uint8_t)n++;
}
#endif

#ifdef PROT_TMNT2
static float zoom_curve[256];
static const uint8_t *prot_from(uint32_t a) {
    a &= 0xfffffe;
    if (a < 0x80000) return gx_rom[R_MAIN] + a;
    if (a - 0x104000u < 0x4000) return gx_ram + a - 0x104000;
    if (a - 0x180000u < 0x4000) return gx_spr + a - 0x180000;
    return NULL;
}
static unsigned prot_word(uint32_t a) {
    const uint8_t *p = prot_from(a);
    return p ? ram16(p) : 0;
}
static void prot_put(uint32_t a, unsigned v) {
    a &= 0xfffffe;
    if (a < 0x80000) return;
    uint8_t *p = (uint8_t *)prot_from(a);
    if (p) p[0] = (uint8_t)(v >> 8), p[1] = (uint8_t)v;
}
static unsigned prot_read(void) { return 0xffff; }

/* how far a part of a figure is from its middle when it is drawn larger or smaller (MAME's curve) */
HOT static int scaled(int off, int zoom) {
    int z = zoom - 0x4f00;
    if (z > 0) return off + (int)(zoom_curve[z >> 8] * (float)off);
    if (z < 0) {
        z = (z >> 3) + (z >> 4) + (z >> 5) + (z >> 6) + zoom;
        return z > 0 ? off * z / 0x4f00 : 0;
    }
    return off;
}

/* a figure's part made into a sprite */
HOT static void prot_write(unsigned a, unsigned v, bool high, bool low) {
    uint16_t *r = &M.prot[a >> 1 & 15];
    if (high) *r = (uint16_t)((*r & 0xff) | (v & 0xff00));
    if (low) *r = (uint16_t)((*r & 0xff00) | (v & 0xff));
    if ((a & 0x1e) != 0x18 || !high || (M.prot[8] & 0xff00) != 0x8200) return;
    const uint32_t src = M.prot[0] | (M.prot[1] & 0xffu) << 16, dst = M.prot[2] | (M.prot[3] & 0xffu) << 16,
                   mod = M.prot[4] | (M.prot[5] & 0xffu) << 16;
    const bool zlock = (M.prot[8] & 0xff) == 1;
#define MOD(i) prot_word(mod + 2 * (i))
    const unsigned f1 = prot_word(src + 2), f2 = MOD(0), base = f1 & 0x1f, cmod = MOD(21) >> 8;
    unsigned attr1 = f1 >> 2 & 0x3f00;
    const unsigned attr2 = (f1 & 0x380) | (f2 & 0x60);
    int x = (int16_t)prot_word(src + 4), y = (int16_t)prot_word(src + 6);
    const bool keep = (f2 & 0x14) == 0x14, lock = (f2 & 0x3b) == 0x20;
    if (f2 & 0x8000) attr1 |= 0x8000;
    if (keep) attr1 |= 0x4000;
    if (f2 & 0x4000) attr1 ^= 0x1000, x = -x;
    if (!lock) {
        const int zx = (int)MOD(14), zy = keep ? zx : (int)MOD(15);
        x = scaled(x, zx), y = scaled(y, zy);
    }
    if (!zlock) y += (int16_t)MOD(8);
    x += (int16_t)MOD(6), y += (int16_t)MOD(7);
    prot_put(dst, attr1);
    prot_put(dst + 4, prot_word(src));
    prot_put(dst + 8, (unsigned)y & 0xffff);
    prot_put(dst + 12, (unsigned)x & 0xffff);
    prot_put(dst + 24, attr2 | (base != 0x0f && cmod <= 0x1f && !zlock ? cmod : base));
}
#endif

/* ---- the 68000's memory past its ROM and RAM (m68k_fast[]) ---- */

HOT static unsigned io_read(unsigned a) {   /* a byte */
    switch (a >> 16) {
    case 0x14: return a < 0x141000 ? gx_v.pal_ram[a & 0xfff] : 0xff;
    case 0x1c:
        switch (a >> 8 & 0xff) {
        case 0x00: return a & 1 && (a & 0xff) < 8 ? M.in[a >> 1 & 3] : 0xff;
        case 0x01:
            if (!(a & 1)) return 0xff;
            if ((a & 0xff) == 1) return M.in[4];
            if ((a & 0xff) == 3) return ee_read() | 2 | (M.blank ? 0 : 8) | 0x70 | M.in[5];
            return 0xff;
        case 0x05: return M.blit[a & 0x7f];
        case 0x08: return a & 1 ? prot_read() & 0xff : prot_read() >> 8;
        default: return 0xff;
        }
    case 0x5a: {
        const unsigned o = (a >> 1 & 14) | (a & 1);
        return gx_k053244_read(o);
    }
    case 0x5c: return (a & 0xfffc) == 0x600 && (a & 1) ? gx_sound_read(now() / 2, a >> 1 & 1) : 0xff;
    case 0x60: {
        const unsigned o = a >> 1 & 0x1fff;
        return gx_k052109_read(a & 1 ? o + 0x2000 : o);
    }
    default: return 0xff;
    }
}

HOT static void io_write(unsigned a, unsigned v) {   /* a byte */
    switch (a >> 16) {
    case 0x14:
        if (a < 0x141000 && gx_v.pal_ram[a & 0xfff] != v) {
            gx_v.pal_ram[a & 0xfff] = (uint8_t)v;
            gx_v.pal_new[a >> 10 & 3] |= 1u << (a >> 5 & 31);
        }
        break;
    case 0x1c:
        switch (a >> 8 & 0xff) {
        case 0x02:
            if (a & 1) {
                ee_write(v & 1, v >> 2 & 1, v >> 1 & 1);
                gx_v.dim_c = v & 0x18;
                gx_v.sbank = v >> 5 & 1;
            }
            break;
        case 0x03:
            if (a & 1) gx_v.rmrd = v >> 3 & 1, gx_v.dim_v = v >> 4 & 7;
            break;
        case 0x05: M.blit[a & 0x7f] = (uint8_t)v; break;
        case 0x08: prot_write(a, v << 8 | v, !(a & 1), a & 1); break;
        default: break;   /* 04: the watchdog */
        }
        break;
    case 0x5a: gx_k053244_write((a >> 1 & 14) | (a & 1), (uint8_t)v); break;
    case 0x5c:
        if ((a & 0xfffc) == 0x600 && (a & 1)) gx_sound_port(now() / 2, a >> 1 & 1, (uint8_t)v);
        else if ((a & 0xfffe) == 0x604) gx_sound_irq(now() / 2);
        else if ((a & 0xffe0) == 0x700 && (a & 1)) gx_v.pri[a >> 1 & 15] = v & 0x3f;
        break;
    case 0x60: {
        const unsigned o = a >> 1 & 0x1fff;
        gx_k052109_write(a & 1 ? o + 0x2000 : o, (uint8_t)v);
        if (!gx_v.irq_on) m68k_set_irq(0);
        break;
    }
    default: break;
    }
}

HOT unsigned m68k_read_memory_8(unsigned a) { return io_read(a); }
HOT unsigned m68k_read_memory_16(unsigned a) {
    if (a >> 16 == 0x60) return io_read(a) << 8;   /* (MAME's: a word reads the high byte's chip) */
    if (a >> 8 == 0x1c08) return prot_read();
    return io_read(a) << 8 | io_read(a | 1);
}
HOT unsigned m68k_read_memory_32(unsigned a) { return m68k_read_memory_16(a) << 16 | m68k_read_memory_16(a + 2); }
HOT void m68k_write_memory_8(unsigned a, unsigned v) { io_write(a, v & 0xff); }
HOT void m68k_write_memory_16(unsigned a, unsigned v) {
    if (a >> 16 == 0x60) {
        io_write(a, v >> 8 & 0xff);
    } else if (a >> 8 == 0x1c08) {
        prot_write(a, v, true, true);
    } else if ((a & 0xfffffe) == 0x5c0604) {
        gx_sound_irq(now() / 2);
    } else {
        io_write(a, v >> 8 & 0xff);
        io_write(a | 1, v & 0xff);
    }
}
HOT void m68k_write_memory_32(unsigned a, unsigned v) {
    m68k_write_memory_16(a, v >> 16);
    m68k_write_memory_16(a + 2, v & 0xffff);
}

/* ---- */

static bool gx_init(int set, uint8_t *const *region) {
    starts = gx_starts[set];
    for (int i = 0; i < R_COUNT; i++) gx_rom[i] = region[i];
    unsigned any = 0;
    for (unsigned i = 0; i < sizeof nvram; i++) any |= gx_rom[R_EEPROM][i];
    if (any) memcpy(nvram, gx_rom[R_EEPROM], sizeof nvram);   /* the settings as the makers left them */
    else memset(nvram, 0xff, sizeof nvram);
    gx_video_init();
    gx_sound_init();
    for (unsigned p = 0; p < M68K_FAST_N; p++) {
        const unsigned a = p << M68K_FAST_SHIFT;
        m68k_fast[p].rd = a < MAIN_SIZE ? gx_rom[R_MAIN] : NULL;
        m68k_fast[p].wr = NULL;
    }
    m68k_fast[0x104000 >> M68K_FAST_SHIFT].rd = gx_ram - 0x104000;
    m68k_fast[0x104000 >> M68K_FAST_SHIFT].wr = gx_ram - 0x104000;
    m68k_fast[0x180000 >> M68K_FAST_SHIFT].rd = gx_spr - 0x180000;
    m68k_fast[0x180000 >> M68K_FAST_SHIFT].wr = gx_spr - 0x180000;
#ifdef PROT_TMNT2
    for (int i = 0; i < 256; i++) zoom_curve[i] = powf((float)i, 1.891292f) / 599.250121f;
#endif
    m68k_init();
    m68k_set_cpu_type(M68K_CPU_TYPE_68000);
    return true;
}

static void gx_reset(void) {
    memset(&M, 0, sizeof M);
    M.first = 1;
    memset(&E, 0, sizeof E);
    memset(gx_ram, 0, 0x4000);
    memset(gx_spr, 0, 0x4000);
    gx_video_reset();
    gx_sound_reset();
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
    unsigned c = 0xff;
    for (int p = 0; p < 4; p++) {
        const unsigned b = in->p[p];
        unsigned v = 0xff;
        if (b & IN_LEFT) v &= ~0x01u;
        if (b & IN_RIGHT) v &= ~0x02u;
        if (b & IN_UP) v &= ~0x04u;
        if (b & IN_DOWN) v &= ~0x08u;
        if (b & IN_B(0)) v &= ~0x10u;
        if (b & IN_B(1)) v &= ~0x20u;
        if (b & IN_START) v &= starts ? ~0x80u : ~0x10u;
        M.in[p] = (uint8_t)v;
        if (b & IN_COIN) c &= ~(1u << p);
    }
    if (in->service) c &= ~0x10u;
    M.in[4] = (uint8_t)c;
    M.in[5] = in->test ? 0 : 0x80;
}

HOT static void gx_frame(const machine_in_t *in, bool draw) {
    (void)draw;
    inputs(in);
    M.at = (uint32_t)M.over;
    uint32_t end = SHOWN * LINE;
    if (M.first) {   /* the power comes on at the picture's first line */
        M.first = 0;
    } else {
        end += BLANK * LINE;
        M.blank = 1;
        if (gx_v.irq_on) m68k_set_irq(4);
        run_to(BLANK * LINE);
    }
    M.blank = 0;
    gx_video_vblank_end();
    run_to(end);
    M.over = (int32_t)(M.at - end);
    gx_sound_frame(end / 2);
}

static void gx_draw(uint16_t *fb) { gx_video_draw(fb); }

/* ---- save states ---- */

static uint32_t cpu_words[M68K_STATE_WORDS];

static int blocks(machine_block_t *b) {
    int n = gx_sound_blocks(b);
#define B(x) b[n].p = &(x), b[n++].n = sizeof(x)
    B(cpu_words); B(M); B(E); B(gx_v);
#undef B
    b[n].p = gx_ram, b[n++].n = 0x8000;   /* (and gx_spr) */
    return n;
}

static size_t gx_save(uint8_t *to, size_t max) {
    machine_block_t b[16];
    m68k_state_get(cpu_words);
    gx_sound_saving();
    return machine_blocks_save(STATE_MAGIC, b, blocks(b), to, max);
}

static bool gx_load(const uint8_t *from, size_t n) {
    machine_block_t b[16];
    if (!machine_blocks_load(STATE_MAGIC, b, blocks(b), from, n)) return false;
    m68k_state_set(cpu_words);
    gx_sound_loaded();
    return true;
}

static const char *const voices[] = {"FM (YM2151)", "Samples (053260)"};

const machine_t machine = {
    .id = GAME_ID,
    .title = GAME_TITLE,
    .maker = GAME_MAKER,
    .hardware = "68000 16 MHz, Z80, YM2151, 053260",
    .accent = GAME_ACCENT,
    .sets = gx_sets,
    .n_sets = GX_SETS,
    .regions = gx_regions,
    .n_regions = R_COUNT,
    .w = GX_W,
    .h = GX_H,
    .mhz_refresh = 59186,      /* 6 MHz / 384 / 264 */
    .n_fb = 2,
    .audio_rate = 55930,       /* 3579545 / 64 */
    .players = 4,
    .buttons = 2,
    .button = GAME_BUTTON_NAMES,
    .voices = voices,
    .n_voices = 2,
    .init = gx_init,
    .reset = gx_reset,
    .frame = gx_frame,
    .draw = gx_draw,
    .audio_begin = gx_audio_begin,
    .audio = gx_audio,
    .set_voices = gx_set_voices,
    .state_max = 0x14000,
    .save = gx_save,
    .load = gx_load,
    .nvram = nvram,
    .nvram_size = sizeof nvram,
};
