/*
 * frank-arcade — Konami's board of 1992: X-Men.
 *
 * A 68000 at 16 MHz, a Z80 at 8 MHz (gx065_sound.c), Konami's 052109, 053246
 * with the 053247, and 053251 (gx_video.c). A frame runs from the vertical
 * blank's start to the next: its interrupt, at the counter's line 0 the one
 * that says the sprites are taken, the scroll registers latched, 224 lines,
 * then the picture.
 *
 * After MAME's xmen.cpp (Nicola Salmoria; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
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
#define SPRITES_IRQ 24u    /* lines after the blank's start */

uint8_t *gx_rom[R_COUNT];
m68k_fast_t m68k_fast[M68K_FAST_N];

static struct {
    uint32_t at;           /* 68000 cycles into the frame at the run's start */
    int32_t over;          /* past the frame's end by its last instruction */
    uint8_t running, first;
    uint8_t irq3, irq5;    /* pulled: the vertical blank's, the sprites' */
    uint8_t in[6];         /* the ports: players 2, 4, 1, 3; the services, starts and test */
    uint8_t irq5_on, sound_irq, volume, active;
} M;

/* where the 68000 is in the frame */
HOT static uint32_t now(void) { return M.at + (M.running ? (uint32_t)m68k_cycles_run() : 0); }

int m68k_host_int_ack(int level) {
    (void)level;
    return M68K_INT_ACK_AUTOVECTOR;
}

static void irqs(void) { m68k_set_irq(M.irq5 ? 5 : M.irq3 ? 3 : 0); }

/* ---- the 68000's memory past its ROM and RAM (m68k_fast[]) ---- */

HOT static unsigned io_read(unsigned a) {   /* a byte */
    switch (a >> 12) {
    case 0x104: return gx_pal_ram[a & 0xfff];
    case 0x108:
        if ((a & 0xffe1) == 0x8041) {
            const unsigned r = a >> 1 & 15;
            return r == 10 ? gx_sound_read(now() / 2, 0) : 0;
        }
        return 0;
    case 0x10a:
        switch (a & 0xfff) {
        case 0: return M.in[1];
        case 1: return M.in[0];
        case 2: return M.in[3];
        case 3: return M.in[2];
        case 4: return M.in[5];
        case 5: return M.in[4] | (ee_read() & 1u) << 6 | 0x80;
        case 12:
        case 13: return gx_k053244_read(a & 1);
        default: return 0;
        }
    default:
        if (a - 0x18c000u < 0xc000u) return a & 1 ? gx_k052109_read((a - 0x18c000u) >> 1) : 0;
        return 0;
    }
}

HOT static void io_write(unsigned a, unsigned v) {   /* a byte */
    switch (a >> 12) {
    case 0x104:
        if (gx_pal_ram[a & 0xfff] != v) {
            gx_pal_ram[a & 0xfff] = (uint8_t)v;
            gx_v.pal_new[a >> 10 & 3] |= 1u << (a >> 5 & 31);
        }
        break;
    case 0x108:
        if (a == 0x108001) {
            ee_write(v >> 2 & 1, v >> 3 & 1, v >> 4 & 1);
            M.irq5_on = v >> 5 & 1;
            if (!M.irq5_on && M.irq5) M.irq5 = 0, irqs();
        } else if (a == 0x108000) {
            gx_v.sbank = v & 1, gx_v.rmrd = v >> 1 & 1;
            if (!M.sound_irq && (v & 4)) gx_sound_irq(now() / 2);
            M.sound_irq = v & 4;
        } else if ((a & 0xfff8) == 0x8020) {
            gx_k053244_write(a & 7, (uint8_t)v);
        } else if ((a & 0xffe1) == 0x8041) {
            const unsigned r = a >> 1 & 15;
            if (r == 6 || r == 7) {
                gx_sound_port(now() / 2, r & 1, (uint8_t)v);
            } else if (r == 0 || r == 2 || r == 3) {
                if (r == 0) M.active = (uint8_t)v;
                else if (r == 2) M.volume = 0;
                else if (v && M.volume < 64) M.volume++;
                gx_sound_volume(now() / 2, M.active, M.volume);
            }
        } else if ((a & 0xffe1) == 0x8061) {
            gx_v.pri[a >> 1 & 15] = v & 0x3f;
        }
        break;
    default:
        if (a - 0x18c000u < 0xc000u && (a & 1)) {
            gx_k052109_write((a - 0x18c000u) >> 1, (uint8_t)v);
            if (!gx_v.irq_on && M.irq3) M.irq3 = 0, irqs();
        }
        break;
    }
}

HOT unsigned m68k_read_memory_8(unsigned a) { return io_read(a); }
HOT unsigned m68k_read_memory_16(unsigned a) { return io_read(a) << 8 | io_read(a | 1); }
HOT unsigned m68k_read_memory_32(unsigned a) { return m68k_read_memory_16(a) << 16 | m68k_read_memory_16(a + 2); }
HOT void m68k_write_memory_8(unsigned a, unsigned v) { io_write(a, v & 0xff); }
HOT void m68k_write_memory_16(unsigned a, unsigned v) {
    io_write(a, v >> 8 & 0xff);
    io_write(a | 1, v & 0xff);
}
HOT void m68k_write_memory_32(unsigned a, unsigned v) {
    m68k_write_memory_16(a, v >> 16);
    m68k_write_memory_16(a + 2, v & 0xffff);
}

/* ---- */

static bool gx_init(int set, uint8_t *const *region) {
    if (!gx_sprites_init(set)) return false;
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
    m68k_fast[0x110000 >> M68K_FAST_SHIFT].rd = gx_ram - 0x110000;
    m68k_fast[0x110000 >> M68K_FAST_SHIFT].wr = gx_ram - 0x110000;
    m68k_fast[0x100000 >> M68K_FAST_SHIFT].rd = gx_spr - 0x100000;
    m68k_fast[0x100000 >> M68K_FAST_SHIFT].wr = gx_spr - 0x100000;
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
    static const uint8_t port[4] = {2, 0, 3, 1};
    unsigned service = 0x3f, start = 0xff;
    for (int p = 0; p < 4; p++) {
        const unsigned b = in->p[p];
        unsigned v = 0xff;
        if (b & IN_LEFT) v &= ~0x01u;
        if (b & IN_RIGHT) v &= ~0x02u;
        if (b & IN_UP) v &= ~0x04u;
        if (b & IN_DOWN) v &= ~0x08u;
        if (b & IN_B(0)) v &= ~0x10u;
        if (b & IN_B(1)) v &= ~0x20u;
        if (b & IN_B(2)) v &= ~0x40u;
        if (b & IN_COIN) v &= ~0x80u;
        M.in[port[p]] = (uint8_t)v;
        if (b & IN_START) start &= ~(1u << p);
    }
    if (in->service) service &= ~1u;
    if (in->test) start &= ~0x40u;
    M.in[4] = (uint8_t)service, M.in[5] = (uint8_t)start;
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
        if (gx_v.irq_on) M.irq3 = 1, irqs();
        run_to(SPRITES_IRQ * LINE);
        if (M.irq5_on && (gx_v.sreg[5] & 0x10)) M.irq5 = 1, irqs();
        run_to(BLANK * LINE);
    }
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
    B(cpu_words); B(M); B(E); B(gx_v); B(gx_pal_ram);
#undef B
    b[n].p = gx_ram, b[n++].n = 0x8000;   /* (gx_spr and the Z80's too) */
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

static const char *const voices[] = {"FM (YM2151)", "Samples (054539)"};

const machine_t machine = {
    .id = GAME_ID,
    .title = GAME_TITLE,
    .maker = GAME_MAKER,
    .hardware = "68000 16 MHz, Z80, YM2151, 054539",
    .accent = GAME_ACCENT,
    .sets = gx_sets,
    .n_sets = GX_SETS,
    .regions = gx_regions,
    .n_regions = R_COUNT,
    .w = GX_W,
    .h = GX_H,
    .mhz_refresh = 59186,      /* 6 MHz / 384 / 264 */
    .n_fb = 2,
    .audio_rate = 62500,       /* 4 MHz / 64 */
    .players = 4,
    .buttons = 3,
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
    .state_max = 0x18000,
    .save = gx_save,
    .load = gx_load,
    .store = &gx_store,
    .nvram = nvram,
    .nvram_size = sizeof nvram,
};
