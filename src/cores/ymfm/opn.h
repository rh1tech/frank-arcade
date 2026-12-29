/*
 * frank-arcade — the FM half of YM2203s (three channels each, on ymfm); the
 * other half is cores/ssg/ssg.h. The timers are not here: no machine reads
 * them yet.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later (ymfm: BSD-3-Clause)
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPN_CHIPS 2

void opn_reset(void);
void opn_write(int chip, uint8_t reg, uint8_t v);   /* reg: 0x10 and over */
/* a sample of the chips together, at clock / 72 */
int32_t opn_sample(void);
size_t opn_state_size(void);
void opn_state(uint8_t *s, bool save);

#ifdef __cplusplus
}
#endif
