/*
 * frank-arcade — Capcom's boards of two Z80s, 1942 and 1943: the main CPU.
 *
 * A frame runs from line 240, the vertical blank, to the next: 262 lines of
 * 384 clocks at 6 MHz. Nothing goes back from the sound's Z80, so it runs the
 * frame after this one has.
 *
 * 1943's protection is an 8751. At each vertical blank it looks up what the
 * Z80 last wrote in a table of 32 pairs in its ROM and answers with the other
 * half; that, not its program, is here.
 *
 * After MAME's 1942.cpp and 1943.cpp (Paul Leaman, Couriersud and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <string.h>

#include "cap8.h"
#include "cores/z80/z80_core.h"

#define HOT ARC_HOT("cap8")

#define HZ (GAME_1942 ? 3000000u : 6000000u)
#define LINE (HZ / 15625u)            /* clocks: 384 pixels at 6 MHz */
#define LINES 262u
#define BLANK_AT 240u
#define SOUND_CLOCKS(at) (GAME_1942 ? (at) : (at) >> 1)

uint8_t *cap8_rom[R_COUNT];
uint8_t *arc_z80_rpage[32], *arc_z80_wpage[32];
static uint8_t *main_r[32], *main_w[32];
bool cap8_sounding;

static z80_t cpu;
static int run_for;
static struct {
    uint32_t at;           /* clocks into the frame at the run's start */
    uint32_t over;         /* past the last frame's end, by an instruction */
    uint8_t first, bank, control;
    uint8_t in[3], dsw[2];
    uint8_t asked, answer, next;   /* the 8751: the question, its answer, and the one it is on */
    uint32_t answer_at;    /* ~0: none on its way */
} M;

HOT static uint32_t now(void) { return M.at + (uint32_t)(run_for - (cpu.left + cpu.hold)); }

static void bank(unsigned n) {
    M.bank = (uint8_t)n;
    for (int i = 0; i < 8; i++) {
        main_r[16 + i] = cap8_rom[R_MAIN] + 0x10000 + n * 0x4000 + (unsigned)i * 0x800;
        if (!cap8_sounding) arc_z80_rpage[16 + i] = main_r[16 + i];
    }
}

HOT static uint8_t main_read(uint16_t a) {
    switch (a) {
    case 0xc000:
#if GAME_1942
        return M.in[0];
#else
    {   /* bit 3: the vertical blank, lines 240 to 15 */
        const uint32_t line = now() / LINE;
        return (uint8_t)((M.in[0] & ~8u) | (line < LINES - BLANK_AT + 16 ? 8u : 0u));
    }
#endif
    case 0xc001: return M.in[1];
    case 0xc002: return M.in[2];
    case 0xc003: return M.dsw[0];
    case 0xc004: return M.dsw[1];
#if !GAME_1942
    case 0xc007:
        if (now() >= M.answer_at) M.answer = M.next, M.answer_at = ~0u;
        return M.answer;
#endif
    default: break;
    }
#if !GAME_1942
    if (a >= 0xd800 && a < 0xd808) return cap8_v.scroll[a & 7];
#else
    if (a >= 0xd800 && a < 0xdc00) return cap8_v.bg[a & 0x3ff];
#endif
    return GAME_1942 ? 0xff : 0;
}

HOT static void main_write(uint16_t a, uint8_t v) {
#if GAME_1942
    if (a >= 0xd800 && a < 0xdc00) {
        cap8_v.bg[a & 0x3ff] = v;
        return;
    }
    if (a >= 0xcc00 && a < 0xcc80) {
        cap8_f->sprites[a & 0x7f] = v;
        return;
    }
#else
    if (a >= 0xd800 && a < 0xd808) {
        if (a == 0xd806) cap8_v.layers = v;
        cap8_v.scroll[a & 7] = v;
        return;
    }
#endif
    switch (a) {
    case 0xc800: cap8_sound_latch(SOUND_CLOCKS(now()), 0, v); break;
    case 0xc804: {
        const unsigned reset = GAME_1942 ? 0x10 : 0x20;
        if ((v ^ M.control) & reset) cap8_sound_hold(SOUND_CLOCKS(now()), v & reset);
#if !GAME_1942
        if ((v ^ M.control) & 0x1c) bank(v >> 2 & 7);
        cap8_v.chars = v >> 7;
#endif
        M.control = v;
        break;
    }
#if GAME_1942
    case 0xc801: cap8_sound_latch(SOUND_CLOCKS(now()), 1, v); break;
    case 0xc802:
    case 0xc803: cap8_v.scroll[a & 1] = v; break;
    case 0xc805: cap8_v.bank = v & 3; break;
    case 0xc806: bank(v & 3); break;
#else
    case 0xc806:
        for (unsigned i = 0; i < 128; i++) memcpy(cap8_v.drawn + i * 4, cap8_f->sprites + i * 32, 4);
        break;
    case 0xc807: M.asked = v; break;
#endif
    default: break;
    }
}

HOT uint8_t arc_z80_cb_read(uint16_t a) { return cap8_sounding ? cap8_sound_read(a) : main_read(a); }
HOT void arc_z80_cb_write(uint16_t a, uint8_t v) {
    if (cap8_sounding) cap8_sound_write(a, v);
    else main_write(a, v);
}
uint8_t arc_z80_cb_in(uint16_t p) { (void)p; return 0xff; }
void arc_z80_cb_out(uint16_t p, uint8_t v) { (void)p, (void)v; }
void arc_z80_cb_iff(z80_t *z) { (void)z; }

/* ---- */

static bool cap8_init(int set, uint8_t *const *region) {
    (void)set;
    for (int i = 0; i < R_COUNT; i++) cap8_rom[i] = region[i];
    cap8_sound_init();
    return cap8_video_init();
}

/* machine_fast's own: the programs, faster there than in the PSRAM */
static void cap8_reset(void) {
    uint8_t dsw[2];
    memcpy(dsw, M.dsw, sizeof dsw);
    memset(&M, 0, sizeof M);
    memcpy(M.dsw, dsw, sizeof dsw);
    M.first = 1, M.answer_at = ~0u;
    cap8_fast_t *f = cap8_f;
    memset(f, 0, sizeof *f);
    memcpy(f->rom, cap8_rom[R_MAIN], sizeof f->rom);
    memcpy(f->sound_rom, cap8_rom[R_SOUND], GAME_1942 ? 0x4000 : 0x8000);
    memset(&cap8_v, 0, sizeof cap8_v);
    memset(main_r, 0, sizeof main_r);
    memset(main_w, 0, sizeof main_w);
    for (unsigned i = 0; i < 16; i++) main_r[i] = f->rom + i * 0x800;
    main_r[26] = main_w[26] = f->video;                       /* d000 */
    for (unsigned i = 0; i < 2; i++) {
        main_r[28 + i] = main_w[28 + i] = f->ram + i * 0x800;   /* e000 */
        if (!GAME_1942) main_r[30 + i] = main_w[30 + i] = f->sprites + i * 0x800;
    }
    bank(0);
    cpu.irq_once = 1;
    z80_core_reset(&cpu);
    cpu.irq_once = 1;
    cap8_sound_reset();
}

HOT static void run_to(uint32_t at) {
    if ((int32_t)(at - M.at) <= 0) return;
    run_for = (int)(at - M.at);
    const int left = z80_core_run(&cpu, run_for);
    M.at += (uint32_t)(run_for - left);
    run_for = 0, cpu.left = cpu.hold = 0;
}

static void inputs(const machine_in_t *in) {
    unsigned c = 0xff;
    for (int p = 0; p < 2; p++) {
        const unsigned b = in->p[p];
        unsigned v = 0xff;
        if (b & IN_RIGHT) v &= ~0x01u;
        if (b & IN_LEFT) v &= ~0x02u;
        if (b & IN_DOWN) v &= ~0x04u;
        if (b & IN_UP) v &= ~0x08u;
        if (b & IN_B(0)) v &= ~0x10u;
        if (b & IN_B(1)) v &= ~0x20u;
        M.in[1 + p] = (uint8_t)v;
        if (b & IN_START) c &= ~(1u << p);
        if (b & IN_COIN) c &= p ? ~0x40u : ~0x80u;
    }
    if (!GAME_1942) c = (c & 0x3f) | (c >> 1 & 0x40) | (c << 1 & 0x80);   /* (its first slot is the other bit) */
    if (GAME_1942 && in->service) c &= ~0x10u;
    M.in[0] = (uint8_t)c;
}

HOT static void cap8_frame(const machine_in_t *in, bool draw) {
    (void)draw;
    inputs(in);
    memcpy(arc_z80_rpage, main_r, sizeof main_r);
    memcpy(arc_z80_wpage, main_w, sizeof main_w);
    const unsigned from = M.first ? LINES - BLANK_AT : 0;   /* the power comes on at line 0 */
    const uint32_t start = from * LINE;
    M.first = 0;
    M.at = start + M.over;
#if !GAME_1942
    if (!from) {   /* the 8751: 556 of its cycles, 24 of the Z80's clocks each */
        const uint8_t *t = cap8_rom[R_MCU] + 0x800;
        for (int i = 0; i < 32; i++)
            if (t[2 * i] == M.asked) M.next = t[2 * i + 1];
        M.answer_at = 556 * 24;
    }
#endif
    for (unsigned i = from; i < LINES; i++) {
        const unsigned line = (BLANK_AT + i) % LINES;
#if GAME_1942
        const unsigned irq = cap8_rom[R_PROMS][0x600 + (line & 0xff)];
        const bool snd = irq & 4;
        if (irq & 8) {
            run_to(i * LINE);
            cpu.irq = Z80_IRQ(0xc7 | (irq << 3 & 0x18));
        }
#else
        const bool snd = line % 64 == 32;
        if (line == 144 || line == 240) {
            run_to(i * LINE);
            cpu.irq = Z80_IRQ(0xff);
        }
#endif
        if (snd) {
            run_to(i * LINE);
            cap8_sound_irq(SOUND_CLOCKS(i * LINE - start));
        }
    }
    run_to(LINES * LINE);
    M.over = M.at - LINES * LINE;
#if !GAME_1942
    if (M.answer_at != ~0u) M.answer = M.next, M.answer_at = ~0u;
#endif
    cap8_sounding = true;
    cap8_sound_frame(SOUND_CLOCKS(LINES * LINE - start));
    cap8_sounding = false;
}

/* ---- the DIP switches ---- */

static void cap8_set_dips(const uint8_t *o) {
    M.dsw[0] = GAME_1942 ? 0xf7 : 0xff;   /* (1942's bit 3: an upright cabinet) */
    M.dsw[1] = 0xff;
    for (int i = 0; i < GAME_DIPS; i++) {
        const machine_dip_t *d = &cap8_dips[i];
        const unsigned k = o && o[i] < d->count ? o[i] : d->def;
        M.dsw[d->port] = (uint8_t)((M.dsw[d->port] & ~d->mask) | d->values[k]);
    }
}

/* ---- save states ---- */

#define STATE_MAGIC (GAME_1942 ? 0x31323449u : 0x31333449u)   /* "I421", "I431" */

static int blocks(machine_block_t *b) {
    int n = cap8_sound_blocks(b);
    b[n].p = &cpu, b[n++].n = sizeof cpu;
    b[n].p = &M, b[n++].n = sizeof M;
    b[n].p = &cap8_v, b[n++].n = sizeof cap8_v;
    b[n].p = cap8_f->ram, b[n++].n = sizeof *cap8_f - offsetof(cap8_fast_t, ram);
    return n;
}

static size_t cap8_save(uint8_t *to, size_t max) {
    machine_block_t b[16];
    cap8_sound_saving();
    return machine_blocks_save(STATE_MAGIC, b, blocks(b), to, max);
}

static bool cap8_load(const uint8_t *from, size_t n) {
    machine_block_t b[16];
    uint8_t dsw[2];
    memcpy(dsw, M.dsw, sizeof dsw);
    if (!machine_blocks_load(STATE_MAGIC, b, blocks(b), from, n)) return false;
    memcpy(M.dsw, dsw, sizeof dsw);   /* the switches are as they are set now */
    bank(M.bank);
    cap8_sound_loaded();
    return true;
}

static const char *const voices[] = {
#if GAME_1942
    "Sound chip 1", "Sound chip 2",
#else
    "FM", "Square waves, noise",
#endif
};

const machine_t machine = {
    .id = GAME_ID,
    .title = GAME_TITLE,
    .maker = GAME_MAKER,
    .hardware = GAME_HARDWARE,
    .accent = GAME_ACCENT,
    .sets = cap8_sets,
    .n_sets = GAME_SETS,
    .regions = cap8_regions,
    .n_regions = R_COUNT,
    .w = CAP8_W,
    .h = CAP8_H,
    .mhz_refresh = 59637,      /* 6 MHz / 384 / 262 */
    .rgb444 = true,
    .n_fb = 2,
    .display = DISPLAY_800,
    .audio_rate = 46875,       /* 1.5 MHz / 32 */
    .players = 2,
    .buttons = 2,
    .button = {GAME_BUTTONS},
    .dips = cap8_dips,
    .n_dips = GAME_DIPS,
    .voices = voices,
    .n_voices = 2,
    .init = cap8_init,
    .reset = cap8_reset,
    .frame = cap8_frame,
    .draw = cap8_video_draw,
    .audio_begin = cap8_audio_begin,
    .audio = cap8_audio,
    .set_dips = cap8_set_dips,
    .set_voices = cap8_set_voices,
    .state_max = 0x8000,
    .save = cap8_save,
    .load = cap8_load,
};
