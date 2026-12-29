/*
 * frank-arcade — NEC's uPD7759 speech chip in its stand-alone mode, 128 KB of
 * ROM. After MAME's upd7759.cpp (Juergen Buchmueller, Mike Balfour, Howie
 * Cohen, Olivier Galibert, Aaron Giles).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#pragma once
#include <stdint.h>

typedef struct {
    const uint8_t *rom;
    int32_t clocks_left;
    uint32_t offset, repeat_offset;
    int16_t sample;
    int16_t adpcm_state;
    uint16_t nibbles_left;
    uint8_t fifo_in, reset, start, state, post_state, drq;
    int32_t post_clocks;
    uint8_t repeat_count, req_sample, last_sample, header, rate, first_valid, data;
} upd7759_t;

void upd7759_init(upd7759_t *u, const uint8_t *rom);
void upd7759_reset_w(upd7759_t *u, int level);
void upd7759_start_w(upd7759_t *u, int level);
void upd7759_port_w(upd7759_t *u, uint8_t v);
void upd7759_run(upd7759_t *u, int clocks);
static inline int upd7759_idle(const upd7759_t *u) { return u->state == 0; }
/* its output now: 9 bits, times 128 for 16 */
static inline int upd7759_out(const upd7759_t *u) { return u->state ? u->sample : 0; }
