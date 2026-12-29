/*
 * frank-arcade — where the Wolf Unit's time goes, for the measuring firmware
 * (WOLF_BENCH): parts inside each other, each with its own time only.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdint.h>

enum { B_NONE, B_CPU, B_BLIT, B_CLEAR, B_LINE, B_DSP, B_PARTS };

typedef struct {
    uint64_t sum[B_PARTS];           /* core clock cycles */
    uint32_t most[B_PARTS], frame[B_PARTS];
    uint32_t frames, blits, last;
    uint8_t stack[8], depth;
} bench_t;
extern bench_t bench;

#ifdef PICO_ON_DEVICE
#include "hardware/structs/m33.h"
static inline uint32_t bench_now(void) { return m33_hw->dwt_cyccnt; }
#else
static inline uint32_t bench_now(void) { return 0; }
#endif

static inline void bench_in(int part) {
    const uint32_t t = bench_now();
    bench.frame[bench.stack[bench.depth & 7]] += t - bench.last;
    bench.last = t;
    bench.stack[++bench.depth & 7] = (uint8_t)part;
    if (part == B_BLIT) bench.blits++;
}
static inline void bench_out(void) {
    const uint32_t t = bench_now();
    bench.frame[bench.stack[bench.depth-- & 7]] += t - bench.last;
    bench.last = t;
}
void bench_frame(void);

#define BENCH_IN(part) bench_in(part)
#define BENCH_OUT() bench_out()
#define BENCH_FRAME() bench_frame()
