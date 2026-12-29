/*
 * frank-arcade — the machine's sound (sound.h), after frank-neogeo's.
 *
 * A frame's samples are made at the machine's rate a few at a time, then
 * stretched to the display's frame at 44.1 kHz: a few samples more or fewer
 * to keep the ring half full, since neither runs at the machine's own speed.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "sound.h"

#include "app/settings.h"
#include "frank/audio.h"
#include "hardware/sync.h"
#include "machines/machine.h"
#include "pico/stdlib.h"
#include "video.h"

#define OUT_HZ 44100u
#ifndef ARC_IN_MAX
#define ARC_IN_MAX 1100
#endif
#define IN_MAX ARC_IN_MAX   /* a frame at the machine's rate, and some */
#define OUT_MAX 900      /* and at ours, 50 frames a second */
#define CHUNK 2          /* samples a call: the video builds its lines between */

static volatile int aout = -1;
static volatile uint32_t queued, done;      /* frames: core 0's, core 1's */
static int16_t in_buf[2 * IN_MAX];
static uint32_t out_buf[OUT_MAX + 16];
static int in_n, out_n, out_at;
static int frame_out = 735;
static uint32_t pushed, waited, lost;
static volatile uint32_t idle_us;

static const int outs[AOUT_COUNT] = {FRANK_AUDIO_AUTO, FRANK_AUDIO_HDMI, FRANK_AUDIO_I2S, FRANK_AUDIO_PWM,
                                     FRANK_AUDIO_HAT, -1};

void sound_apply_output(void) {
    const int o = outs[g_set.audio_out < AOUT_COUNT ? g_set.audio_out : 0];
    if (o < 0) {
        aout = -1;
        return;
    }
    int a = aout < 0 ? frank_audio_init((frank_audio_out_t)o, OUT_HZ) : frank_audio_switch((frank_audio_out_t)o, OUT_HZ);
    if (a < 0) a = frank_audio_init(FRANK_AUDIO_AUTO, OUT_HZ);
    aout = a;
}

bool sound_output_available(int a) {
    return outs[a] < 0 || outs[a] == FRANK_AUDIO_AUTO || frank_audio_available((frank_audio_out_t)outs[a]);
}

void sound_apply_volume(void) {
    if (aout < 0 && g_set.audio_out != AOUT_OFF) sound_apply_output();
    if (aout >= 0) frank_audio_set_volume(g_set.volume ? (unsigned)(10 - g_set.volume) : 16u);
}

/* n samples of in_buf as a display frame's or so in out_buf; how many */
static int __not_in_flash_func(stretch)(int n) {
    static int cap;
    const int f = (int)frank_audio_free();
    if (f > cap) cap = f;
    const int want = 2 * frame_out < cap * 3 / 4 ? 2 * frame_out : cap * 3 / 4, have = cap - f;
    int m = frame_out + (want - have) / 64;
    if (m < frame_out - 12) m = frame_out - 12;
    if (m > frame_out + 12) m = frame_out + 12;
    const uint32_t step = ((uint32_t)(n - 1) << 16) / (uint32_t)(m - 1);
    uint32_t pos = 0;
    for (int i = 0; i < m; i++, pos += step) {
        const int j = (int)(pos >> 16), fr = (int)(pos & 0xffff) >> 1, j1 = j + 1 < n ? j + 1 : j;
        const int l = in_buf[2 * j] + (((in_buf[2 * j1] - in_buf[2 * j]) * fr) >> 15);
        const int r = in_buf[2 * j + 1] + (((in_buf[2 * j1 + 1] - in_buf[2 * j + 1]) * fr) >> 15);
        out_buf[i] = (uint16_t)l | (uint32_t)(uint16_t)r << 16;
    }
    return m;
}

static void make(void);

/* a piece of the sound, by whichever core has time (machine.sound_both): the other's then waits */
static uint8_t making;
static bool __not_in_flash_func(make_one)(void) {
    if (!machine.sound_both) {
        make();
        return true;
    }
    if (__atomic_exchange_n(&making, 1, __ATOMIC_ACQUIRE)) return false;
    if (done != queued) make();
    __atomic_store_n(&making, 0, __ATOMIC_RELEASE);
    return true;
}
void __not_in_flash_func(sound_idle)(void) {
    if (machine.sound_core0 || done == queued) {
        static uint32_t was;   /* idle from the last call to this one, if that one was idle too */
        const uint32_t now = time_us_32();
        if (was && now - was < 50) idle_us += now - was;
        was = now;
        return;
    }
    make_one();
}

bool __not_in_flash_func(sound_early)(void) {
    if (machine.sound_both) {
        if (done == queued) return false;   /* (the rest of its time is for the machine's idle()) */
        make_one();
        return true;
    }
    if (!machine.sound_core0) return false;
    if (done != queued) make();
    return true;
}

static void __not_in_flash_func(make)(void) {
    if (!out_n) {
        int k = IN_MAX - in_n;
        if (k > CHUNK) k = CHUNK;
        static int16_t spare[2 * CHUNK];
        const int got = k ? machine.audio(in_buf + 2 * in_n, k) : machine.audio(spare, CHUNK);
        if (k) in_n += got;
        if (got == (k ? k : CHUNK)) return;
        out_n = in_n > 1 && aout >= 0 ? stretch(in_n) : 0;   /* the frame's end */
        out_at = 0;
        if (out_n) return;
    }
    if (out_at < out_n && aout >= 0) {
        const int got = (int)frank_audio_write(out_buf + out_at, (unsigned)(out_n - out_at));
        out_at += got, pushed += (uint32_t)got;
        if (out_at < out_n) return;   /* the ring is full: the rest when it has room */
    }
    in_n = out_n = 0;
    __dmb();
    done = done + 1;
}

void __not_in_flash_func(sound_frame)(void) {
    frame_out = (int)(OUT_HZ * 1000u / video_display_mhz());
    if (frame_out > OUT_MAX) frame_out = OUT_MAX;
    /* core 1 a few frames behind at most: wait for it, never long */
    const uint32_t t0 = time_us_32();
    while (queued - done >= 3 || !machine.audio_begin()) {
        sound_early();
        if (time_us_32() - t0 > 100000) {
            lost++;
            return;
        }
    }
    if (time_us_32() - t0 > 50) waited++;
    __dmb();
    queued = queued + 1;
}

void sound_drain(void) {
    const uint32_t t0 = time_us_32();
    while (done != queued && time_us_32() - t0 < 500000) sound_early();
}

void sound_stat(sound_stat_t *s) {
    static uint32_t played;
    const uint32_t p = aout >= 0 ? frank_audio_consumed() : 0;
    *s = (sound_stat_t){pushed, waited, lost, idle_us, p - played};
    played = p;
    pushed = waited = lost = idle_us = 0;
}
