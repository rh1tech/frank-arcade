/*
 * frank-arcade — what a CPS board keeps its settings in: a 93C46, of 64 words
 * or (EE_BYTES) 128 bytes; or (EE_ER5911) Konami's ER5911, which has no erasing.
 *
 * After MAME's eepromser.cpp (Aaron Giles; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <string.h>

#ifdef EE_BYTES
#ifdef EE_ER5911
#define EE_ADDRESS 9u             /* two more than it needs */
#else
#define EE_ADDRESS 7u
#endif
#define EE_N 128u
#define EE_DATA 8u
#else
#define EE_ADDRESS 6u
#define EE_N 64u
#define EE_DATA 16u
#endif

static uint8_t nvram[128];
enum { E_IDLE, E_START, E_COMMAND, E_READ, E_WRITE, E_DONE };
static struct {
    uint32_t shift, command;
    uint8_t state, bits, open, cs, clk, address, all;
} E;

#ifdef EE_BYTES
static void ee_put(unsigned a, unsigned v) { nvram[a] = (uint8_t)v; }
static uint32_t ee_get(unsigned a) { return nvram[a]; }
#else
static void ee_put(unsigned a, unsigned v) { nvram[2 * a] = (uint8_t)v, nvram[2 * a + 1] = (uint8_t)(v >> 8); }
static uint32_t ee_get(unsigned a) { return (uint32_t)(nvram[2 * a] | nvram[2 * a + 1] << 8); }
#endif

static void ee_command(void) {
    const unsigned a = E.command & ((1u << EE_ADDRESS) - 1);
    E.address = (uint8_t)(a & (EE_N - 1)), E.bits = 0, E.shift = 0, E.all = 0;
    E.state = E_DONE;
    switch (E.command >> EE_ADDRESS & 3) {
    case 0:
        switch (a >> (EE_ADDRESS - 2)) {
        case 0: E.open = 0, E.state = E_IDLE; break;
        case 1: E.all = 1, E.state = E_WRITE; break;
        case 2:
            if (E.open) memset(nvram, 0xff, sizeof nvram);
            break;
        case 3: E.open = 1, E.state = E_IDLE; break;
        }
        break;
    case 1: E.state = E_WRITE; break;
    case 2: E.state = E_READ; break;
    case 3:
#ifdef EE_ER5911
        E.state = E_WRITE;
#else
        if (E.open) ee_put(E.address, 0xffff);
#endif
        break;
    }
}

static void ee_write(unsigned di, unsigned clk, unsigned cs) {
    if (clk && !E.clk) {
        switch (E.state) {
        case E_START:
            if (di) E.command = 0, E.bits = 0, E.state = E_COMMAND;
            break;
        case E_COMMAND:
            E.command = E.command << 1 | di;
            if (++E.bits == 2 + EE_ADDRESS) ee_command();
            break;
        case E_READ:
            E.shift = E.bits ? E.shift << 1 | 1 : ee_get(E.address) << (32 - EE_DATA) | 0xffffffffu >> EE_DATA;
            E.bits = 1;
            break;
        case E_WRITE:
            E.shift = E.shift << 1 | di;
            if (++E.bits < EE_DATA) break;
            for (unsigned a = 0; a < EE_N && E.open; a++)
                if (E.all || a == E.address) ee_put(a, E.shift & 0xffff);
            E.state = E_DONE;
            break;
        default: break;
        }
    }
    E.clk = (uint8_t)clk;
    if (cs != E.cs) E.state = cs ? E_START : E_IDLE, E.cs = (uint8_t)cs;
}
static unsigned ee_read(void) { return E.state == E_READ ? E.shift >> 31 : 1; }
