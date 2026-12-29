/*
 * frank-arcade — the settings: defaults and names (settings_io.c reads and
 * writes them)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "settings.h"

#include <stdio.h>
#include <string.h>

#ifdef PICO_ON_DEVICE
#include "frank/video.h"
#endif

settings_t g_set;

const char *const set_aout_names[AOUT_COUNT] = {"Board", "HDMI", "I2S", "PWM", "PCM5122", "Off"};
const char *const set_skip_names[SKIP_COUNT] = {"Auto", "Off"};
const char *const set_crt_names[CRT_COUNT] = {"Off", "Scanlines", "Grille"};
const char *const set_vga_names[2] = {"800x600", "640x480"};
const char *const set_player_names[PLAYER_COUNT] = {"Off", "Player 1", "Player 2", "Player 3", "Player 4"};
const char *const set_input_names[IN_COUNT] = {"NES port 1", "NES port 2", "USB pad 1", "USB pad 2",
                                               "USB pad 3", "USB pad 4", "Keyboard"};
const char *const set_input_keys[IN_COUNT] = {"player_nes1", "player_nes2", "player_usb1", "player_usb2",
                                              "player_usb3", "player_usb4", "player_keyboard"};
const char *const set_psram_names[PSRAM_STEPS] = {"66 MHz", "84 MHz", "100 MHz", "126 MHz", "168 MHz"};
const char *const set_flash_names[FLASH_STEPS] = {"66 MHz", "84 MHz", "100 MHz", "126 MHz"};
const uint16_t set_psram_mhz[PSRAM_STEPS] = {66, 84, 100, 126, 168};   /* at 504 MHz: /8 (63), /6, /5, /4, /3 */
const uint16_t set_flash_mhz[FLASH_STEPS] = {66, 84, 100, 126};

void settings_default_clocks(void) {
    g_set.psram = SET_PSRAM_DEFAULT;
    g_set.flash = SET_FLASH_DEFAULT;
}

#ifdef PICO_ON_DEVICE
void settings_dvi_check(void) {
    static bool done;
    if (done || !frank_video_dvi_forced()) return;
    done = true;
    g_set.audio_out = AOUT_AUTO;
    settings_default_clocks();
    settings_save();
    printf("DEL at power-on: DVI, the sound on the board's output, the clocks 126 / 126 MHz: saved\n");
}
#endif

const char *set_map_name(int m) {
    static const char *const rest[] = {"Start", "Coin", "Up", "Down", "Left", "Right"};
    if (m >= MAP_START) return rest[m - MAP_START];
    return m < machine.buttons ? machine.button[m] : NULL;
}

/* FRANK_PAD_* bit numbers (frank/input.h) */
enum { P_UP, P_DOWN, P_LEFT, P_RIGHT, P_SOUTH, P_EAST, P_WEST, P_NORTH, P_L1, P_R1, P_L2, P_R2,
       P_START, P_SELECT };

void settings_default_map(int dev) {
    /* a USB pad: the machine's buttons in the order left, bottom, top, right,
     * L1, R1 */
    static const uint8_t pad[MAP_COUNT] = {P_WEST, P_SOUTH, P_NORTH, P_EAST, P_L1, P_R1, P_START, P_SELECT,
                                           P_UP, P_DOWN, P_LEFT, P_RIGHT};
    /* an NES pad has two buttons, B (SOUTH) and A (EAST): a machine with no
     * more than two is played on it */
    static const uint8_t nes[MAP_COUNT] = {P_SOUTH, P_EAST, P_WEST, P_NORTH, P_L1, P_R1, P_START, P_SELECT,
                                           P_UP, P_DOWN, P_LEFT, P_RIGHT};
    /* HID usages: Z X C V, or two rows (A Z S X D C) for a machine with more;
     * Enter, 5, the arrows */
    static const uint8_t kbd4[MAP_COUNT] = {0x1D, 0x1B, 0x06, 0x19, MAP_NONE, MAP_NONE, 0x28, 0x22,
                                            0x52, 0x51, 0x50, 0x4F};
    static const uint8_t kbd6[MAP_COUNT] = {0x04, 0x1D, 0x16, 0x1B, 0x07, 0x06, 0x28, 0x22,
                                            0x52, 0x51, 0x50, 0x4F};
    memcpy(g_set.map[dev], dev == DEV_KBD ? (machine.buttons > 4 ? kbd6 : kbd4)
                         : dev == DEV_PAD && machine.buttons <= 2 ? nes : pad, MAP_COUNT);
}

void settings_defaults(void) {
    memset(&g_set, 0, sizeof g_set);
    g_set.frameskip = SKIP_AUTO;
    /* the board's own output: the picture plain DVI, which every display
     * shows (frank-sdk's standard; HDMI with its sound when chosen) */
    g_set.audio_out = AOUT_AUTO;
    g_set.volume = 10;
    memset(g_set.voice, 1, sizeof g_set.voice);
    for (int i = 0; i < machine.n_dips && i < DIPS_MAX; i++) g_set.dip[i] = machine.dips[i].def;
    g_set.welcome = 1;
    settings_default_clocks();
    /* the ports and the pads each a player, as many as the machine has */
    g_set.player[IN_NES1] = g_set.player[IN_KBD] = PLAYER_1;
    g_set.player[IN_NES2] = (uint8_t)(PLAYER_1 + 1 % machine.players);
    for (int u = 0; u < IN_USB_PADS; u++) g_set.player[IN_USB1 + u] = (uint8_t)(PLAYER_1 + u % machine.players);
    for (int d = 0; d < DEV_COUNT; d++) settings_default_map(d);
}
