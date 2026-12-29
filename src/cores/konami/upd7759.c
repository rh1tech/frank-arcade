/*
 * frank-arcade — NEC's uPD7759 (upd7759.h), stand-alone mode only. After
 * MAME's upd7759.cpp (Juergen Buchmueller, Mike Balfour, Howie Cohen,
 * Olivier Galibert, Aaron Giles).
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include "upd7759.h"

#include <string.h>

#include "machines/machine.h"

enum { IDLE, DROP_DRQ, START, FIRST_REQ, LAST_SAMPLE, DUMMY1, ADDR_MSB, ADDR_LSB, DUMMY2, HEADER, NIBBLES, MSN, LSN };

static const int16_t step_tab[16][16] =
{
	{ 0,  0,  1,  2,  3,   5,   7,  10,  0,   0,  -1,  -2,  -3,   -5,   -7,  -10 },
	{ 0,  1,  2,  3,  4,   6,   8,  13,  0,  -1,  -2,  -3,  -4,   -6,   -8,  -13 },
	{ 0,  1,  2,  4,  5,   7,  10,  15,  0,  -1,  -2,  -4,  -5,   -7,  -10,  -15 },
	{ 0,  1,  3,  4,  6,   9,  13,  19,  0,  -1,  -3,  -4,  -6,   -9,  -13,  -19 },
	{ 0,  2,  3,  5,  8,  11,  15,  23,  0,  -2,  -3,  -5,  -8,  -11,  -15,  -23 },
	{ 0,  2,  4,  7, 10,  14,  19,  29,  0,  -2,  -4,  -7, -10,  -14,  -19,  -29 },
	{ 0,  3,  5,  8, 12,  16,  22,  33,  0,  -3,  -5,  -8, -12,  -16,  -22,  -33 },
	{ 1,  4,  7, 10, 15,  20,  29,  43, -1,  -4,  -7, -10, -15,  -20,  -29,  -43 },
	{ 1,  4,  8, 13, 18,  25,  35,  53, -1,  -4,  -8, -13, -18,  -25,  -35,  -53 },
	{ 1,  6, 10, 16, 22,  31,  43,  64, -1,  -6, -10, -16, -22,  -31,  -43,  -64 },
	{ 2,  7, 12, 19, 27,  37,  51,  76, -2,  -7, -12, -19, -27,  -37,  -51,  -76 },
	{ 2,  9, 16, 24, 34,  46,  64,  96, -2,  -9, -16, -24, -34,  -46,  -64,  -96 },
	{ 3, 11, 19, 29, 41,  57,  79, 117, -3, -11, -19, -29, -41,  -57,  -79, -117 },
	{ 4, 13, 24, 36, 50,  69,  96, 143, -4, -13, -24, -36, -50,  -69,  -96, -143 },
	{ 4, 16, 29, 44, 62,  85, 118, 175, -4, -16, -29, -44, -62,  -85, -118, -175 },
	{ 6, 20, 36, 54, 76, 104, 144, 214, -6, -20, -36, -54, -76, -104, -144, -214 },
};

static const int8_t state_tab[16] = {-1, -1, 0, 0, 1, 2, 2, 3, -1, -1, 0, 0, 1, 2, 2, 3};

static uint8_t rd(const upd7759_t *u, uint32_t a) { return u->rom[a & 0x1ffff]; }

static void adpcm(upd7759_t *u, int d) {
    u->sample = (int16_t)(u->sample + step_tab[u->adpcm_state][d]);
    int s = u->adpcm_state + state_tab[d];
    u->adpcm_state = (int16_t)(s < 0 ? 0 : s > 15 ? 15 : s);
}

static void advance(upd7759_t *u) {
    switch (u->state) {
    case IDLE: u->clocks_left = 4; break;
    case DROP_DRQ:
        u->drq = 0;
        u->clocks_left = u->post_clocks;
        u->state = u->post_state;
        break;
    case START:
        u->req_sample = u->fifo_in;
        u->clocks_left = 70;
        u->state = FIRST_REQ;
        break;
    case FIRST_REQ: u->drq = 1, u->clocks_left = 44, u->state = LAST_SAMPLE; break;
    case LAST_SAMPLE:
        u->last_sample = rd(u, 0);
        u->drq = 1, u->clocks_left = 28;
        u->state = u->req_sample > u->last_sample ? IDLE : DUMMY1;
        break;
    case DUMMY1: u->drq = 1, u->clocks_left = 32, u->state = ADDR_MSB; break;
    case ADDR_MSB:
        u->offset = (uint32_t)rd(u, u->req_sample * 2u + 5) << 9;
        u->drq = 1, u->clocks_left = 44, u->state = ADDR_LSB;
        break;
    case ADDR_LSB:
        u->offset |= (uint32_t)rd(u, u->req_sample * 2u + 6) << 1;
        u->drq = 1, u->clocks_left = 36, u->state = DUMMY2;
        break;
    case DUMMY2:
        u->offset++;
        u->first_valid = 0;
        u->drq = 1, u->clocks_left = 36, u->state = HEADER;
        break;
    case HEADER:
        if (u->repeat_count) u->repeat_count--, u->offset = u->repeat_offset;
        u->header = rd(u, u->offset++);
        u->drq = 1;
        switch (u->header & 0xc0) {
        case 0x00:   /* silence */
            u->clocks_left = 1024 * ((u->header & 0x3f) + 1);
            u->state = u->header == 0 && u->first_valid ? IDLE : HEADER;
            u->sample = 0, u->adpcm_state = 0;
            break;
        case 0x40: u->rate = (u->header & 0x3f) + 1, u->nibbles_left = 256, u->clocks_left = 36, u->state = MSN; break;
        case 0x80: u->rate = (u->header & 0x3f) + 1, u->clocks_left = 36, u->state = NIBBLES; break;
        case 0xc0:
            u->repeat_count = (u->header & 7) + 1, u->repeat_offset = u->offset;
            u->clocks_left = 36, u->state = HEADER;
            break;
        }
        if (u->header) u->first_valid = 1;
        break;
    case NIBBLES:
        u->nibbles_left = (uint16_t)(rd(u, u->offset++) + 1);
        u->drq = 1, u->clocks_left = 36, u->state = MSN;
        break;
    case MSN:
        u->data = rd(u, u->offset++);
        adpcm(u, u->data >> 4);
        u->drq = 1, u->clocks_left = u->rate * 4;
        u->state = --u->nibbles_left == 0 ? HEADER : LSN;
        break;
    case LSN:
        adpcm(u, u->data & 15);
        u->clocks_left = u->rate * 4;
        u->state = --u->nibbles_left == 0 ? HEADER : MSN;
        break;
    }
    if (u->drq) {
        u->post_state = u->state, u->post_clocks = u->clocks_left - 21;
        u->state = DROP_DRQ, u->clocks_left = 21;
    }
}

void upd7759_init(upd7759_t *u, const uint8_t *rom) {
    memset(u, 0, sizeof *u);
    u->rom = rom;
    u->reset = u->start = 1;
}

void upd7759_reset_w(upd7759_t *u, int level) {
    if (u->reset && !level) {
        const uint8_t *rom = u->rom;
        const uint8_t fifo = u->fifo_in, start = u->start;
        memset(u, 0, sizeof *u);
        u->rom = rom, u->fifo_in = fifo, u->start = start;
    }
    u->reset = level != 0;
}

void upd7759_start_w(upd7759_t *u, int level) {
    if (u->state == IDLE && u->start && !level && u->reset) u->state = START;
    u->start = level != 0;
}

void upd7759_port_w(upd7759_t *u, uint8_t v) { u->fifo_in = v; }

ARC_HOT("upd7759") void upd7759_run(upd7759_t *u, int clocks) {
    while (u->state != IDLE && clocks > 0) {
        const int c = clocks < u->clocks_left ? clocks : u->clocks_left;
        clocks -= c;
        if ((u->clocks_left -= c) == 0) advance(u);
    }
}
