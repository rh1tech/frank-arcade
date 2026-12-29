/*
 * frank-arcade — pads and keyboards to the machine's inputs (input.c).
 *
 * Each input (the NES/SNES ports, the USB pads, the keyboards) plays as the
 * player g_set.player gives it, through its kind's mapping (g_set.map).
 * The console's presses are player 1's, fixed.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "machines/machine.h"

/* HID usage codes (frank_input_key_held) */
#define KEY_X         0x1B
#define KEY_Z         0x1D
#define KEY_ENTER     0x28
#define KEY_ESC       0x29
#define KEY_BACKSPACE 0x2A
#define KEY_TAB       0x2B
#define KEY_SPACE     0x2C
#define KEY_F2        0x3B
#define KEY_F12       0x45
#define KEY_PGUP      0x4B
#define KEY_PGDN      0x4E
#define KEY_RIGHT     0x4F
#define KEY_LEFT      0x50
#define KEY_DOWN      0x51
#define KEY_UP        0x52

void input_init(void);
/* the frame's inputs (frank_input_poll first) */
void input_frame(machine_in_t *in);
/* F12 on a keyboard, Select + Start or Home on a pad: pressed since the last
 * call */
bool input_menu_pressed(void);
/* a device's raw pad bits (DEV_PAD: an NES/SNES port; DEV_USB: a USB pad,
 * -1 every one) */
uint32_t input_raw(int dev, int port);
/* the console's presses (~C k NAME~), as frank-sdk pad bits */
uint32_t input_injected(void);
