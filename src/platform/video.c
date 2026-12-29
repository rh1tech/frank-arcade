/*
 * frank-arcade — the picture (video.h), after frank-neogeo's neo_video.c.
 *
 * The machine's frame buffers are the first bytes of machine_fast: two of
 * them take turns (the back one is drawn, then shown whole from the next
 * vertical blank), or one, drawn behind the beam. They are BGR555 lines
 * doubled both ways in a window in the middle of the mode. The menus' screen
 * takes all of machine_fast; the caller puts the machine's bytes aside.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "video.h"

#include <stdio.h>
#include <string.h>

#include "frank/flash.h"
#include "frank/platform.h"
#include "frank/video.h"
#include "hardware/sync.h"
#include "machines/machine.h"
#include "pico/stdlib.h"

#ifndef ARC_TALL
#define ARC_TALL 0             /* an upright machine: the menus are wider than its picture */
#endif

#define UI_W 640
#define UI_H 480

static volatile bool ui_on = true;
static uint16_t *fb[2];
static volatile uint32_t beam, beam_top;       /* the machine's rows shown since the start; at this frame's first */
static bool rgb444;
static uint32_t mw, mh;                      /* machine.w, .h: read in the line IRQ, so not from flash */
static uint16_t *volatile shown;             /* the line IRQ's; NULL: black */
static uint16_t *volatile next_shown;        /* taken at row 0 */
static int back;

static bool (*machine_work)(uint32_t);         /* machine.work, not read from flash */
static bool fit;                             /* 5 pixels as 8, both ways: 400 wide in 640 */
/* an upright machine's picture, taller than wide: its pixels are not square. At 800x600 a pixel twice across and two rows
 * as three (the middle one half of each); at 640x480 three pixels for two, and five rows for four. Of one not 384 but
 * 256 high three rows are seven (two of those half and half), or four seven: again 3 by 4 on the screen */
static bool tall, short_tall;
static frank_window_t game_window;
static frank_window_t ui_window;             /* the same mode as the machine: a switch loses the monitor for a second */
static bool ui_big;                          /* the menus' 640x480 as 800x600 */
static uint16_t ui_pal[256];                 /* RGB444, for that */
static volatile bool ui_dark;                /* its palette is all black: the machine's bytes may be there still */

/* the machine's own refresh, near enough for the sound to make up the rest: UMK3's 54.7 Hz, CPS's 59.64.
 * A 800x600 picture at 50.4 MHz (504 / 10): 1400 x 658, 1350 x 626; or 640x480 at 25.2: 800 x 576, 800 x 528 */
static const frank_timing_t *game_timing(void) {
    static const frank_timing_t big[2] = {
        {.pixel_hz = 50400000, .h_active = 800, .h_fp = 40, .h_sync = 128, .h_bp = 432, .v_active = 600, .v_fp = 1, .v_sync = 4, .v_bp = 53, .hz = 55},
        {.pixel_hz = 50400000, .h_active = 800, .h_fp = 40, .h_sync = 128, .h_bp = 382, .v_active = 600, .v_fp = 1, .v_sync = 4, .v_bp = 21, .hz = 60},
    }, vga[2] = {
        {.pixel_hz = 25200000, .h_active = 640, .h_fp = 16, .h_sync = 96, .h_bp = 48, .v_active = 480, .v_fp = 10, .v_sync = 2, .v_bp = 84, .hz = 55},
        {.pixel_hz = 25200000, .h_active = 640, .h_fp = 16, .h_sync = 96, .h_bp = 48, .v_active = 480, .v_fp = 10, .v_sync = 2, .v_bp = 36, .hz = 60},
    };
    return &(fit ? vga : big)[machine.mhz_refresh > 57000];
}

/* ---- the CRT look ---- */

static volatile uint8_t scan_flags, grille;
static uint32_t grille_row = ~0u;
/* a line of the picture at full width, or of the menu's 640 as 800 (640x480
 * machines have it as it is) */
#define LINE_W ((ARC_W * 2 > 640 || ARC_TALL) && ARC_W * 2 < UI_W * 5 / 4 ? UI_W * 5 / 4 : ARC_W * 2)
static uint16_t grille_buf[LINE_W] __attribute__((aligned(4)));

/* BGR555 at 3/4: each channel less its quarter */
#define DIM34(c) ((uint16_t)((c) - (((c) >> 2) & 0x1CE7)))

static void __not_in_flash_func(grille_line)(const uint16_t *src) {
    const uint32_t *s2 = (const uint32_t *)src;
    uint32_t *d = (uint32_t *)grille_buf;
    if (rgb444) {
        for (uint32_t x = 0; x < mw / 2; x++) {
            const uint32_t v = s2[x], a = v & 0xFFF, b = v >> 16 & 0xFFF;
            d[2 * x] = a | (a - (a >> 2 & 0x333)) << 16;
            d[2 * x + 1] = b | (b - (b >> 2 & 0x333)) << 16;
        }
        return;
    }
    for (uint32_t x = 0; x < mw / 2; x++) {
        const uint32_t v = s2[x], a = v & 0x7FFF, b = v >> 16 & 0x7FFF;
        d[2 * x] = a | (uint32_t)DIM34(a) << 16;
        d[2 * x + 1] = b | (uint32_t)DIM34(b) << 16;
    }
}

/* a row in 8/5 of its width: what falls between two pixels is half of each */
static void __not_in_flash_func(fit_line)(const uint16_t *s) {
    const uint32_t m = rgb444 ? 0xEEE : 0x7BDE;
#define HALF(a, b) ((uint16_t)(((a) & (b)) + ((((a) ^ (b)) & m) >> 1)))
    for (uint16_t *d = grille_buf; d < grille_buf + mw * 8 / 5; d += 8, s += 5) {
        const uint32_t a = s[0], b = s[1], c = s[2], e = s[3], f = s[4];
        d[0] = (uint16_t)a, d[1] = HALF(a, b), d[2] = (uint16_t)b, d[3] = d[4] = (uint16_t)c;
        d[5] = (uint16_t)e, d[6] = HALF(e, f), d[7] = (uint16_t)f;
    }
}

/* an upright machine's: a row (and half of the one below) as it is, or 3 pixels for 2 */
static void __not_in_flash_func(tall_line)(const uint16_t *s, bool below) {
    if (below) {
        const uint32_t *a = (const uint32_t *)s, *b = (const uint32_t *)(s + mw);
        for (uint32_t *d = (uint32_t *)grille_buf, *const end = d + mw / 2; d < end; a++, b++)
            *d++ = (*a & *b) + (((*a ^ *b) & 0x0EEE0EEE) >> 1);
        return;
    }
    const uint32_t m = 0xEEE;
    for (uint16_t *d = grille_buf; d < grille_buf + mw * 3 / 2; d += 3, s += 2) d[0] = s[0], d[1] = HALF(s[0], s[1]), d[2] = s[1];
}

/* 4 pixels as 5, both ways, for the menus: the third is half of the second and
 * half of the third. A row costs the same whatever is in it, and has to: a line
 * is 27 us, and late lines lose the monitor. */
typedef struct { uint32_t v; } __attribute__((packed, may_alias)) any32_t;   /* (at any halfword: a plain pair of words would be an STRD, a fault) */
#define MIX(a, b) (((a) & (b)) + ((((a) ^ (b)) & 0x0EEE0EEE) >> 1))
#define UI_BLEND_US 7   /* the time the row between two may take */

static void __not_in_flash_func(ui_line)(const uint8_t *s8) {
    const uint16_t *const pal = ui_pal;
    const uint32_t *s = (const uint32_t *)s8, *const end = s + UI_W / 4;
    uint32_t lw = ~*s, ab = 0, mid = 0, e = 0;
    for (uint16_t *d = grille_buf; s < end; d += 5) {
        const uint32_t w = *s++;
        if (w != lw) {
            const uint32_t a = pal[w & 255], b = pal[w >> 8 & 255], c = pal[w >> 16 & 255];
            lw = w, e = pal[w >> 24];
            ab = a | b << 16, mid = MIX(b, c) | c << 16;
        }
        ((any32_t *)d)->v = ab;
        ((any32_t *)(d + 2))->v = mid;
        d[4] = (uint16_t)e;
    }
}

/* the row in grille_buf (s8's) half and half with t8's, the next one, where they
 * differ; as far as the time goes: what is left stays s8's */
static void __not_in_flash_func(ui_blend)(const uint8_t *s8, const uint8_t *t8) {
    const uint16_t *const pal = ui_pal;
    const uint32_t *s = (const uint32_t *)s8, *t = (const uint32_t *)t8, *const end = s + UI_W / 4;
    const uint32_t t0 = time_us_32();
    for (uint16_t *d = grille_buf; s < end; ) {
        for (int k = 0; k < 8; k++, d += 5) {
            const uint32_t w = *t++;
            if (w == *s++) continue;
            const uint32_t a = pal[w & 255], b = pal[w >> 8 & 255], c = pal[w >> 16 & 255], e = pal[w >> 24];
            const uint32_t ab = a | b << 16, mid = MIX(b, c) | c << 16;
            const uint32_t x = ((any32_t *)d)->v, y = ((any32_t *)(d + 2))->v, z = d[4];
            ((any32_t *)d)->v = MIX(ab, x);
            ((any32_t *)(d + 2))->v = MIX(mid, y);
            d[4] = (uint16_t)MIX(e, z);
        }
        if (time_us_32() - t0 >= UI_BLEND_US) return;
    }
}

void video_set_crt(int mode) {
    grille_row = ~0u;
    scan_flags = mode == 1 ? FRANK_LINE_DIM2 : 0;
    grille = mode == 2;
}

/* ---- in the line IRQ, core 1: a row of the frame, or of the menus' screen ---- */

static void __not_in_flash_func(line_cb)(uint32_t row, uint32_t sub, frank_line_t *out) {
    if (ui_on && ui_big) {
        if (row >= UI_H * 5 / 4 || ui_dark) return;
        const uint32_t k = row % 5, y = row / 5 * 4 + (k > 1 ? k - 1 : k);   /* 0 1 1+2 2 3 */
        const uint8_t *s = machine_fast + y * UI_W;
        static uint32_t ui_row = ~0u;   /* the one in grille_buf */
        if (k == 2 && ui_row == y) ui_blend(s, s + UI_W), ui_row = ~0u;
        else ui_line(s), ui_row = y;
        out->px = grille_buf;
        out->w = UI_W * 5 / 4;
        out->fmt = FRANK_PX_RGB444;
        out->xscale = 1;
        return;
    }
    if (ui_on) {
        if (row >= UI_H) return;
        out->px = machine_fast + row * UI_W;
        out->w = UI_W;
        out->fmt = FRANK_PX_PAL8;
        out->xscale = 1;
        return;
    }
    if (tall) {
        const bool first = row == 0;
        bool half = false;
        if (short_tall) {
            const uint32_t r = row % 7;                   /* 0 0 0+1 1 1+2 2 2 */
            half = !fit && (r == 2 || r == 4);
            row = fit ? row * 4 / 7 : row / 7 * 3 + (r < 3 ? 0 : r < 5 ? 1 : 2);
        } else {
            half = !fit && row % 3 == 1;
            row = fit ? row * 4 / 5 : row * 2 / 3;        /* 0 0+1 1 */
        }
        if (row >= mh) return;
        beam = beam_top + row;
        if (first && sub == 0 && !(fit && grille_row == 0)) shown = next_shown, grille_row = ~0u;
        const uint16_t *p = shown;
        if (!p) return;
        p += row * mw;
        out->fmt = FRANK_PX_RGB444;
        out->xscale = fit ? 1 : 2;
        out->w = (uint16_t)(fit ? mw * 3 / 2 : mw);
        out->px = p;
        if (fit) {
            if (row != grille_row) tall_line(p, false), grille_row = row;
            out->px = grille_buf;
        } else if (half) {
            tall_line(p, true);
            out->px = grille_buf;
            out->flags = scan_flags;
        }
        return;
    }
    if (fit) row = row * 5 / 8;
    if (row >= mh) return;   /* px NULL: the border */
    beam = beam_top + row;
    if (row == 0 && sub == 0 && !(fit && grille_row == 0)) {
        shown = next_shown;
        grille_row = ~0u;
    }
    const uint16_t *p = shown;
    if (!p) return;
    p += row * mw;
    if (sub) out->flags = scan_flags;   /* scanlines: each row's second line */
    out->fmt = rgb444 ? FRANK_PX_RGB444 : FRANK_PX_RGB555;
    if (fit) {
        if (row != grille_row) fit_line(p), grille_row = row;
        out->px = grille_buf;
        out->w = (uint16_t)(mw * 8 / 5);
        out->xscale = 1;
        return;
    }
    if (grille) {   /* the row at full width, once for its two lines */
        if (row != grille_row) grille_line(p), grille_row = row;
        out->px = grille_buf;
        out->w = (uint16_t)(2 * mw);
        out->xscale = 1;
        return;
    }
    out->px = p;
    out->w = (uint16_t)mw;
    out->xscale = 2;
}

/* the picture's end: every row of it is free */
static void __not_in_flash_func(on_vsync)(void) {
    if (!ui_on && beam != beam_top) beam_top += mh, beam = beam_top;
}

/* ---- */

void video_wait_vblank(void) {
    const uint32_t f = frank_video_frame_count(), t0 = time_us_32();
    while (frank_video_frame_count() == f && time_us_32() - t0 < 100000) tight_loop_contents();
}

static bool based;
static volatile bool work_on, work_busy;

static void set_palette(const uint8_t (*rgb)[3]) {
    frank_video_set_palette(&rgb[0][0], 3);
    uint32_t any = 0;
    for (int i = 0; i < 256; i++) any |= ui_pal[i] = (uint16_t)((rgb[i][0] >> 4) << 8 | (rgb[i][1] >> 4) << 4 | rgb[i][2] >> 4);
#ifdef UI_STRESS   /* the machine's bytes through the scaler too: its worst case, at each opening and closing */
    any = 1;
#endif
    ui_dark = !any;
}

void video_set_ui(bool on) {
    if (on) video_work_stop();
    if (on == ui_on) return;
    static uint8_t black[256][3] ARC_COLD_BSS;
    if (on) {
        next_shown = NULL;   /* the machine's rows black, then the palette, then the menus' */
        video_wait_vblank();
        video_wait_vblank();
        set_palette(black);
        ui_on = true;
        frank_video_set_window(&ui_window);
    } else {
        set_palette(black);
        video_wait_vblank();
        next_shown = shown = NULL;
        ui_on = false;
        frank_video_set_window(&game_window);
        based = false;
        work_on = true;
    }
    video_wait_vblank();
    video_wait_vblank();
}

void video_set_ui_palette(const uint8_t (*rgb)[3]) { set_palette(rgb); }

void video_init(bool vga) {
    fit = vga && machine.display == DISPLAY_800;
    mw = machine.w, mh = machine.h, rgb444 = machine.rgb444, machine_work = machine.work;
    tall = mh > mw;                              /* (RGB444 ones) */
    short_tall = tall && mh <= 256;
    fb[0] = (uint16_t *)machine_fast;
    fb[1] = machine.n_fb > 1 ? fb[0] + mw * mh : fb[0];
    const bool big = machine.display == DISPLAY_800 && !fit;
    const int dw = big ? 800 : UI_W, dh = big ? 600 : UI_H;
    game_window = (frank_window_t){.x = (int16_t)((dw - 2 * (int)mw) / 2), .y = (int16_t)((dh - 2 * (int)mh) / 2),
                                   .w = (int16_t)(2 * mw), .h = (int16_t)(2 * mh), .yscale = 2};
    if (fit) game_window = (frank_window_t){.x = 0, .y = (int16_t)((dh - (int)mh * 8 / 5) / 2), .w = (int16_t)(mw * 8 / 5), .h = (int16_t)(mh * 8 / 5), .yscale = 1};
    if (tall) {
        const int w = (int)mw * (fit ? 3 : 4) / 2, h = short_tall ? (int)mh * 7 / (fit ? 4 : 3) : (int)mh * (fit ? 5 : 6) / 4;
        game_window = (frank_window_t){.x = (int16_t)((dw - w) / 2), .y = (int16_t)((dh - h) / 2), .w = (int16_t)w, .h = (int16_t)h, .yscale = 1};
    }
    frank_video_init();
    if (machine.display == DISPLAY_800 && !frank_video_set_timing(game_timing())) printf("video: its timing was refused\n");
    ui_big = big;
    if (big) ui_window = (frank_window_t){.x = 0, .y = 0, .w = 800, .h = 600, .yscale = 1};
    else ui_window = (frank_window_t){.x = (int16_t)((dw - UI_W) / 2), .y = (int16_t)((dh - UI_H) / 2), .w = UI_W, .h = UI_H, .yscale = 1};
    if (!frank_video_set_line_callback(line_cb)) printf("video: no line callback on %s\n", frank_video_backend());
    frank_video_set_window(&ui_window);
    frank_video_set_vsync_callback(on_vsync);
}

/* core 1 between its line interrupts: the picture's work, the sound */
static void (*core1_idle)(void);
static volatile bool park_req, park_ack;
static uint32_t work_us;
static volatile bool work_todo;

static void __not_in_flash_func(idle_step)(void) {
    if (park_req) {   /* nothing of flash or PSRAM here: only the line interrupts run, from SRAM */
        park_ack = true;
        while (park_req) tight_loop_contents();
        park_ack = false;
    }
    if (work_on && machine_work) {
        work_busy = true;
        __dmb();
        if (work_on) {
            const uint32_t t = time_us_32();
            work_todo = machine_work(beam);
            work_us += time_us_32() - t;
        }
        work_busy = false;
    }
    core1_idle();
}

bool video_core1_park(bool on) {
    if (!on) {
        park_req = false;
        while (park_ack) tight_loop_contents();
        return true;
    }
    park_req = true;
    const uint32_t t0 = time_us_32();
    while (!park_ack)
        if (time_us_32() - t0 > 200000u) {
            park_req = false;
            while (park_ack) tight_loop_contents();
            return false;
        }
    return true;
}

void video_work_stop(void) {
    work_on = false;
    __dmb();
    while (work_busy) tight_loop_contents();
}

void video_work_wait(void) {
    const uint32_t t0 = time_us_32();
    if (!machine_work) return;
    for (int quiet = 0; quiet < 3 && time_us_32() - t0 < 200000; sleep_us(50)) quiet = work_busy || work_todo ? 0 : quiet + 1;
}

uint32_t video_work_us(void) {
    const uint32_t u = work_us;
    work_us = 0;
    return u;
}

static void core1_main(void) {
    frank_flash_core1_init();   /* parked while core 0 writes the flash */
    frank_prof_core1_init();    /* ~C prof1~ */
    frank_video_run(idle_step);
}

void video_start(void (*idle)(void)) {
    core1_idle = idle;
    frank_launch_core1(core1_main);
}

/* ---- one machine frame a display frame ---- */

static uint32_t due;   /* the display frame the last one began in */

bool video_early(void) { return based && (int32_t)(frank_video_frame_count() - due - 1) < 0; }

int video_frame_begin(void) {
    const uint32_t now = frank_video_frame_count();
    if (!based) {
        due = now, based = true;
        return 0;
    }
    due++;
    const int32_t late = (int32_t)(now - due);
    if (late > 6) {   /* far behind (the card read for long): from here again */
        due = now;
        return 0;
    }
    const uint32_t t0 = time_us_32();
    while ((int32_t)(frank_video_frame_count() - due) < 0 && time_us_32() - t0 < 100000) tight_loop_contents();
    return late > 0 ? (int)late : 0;
}

uint16_t *__not_in_flash_func(video_back)(void) {
    if (fb[0] != fb[1]) {   /* the flip before not taken yet: the back one is still on screen */
        const uint32_t t0 = time_us_32();
        while (shown == fb[back] && time_us_32() - t0 < 100000) tight_loop_contents();
    }
    return fb[back];
}

void __not_in_flash_func(video_flip)(void) {
    __dmb();
    next_shown = fb[back];
    back ^= 1;
}

const uint16_t *video_front(void) { return fb[back ^ 1]; }

uint32_t video_display_mhz(void) { return frank_timing_refresh_mhz(frank_video_cur_timing()); }
