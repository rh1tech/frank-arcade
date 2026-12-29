/*
 * frank-arcade — Teenage Mutant Ninja Turtles (Konami, 1989): the board.
 *
 * A 68000 at 8 MHz, a Z80 at 3.58 MHz (tmnt_sound.c), Konami's 052109 and
 * 051960 (tmnt_video.c). A frame runs from the vertical blank's start to the
 * next: the interrupt and the sprites' DMA, 40 lines of blank, the scroll
 * registers latched, 224 lines, then the picture.
 *
 * After MAME's tmnt.cpp (Nicola Salmoria and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "m68k.h"
#include "m68kcpu.h"
#include "m68k_state.h"
#include "tmnt.h"

#define HOT ARC_HOT("tmnt")

#define LINE 512u          /* 68000 cycles: 384 pixels at 6 MHz, 8 MHz */
#define BLANK 40u
#define SHOWN 224u

uint8_t *tmnt_rom[R_COUNT];
m68k_fast_t m68k_fast[M68K_FAST_N];

/* the 68000's 16 KB, behind the two frame buffers */
#define FB_BYTES (2u * TMNT_W * TMNT_H * 2u)
#define ram (machine_fast + FB_BYTES)
#define RAM_SIZE 0x4000u
_Static_assert(FB_BYTES + RAM_SIZE <= MACHINE_FAST, "TMNT's memory");

static struct {
    uint32_t at;           /* 68000 cycles into the frame at the run's start */
    int32_t over;          /* past the frame's end by its last instruction */
    uint8_t irq5_on, snd_last, running, first;
    uint8_t dsw[3];
    uint16_t in[5];        /* the ports: coins, players */
} M;

/* where the 68000 is in the frame */
HOT static uint32_t now(void) { return M.at + (M.running ? (uint32_t)m68k_cycles_run() : 0); }

int m68k_host_int_ack(int level) {
    (void)level;
    return M68K_INT_ACK_AUTOVECTOR;
}

/* ---- the 68000's memory past its ROM and RAM (m68k_fast[]) ---- */

HOT static unsigned io_read(unsigned a) {   /* a byte */
    switch (a >> 16) {
    case 0x08: return a & 1 ? tmnt_v.pal_ram[a >> 1 & 0x7ff] : 0;
    case 0x0a:
        if (!(a & 1)) return 0xff;
        switch (a & 0x1f) {
        case 0x01: return M.in[0];
        case 0x03: return M.in[1];
        case 0x05: return M.in[2];
        case 0x07: return M.in[3];
        case 0x11: return M.dsw[0];
        case 0x13: return M.dsw[1];
        case 0x15: return M.in[4];
        case 0x19: return M.dsw[2];
        default: return 0xff;
        }
    case 0x10: {
        const unsigned w = a >> 1, o = (w & 0x3000) >> 1 | (w & 0x7ff);
        return tmnt_k052109_read(a & 1 ? o + 0x2000 : o);
    }
    case 0x14:
        if (a & 0x400) return tmnt_k051960_read(a & 0x3ff);
        return tmnt_k051937_read(a & 7, now());
    default: return 0;
    }
}

HOT static void io_write(unsigned a, unsigned v) {
    switch (a >> 16) {
    case 0x08:
        if (a & 1) {
            const unsigned i = a >> 1 & 0x7ff;
            tmnt_v.pal_ram[i] = (uint8_t)v;
            tmnt_v.pal[i >> 1] = (uint16_t)((tmnt_v.pal_ram[i & ~1u] << 8 | tmnt_v.pal_ram[i | 1]) & 0x7fff);
        }
        break;
    case 0x0a:
        switch (a & 0x1f) {
        case 0x00:
        case 0x01:
            if (M.snd_last && !(v & 8)) tmnt_sound_irq(now());
            M.snd_last = v & 8;
            M.irq5_on = v & 0x20;
            if (!M.irq5_on) m68k_set_irq(0);
            tmnt_v.rmrd = v >> 7 & 1;
            break;
        case 0x09: tmnt_sound_latch(now(), (uint8_t)v); break;
        default: break;   /* 10: the watchdog */
        }
        break;
    case 0x0c:
        if (a <= 0x0c0001) tmnt_v.priority = v >> 2 & 3;
        break;
    case 0x10: {
        const unsigned w = a >> 1, o = (w & 0x3000) >> 1 | (w & 0x7ff);
        tmnt_k052109_write(a & 1 ? o + 0x2000 : o, (uint8_t)v);
        break;
    }
    case 0x14:
        if (a & 0x400) tmnt_v.sprite_ram[a & 0x3ff] = (uint8_t)v;
        else tmnt_k051937_write(a & 7, (uint8_t)v);
        break;
    default: break;
    }
}

HOT unsigned m68k_read_memory_8(unsigned a) { return io_read(a); }
HOT unsigned m68k_read_memory_16(unsigned a) {
    if (a >> 16 == 0x10) return io_read(a) << 8;   /* (MAME's: a word reads the high byte's chip) */
    return io_read(a) << 8 | io_read(a | 1);
}
HOT unsigned m68k_read_memory_32(unsigned a) { return m68k_read_memory_16(a) << 16 | m68k_read_memory_16(a + 2); }
HOT void m68k_write_memory_8(unsigned a, unsigned v) { io_write(a, v & 0xff); }
HOT void m68k_write_memory_16(unsigned a, unsigned v) {
    if (a >> 16 == 0x10) {
        io_write(a, v >> 8 & 0xff);
    } else if (a >> 16 == 0x0a || a >> 16 == 0x0c) {   /* registers of the low byte */
        io_write(a | 1, v & 0xff);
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

static bool two_players;   /* the 2-player cabinets have start buttons */

static bool tmnt_init(int set, uint8_t *const *region) {
    two_players = strchr(tmnt_sets[set].name, '2') != NULL;
    for (int i = 0; i < R_COUNT; i++) tmnt_rom[i] = region[i];
    tmnt_video_init();
    tmnt_sound_init();
    for (unsigned p = 0; p < M68K_FAST_N; p++) {
        const unsigned a = p << M68K_FAST_SHIFT;
        m68k_fast[p].rd = a < 0x60000 ? tmnt_rom[R_MAIN] : a >> M68K_FAST_SHIFT == 0x60000 >> M68K_FAST_SHIFT ? ram - 0x60000 : NULL;
        m68k_fast[p].wr = a == 0x60000 ? ram - 0x60000 : NULL;
    }
    m68k_init();
    m68k_set_cpu_type(M68K_CPU_TYPE_68000);
    return true;
}

static void tmnt_reset(void) {
    uint8_t dsw[3];
    memcpy(dsw, M.dsw, sizeof dsw);
    memset(&M, 0, sizeof M);
    memcpy(M.dsw, dsw, sizeof dsw);
    M.first = 1;
    memset(ram, 0, RAM_SIZE);
    tmnt_video_reset();
    tmnt_sound_reset();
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
        if (b & IN_START) v &= two_players ? ~0x80u : ~0x10u;   /* no start buttons for four: attack starts */
        if (b & IN_B(1)) v &= ~0x20u;
        M.in[p + 1] = (uint16_t)v;
        if (b & IN_COIN) c &= ~(1u << p);
    }
    if (in->service) c &= ~0x10u;
    M.in[0] = (uint16_t)c;
}

HOT static void tmnt_frame(const machine_in_t *in, bool draw) {
    (void)draw;
    inputs(in);
    M.at = (uint32_t)M.over;
    uint32_t end = SHOWN * LINE;
    if (M.first) {   /* the power comes on at the picture's first line */
        M.first = 0;
    } else {
        end += BLANK * LINE;
        if (M.irq5_on) m68k_set_irq(5);
        tmnt_video_vblank();
        run_to(BLANK * LINE);
    }
    tmnt_video_vblank_end();
    run_to(end);
    M.over = (int32_t)(M.at - end);
    tmnt_sound_frame(end);
}

static void tmnt_draw(uint16_t *fb) { tmnt_video_draw(fb); }

/* ---- the DIP switches ---- */

static const char *const coin_opt[] = {"1 coin 1 credit", "1 coin 2 credits", "1 coin 3 credits", "1 coin 4 credits",
                                       "1 coin 5 credits", "2 coins 1 credit", "3 coins 1 credit", "4 coins 1 credit"};
static const uint16_t coin_val[] = {0x0f, 0x0e, 0x0d, 0x0c, 0x0b, 0x08, 0x05, 0x02};
static const char *const lives_opt[] = {"1", "2", "3", "5"};
static const uint16_t lives_val[] = {3, 2, 1, 0};
static const char *const diff_opt[] = {"Easy", "Normal", "Difficult", "Very difficult"};
static const uint16_t diff_val[] = {0x60, 0x40, 0x20, 0x00};
static const char *const onoff[] = {"Off", "On"};
static const uint16_t demo_val[] = {0x80, 0x00}, test_val[] = {0x04, 0x00};
static const machine_dip_t dips[] = {
    {"Lives", "Turtles to a credit.", 1, 1, 4, 0x03, lives_opt, lives_val},
    {"Difficulty", "How hard the game is.", 1, 1, 4, 0x60, diff_opt, diff_val},
    {"Demo sounds", "Sound while nobody plays.", 1, 1, 2, 0x80, onoff, demo_val},
    {"Coinage", "Credits a coin gives.", 0, 0, 8, 0x0f, coin_opt, coin_val},
    {"Test mode", "The board's own test screens. Reset the game to enter or leave.", 2, 0, 2, 0x04, onoff, test_val},
};
#define N_DIPS ((int)(sizeof dips / sizeof *dips))

static void tmnt_dips(const uint8_t *o) {
    M.dsw[0] = M.dsw[1] = M.dsw[2] = 0xff;
    for (int i = 0; i < N_DIPS; i++) {
        const machine_dip_t *d = &dips[i];
        const unsigned k = o && o[i] < d->count ? o[i] : d->def;
        M.dsw[d->port] = (uint8_t)((M.dsw[d->port] & ~d->mask) | d->values[k]);
    }
}

/* ---- save states ---- */

#define STATE_MAGIC 0x31544d54u   /* "TMT1" */
static uint32_t cpu_words[M68K_STATE_WORDS];

static int blocks(machine_block_t *b) {
    int n = tmnt_sound_blocks(b);
    b[n].p = cpu_words, b[n++].n = sizeof cpu_words;
    b[n].p = &M, b[n++].n = sizeof M;
    b[n].p = &tmnt_v, b[n++].n = sizeof tmnt_v;
    b[n].p = ram, b[n++].n = RAM_SIZE;
    return n;
}

static size_t tmnt_save(uint8_t *to, size_t max) {
    machine_block_t b[16];
    m68k_state_get(cpu_words);
    tmnt_sound_saving();
    return machine_blocks_save(STATE_MAGIC, b, blocks(b), to, max);
}

static bool tmnt_load(const uint8_t *from, size_t n) {
    machine_block_t b[16];
    uint8_t dsw[3];
    memcpy(dsw, M.dsw, sizeof dsw);
    if (!machine_blocks_load(STATE_MAGIC, b, blocks(b), from, n)) return false;
    memcpy(M.dsw, dsw, sizeof dsw);   /* the switches are as they are set now */
    m68k_state_set(cpu_words);
    tmnt_sound_loaded();
    return true;
}

static const char *const voices[] = {"FM (YM2151)", "Samples (007232)", "Speech (uPD7759)", "Title music"};

const machine_t machine = {
    .id = "tmnt",
    .title = "Teenage Mutant Ninja Turtles",
    .maker = "Konami, 1989",
    .hardware = "68000 8 MHz, Z80, YM2151, 007232, uPD7759",
    .accent = {0x3f, 0xc0, 0x4a},
    .sets = tmnt_sets,
    .n_sets = 12,
    .regions = tmnt_regions,
    .n_regions = R_COUNT,
    .w = TMNT_W,
    .h = TMNT_H,
    .mhz_refresh = 59186,      /* 6 MHz / 384 / 264 */
    .n_fb = 2,
    .audio_rate = 55930,       /* 3579545 / 64 */
    .players = 4,
    .buttons = 2,
    .button = {"Attack", "Jump"},
    .dips = dips,
    .n_dips = N_DIPS,
    .voices = voices,
    .n_voices = 4,
    .init = tmnt_init,
    .reset = tmnt_reset,
    .frame = tmnt_frame,
    .draw = tmnt_draw,
    .audio_begin = tmnt_audio_begin,
    .audio = tmnt_audio,
    .set_dips = tmnt_dips,
    .set_voices = tmnt_set_voices,
    .state_max = 0xc000,
    .save = tmnt_save,
    .load = tmnt_load,
};
