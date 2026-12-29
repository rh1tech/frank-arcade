/*
 * frank-arcade — pads and keyboards (input.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "input.h"

#include <stdlib.h>
#include <string.h>

#include "app/settings.h"
#include "frank/input.h"
#include "frank/platform.h"
#include "pico/stdlib.h"

/* ---- presses from the console (frank-genesis's ~C k NAME~): each held
 * 100 ms (or NAME:MS), the next 80 ms after its release ---- */

#define INJECT_MAX 32
#define PAD_COIN 0x80000000u      /* the console's own */
static uint32_t inject_q[INJECT_MAX];
static uint16_t inject_ms[INJECT_MAX];
static int inject_head, inject_n;
static uint32_t inject_now;
static uint64_t inject_next;
static bool inject_down;

static void cmd_k(const char *a) {
    static const struct { const char *name; uint32_t bit; } names[] = {
        {"up", FRANK_PAD_UP}, {"down", FRANK_PAD_DOWN}, {"left", FRANK_PAD_LEFT}, {"right", FRANK_PAD_RIGHT},
        {"b1", FRANK_PAD_WEST}, {"b2", FRANK_PAD_SOUTH}, {"b3", FRANK_PAD_NORTH}, {"b4", FRANK_PAD_EAST},
        {"b5", FRANK_PAD_L1}, {"b6", FRANK_PAD_R1}, {"ok", FRANK_PAD_EAST}, {"back", FRANK_PAD_SOUTH},
        {"start", FRANK_PAD_START}, {"select", FRANK_PAD_SELECT}, {"coin", PAD_COIN},
    };
    /* "b1", "down down ok", "start+select", "b1:2000" (held 2 s) */
    char b[96];
    strncpy(b, a, sizeof b - 1);
    b[sizeof b - 1] = 0;
    char *save = NULL;
    for (char *w = strtok_r(b, " ", &save); w; w = strtok_r(NULL, " ", &save)) {
        uint32_t bits = 0;
        int ms = 100;
        char *colon = strchr(w, ':');
        if (colon) *colon = 0, ms = atoi(colon + 1);
        char *s2 = NULL;
        for (char *p = strtok_r(w, "+", &s2); p; p = strtok_r(NULL, "+", &s2))
            for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
                if (!strcmp(p, names[i].name)) bits |= names[i].bit;
        if (bits && inject_n < INJECT_MAX) {
            const int at = (inject_head + inject_n++) % INJECT_MAX;
            inject_q[at] = bits;
            inject_ms[at] = (uint16_t)(ms < 20 ? 20 : ms > 10000 ? 10000 : ms);
        }
    }
}

uint32_t input_injected(void) {
    const uint64_t t = time_us_64();
    if (t < inject_next) return inject_now;
    if (inject_down) {
        inject_now = 0;
        inject_down = false;
        inject_next = t + 80000;
    } else if (inject_n) {
        inject_now = inject_q[inject_head];
        inject_next = t + inject_ms[inject_head] * 1000ull;
        inject_head = (inject_head + 1) % INJECT_MAX;
        inject_n--;
        inject_down = true;
    }
    return inject_now;
}

void input_init(void) {
    frank_console_add("k", cmd_k, "NAME...: press (up down left right b1..b6 start coin; ok back select in menus; b1+b2; b1:2000)");
}

/* the console's pad bits as IN_* (fixed: the bench's scripts press them,
 * whatever the mapping) */
static uint32_t injected_bits(uint32_t p) {
    static const struct { uint32_t pad; uint16_t in; } t[] = {
        {FRANK_PAD_UP, IN_UP}, {FRANK_PAD_DOWN, IN_DOWN}, {FRANK_PAD_LEFT, IN_LEFT}, {FRANK_PAD_RIGHT, IN_RIGHT},
        {FRANK_PAD_WEST, IN_B(0)}, {FRANK_PAD_SOUTH, IN_B(1)}, {FRANK_PAD_NORTH, IN_B(2)}, {FRANK_PAD_EAST, IN_B(3)},
        {FRANK_PAD_L1, IN_B(4)}, {FRANK_PAD_R1, IN_B(5)}, {FRANK_PAD_START, IN_START}, {PAD_COIN, IN_COIN},
    };
    uint32_t j = 0;
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++)
        if (p & t[i].pad) j |= t[i].in;
    return j;
}

uint32_t input_raw(int dev, int port) {
    switch (dev) {
    case DEV_PAD: return frank_input_pad_nes(port);
    case DEV_USB: return port < 0 ? frank_input_pad_usb() : frank_input_pad_usb_n(port);   /* -1: every pad */
    default: return 0;
    }
}

static bool held(int dev, uint32_t raw, uint8_t m) {
    if (m == MAP_NONE) return false;
    return dev == DEV_KBD ? frank_input_key_held(m) : (raw >> m) & 1;
}

/* a device's inputs through its mapping, as IN_* */
static uint32_t device_bits(int dev, int port) {
    static const uint16_t map_bit[MAP_COUNT] = {IN_B(0), IN_B(1), IN_B(2), IN_B(3), IN_B(4), IN_B(5), IN_START, IN_COIN,
                                                IN_UP, IN_DOWN, IN_LEFT, IN_RIGHT};
    const uint32_t raw = input_raw(dev, port);
    uint32_t j = 0;
    for (int i = 0; i < MAP_COUNT; i++)
        if (held(dev, raw, g_set.map[dev][i])) j |= map_bit[i];
    return j;
}

void input_frame(machine_in_t *in) {
    memset(in, 0, sizeof *in);
    for (int i = 0; i < IN_COUNT; i++) {
        const int p = g_set.player[i] - PLAYER_1;
        if (p < 0 || p >= MACHINE_PLAYERS) continue;
        in->p[p] |= (uint16_t)(i == IN_KBD ? device_bits(DEV_KBD, 0)
                             : i >= IN_USB1 ? device_bits(DEV_USB, i - IN_USB1) : device_bits(DEV_PAD, i - IN_NES1));
    }
    in->p[0] |= (uint16_t)injected_bits(input_injected());
    for (int p = 0; p < MACHINE_PLAYERS; p++) {   /* a stick cannot press opposite directions */
        const uint16_t j = in->p[p];
        if ((j & (IN_UP | IN_DOWN)) == (IN_UP | IN_DOWN)) in->p[p] &= (uint16_t)~(IN_UP | IN_DOWN);
        if ((j & (IN_LEFT | IN_RIGHT)) == (IN_LEFT | IN_RIGHT)) in->p[p] &= (uint16_t)~(IN_LEFT | IN_RIGHT);
    }
    in->test = frank_input_key_held(KEY_F2);
}

bool input_menu_pressed(void) {
    const uint32_t both = FRANK_PAD_SELECT | FRANK_PAD_START;
    const uint32_t p = frank_input_pad(0) | frank_input_pad(1) | input_injected();
    const bool now = frank_input_key_held(KEY_F12) || (p & FRANK_PAD_HOME) || (p & both) == both;
    static bool was;
    const bool edge = now && !was;
    was = now;
    return edge;
}
