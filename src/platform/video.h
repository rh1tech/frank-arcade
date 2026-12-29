/*
 * frank-arcade — the picture: the machine's frame doubled on frank-sdk's
 * line callback, or the menus' 640x480 screen (video.c).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* core 1 runs the output and idle() between its interrupts */
void video_init(bool vga);   /* vga: a DISPLAY_800 machine in 640x480 all the same */
void video_start(void (*idle)(void));

/* the menus' screen (machine_fast: 640x480 colour numbers) or the machine's
 * frames, from the next vertical blank, black meanwhile */
void video_set_ui(bool on);
void video_set_ui_palette(const uint8_t (*rgb)[3]);
void video_wait_vblank(void);
/* core 1 in a loop in SRAM, only its line interrupts at work; false: it did not come */
bool video_core1_park(bool on);
/* the machine's work() on core 1: done with, and none begun, until video_set_ui(false) */
void video_work_stop(void);
void video_work_wait(void);     /* until it has nothing to do */
uint32_t video_work_us(void);   /* its time since the last call */
/* the CRT look: 0 off, 1 scanlines, 2 a grille */
void video_set_crt(int mode);

/* ---- a machine's frame, one a display frame ---- */

/* waits until the display is ready for the next one; how many display frames
 * late this one is (0: on time) */
int video_frame_begin(void);
bool video_early(void);     /* there is time before that */
/* the frame buffer to draw it in, w x h BGR555 (waits until it is not shown) */
uint16_t *video_back(void);
/* it is drawn: shown from the next vertical blank */
void video_flip(void);
const uint16_t *video_front(void);   /* the one shown now, or next */

uint32_t video_display_mhz(void);    /* the display's frames, 1/1000 Hz */
