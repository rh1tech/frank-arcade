/*
 * frank-arcade — the YM2151: what a CPU sees of it (opm_bus: its timers and
 * busy flag, by the chip's clock) and what it plays (opm_*: ymfm's), apart,
 * so that the sound can be made on the other core from a log of the writes.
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

/* ---- the bus side: time is the chip's clocks, counted by the caller ---- */
typedef struct {
    uint8_t address, status, mode;
    uint16_t ta;
    uint8_t tb;
    uint8_t running[2];
    uint32_t due[2];
    uint32_t busy_end;
    uint8_t busy;
} opm_bus_t;
void opm_bus_reset(opm_bus_t *b);
void opm_bus_data(opm_bus_t *b, uint32_t now, uint8_t v);   /* to register b->address */
uint8_t opm_bus_status(opm_bus_t *b, uint32_t now);
bool opm_bus_irq(opm_bus_t *b, uint32_t now);               /* its interrupt line */
uint32_t opm_bus_next(const opm_bus_t *b, uint32_t now, uint32_t most);   /* clocks until a timer may pull it, at most so many */

/* ---- the sound ---- */
void opm_reset(void);
void opm_write(uint8_t reg, uint8_t v);
/* n samples at clock / 64, left and right */
void opm_generate(int32_t *lr, int n);
/* its state, saved to or restored from `s` (opm_state_size() bytes) */
size_t opm_state_size(void);
void opm_state(uint8_t *s, bool save);

#ifdef __cplusplus
}
#endif
