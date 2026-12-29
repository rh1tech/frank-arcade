/*
 * frank-arcade — a General Instrument AY-3-8910, or the half of a YM2203 that
 * is one: three square waves, a noise, an envelope.
 *
 * After ymfm's ssg_engine (Aaron Giles; BSD-3-Clause), whose levels these are.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdint.h>

typedef struct {
    uint8_t reg[16];
    uint32_t period[3], count[3];   /* in steps */
    uint32_t noise_count, noise;
    uint32_t env_count, env;
    uint8_t state;                  /* the squares, a bit each */
} ssg_t;

void ssg_reset(ssg_t *s);
void ssg_write(ssg_t *s, unsigned reg, uint8_t v);
/* `steps` steps (an AY's clock / 8, a YM2203's / 16): the sum of its three voices, each step 0..3 x 16382 */
int32_t ssg_run(ssg_t *s, int steps);
