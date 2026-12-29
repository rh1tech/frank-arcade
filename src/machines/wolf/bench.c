/*
 * frank-arcade — `bench` on the console: the Wolf Unit's time by parts
 * (bench.h), in the measuring firmware.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifdef WOLF_BENCH
#include "bench.h"

#include <stdio.h>
#include <string.h>

bench_t bench;

/* the frames that took longer than one lasts, and how the others spread */
#define MHZ 504u
static struct { uint32_t frame; uint16_t us10[B_PARTS]; uint8_t loads; } heavy[64] __attribute__((section(".psram_bss")));
static uint32_t n_heavy, spread[8], frame_no;
extern struct { uint32_t loads; } store_stat;

void bench_frame(void) {
    uint32_t all = 0;
    for (int i = B_CPU; i < B_PARTS; i++) all += bench.frame[i];
    all /= MHZ;
    static const uint16_t to[7] = {8000, 10000, 12000, 14000, 16000, 18279, 25000};
    int k = 0;
    while (k < 7 && all > to[k]) k++;
    spread[k]++;
    static uint32_t loads;
    if (all > 18279 && n_heavy < 64) {
        heavy[n_heavy].frame = frame_no;
        for (int i = B_CPU; i < B_PARTS; i++) heavy[n_heavy].us10[i] = (uint16_t)(bench.frame[i] / MHZ / 10);
        heavy[n_heavy++].loads = (uint8_t)(store_stat.loads - loads);
    }
    loads = store_stat.loads;
    frame_no++;
    for (int i = B_CPU; i < B_PARTS; i++) {
        bench.sum[i] += bench.frame[i];
        if (bench.frame[i] > bench.most[i]) bench.most[i] = bench.frame[i];
    }
    memset(bench.frame, 0, sizeof bench.frame);
    bench.frames++;
}

#ifdef PICO_ON_DEVICE
#include "frank/platform.h"
#include "hardware/clocks.h"

static void cmd_bench(const char *a) {
    (void)a;
    static const char *const name[B_PARTS] = {"", "TMS34010", "blitter", "page clears", "lines shown", "DSP"};
    const uint32_t mhz = clock_get_hz(clk_sys) / 1000000u, n = bench.frames ? bench.frames : 1;
    uint32_t all = 0;
    printf("bench: %lu frames, %lu blits a frame; a frame lasts 18279 us\n", (unsigned long)bench.frames,
           (unsigned long)(bench.blits / n));
    for (int i = B_CPU; i < B_PARTS; i++) {
        const uint32_t us = (uint32_t)(bench.sum[i] / n / mhz);
        all += us;
        printf("bench: %-12s avg %6lu us, most %6lu us\n", name[i], (unsigned long)us, (unsigned long)(bench.most[i] / mhz));
    }
    printf("bench: all          avg %6lu us\n", (unsigned long)all);
    printf("bench: frames of up to 8, 10, 12, 14, 16, 18.3, 25 ms and more:");
    for (int i = 0; i < 8; i++) printf(" %lu", (unsigned long)spread[i]);
    printf("\nbench: over a frame's time (frame: CPU blits DSP, ms; pages):");
    for (uint32_t i = 0; i < n_heavy; i++)
        printf("%s%lu:%u.%u %u.%u %u.%u;%u", i % 6 ? "  " : "\n  ", (unsigned long)heavy[i].frame, heavy[i].us10[B_CPU] / 100, heavy[i].us10[B_CPU] / 10 % 10,
               heavy[i].us10[B_BLIT] / 100, heavy[i].us10[B_BLIT] / 10 % 10, heavy[i].us10[B_DSP] / 100, heavy[i].us10[B_DSP] / 10 % 10, heavy[i].loads);
    printf("\n");
    n_heavy = 0;
    memset(spread, 0, sizeof spread);
    memset(&bench, 0, sizeof bench);
}

/* main.c calls it once, before the menus (ARC_BENCH) */
void arc_bench_init(void) {
    m33_hw->demcr |= M33_DEMCR_TRCENA_BITS;
    m33_hw->dwt_ctrl |= M33_DWT_CTRL_CYCCNTENA_BITS;
    frank_console_add("bench", cmd_bench, "the machine's time by parts since the last bench");
}
#endif
#endif
