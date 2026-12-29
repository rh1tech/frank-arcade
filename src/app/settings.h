/*
 * frank-arcade — the settings, kept in /arcade/<machine>.ini (key = value
 * lines).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "machines/machine.h"

#define ARC_DIR "/arcade"
#define ROM_DIR ARC_DIR "/roms"

/* AUTO: the board's own (DAC, HAT, PWM; HDMI only on a board with none);
 * HAT: a PCM5122 DAC HAT */
enum { AOUT_AUTO, AOUT_HDMI, AOUT_I2S, AOUT_PWM, AOUT_HAT, AOUT_OFF, AOUT_COUNT };
/* AUTO: a frame begun behind the display is run but not drawn (its sound
 * made all the same); OFF: every frame drawn, the game slower where it must */
enum { SKIP_AUTO, SKIP_OFF, SKIP_COUNT };
/* the CRT look: scanlines (every second output line at 1/2) or a grille
 * (each pixel's second output column at 3/4); one at a time */
enum { CRT_OFF, CRT_SCANLINES, CRT_GRILLE, CRT_COUNT };
/* the inputs, each given to a player: the NES/SNES ports, the USB pads in
 * the order they were connected, the keyboards (all of them as one) */
enum { IN_NES1, IN_NES2, IN_USB1, IN_USB2, IN_USB3, IN_USB4, IN_KBD, IN_COUNT };
#define IN_USB_PADS 4
enum { PLAYER_OFF, PLAYER_1, PLAYER_COUNT = 1 + MACHINE_PLAYERS };   /* shown: up to machine.players */
#define VOICES_MAX 8   /* machine.voices */
#define DIPS_MAX 12    /* machine.dips */
/* the memory clocks (the CPU stays at 504 MHz): steps of set_psram_mhz /
 * set_flash_mhz, the board's top the last it offers (speed.c) */
#define PSRAM_STEPS 5   /* 66 84 100 126 168 */
#define FLASH_STEPS 4   /* 66 84 100 126 */
#define SET_PSRAM_DEFAULT 3   /* 126 MHz */
#define SET_FLASH_DEFAULT 3   /* 126 MHz */
/* the machine's side of a mapping: what each mapped input presses (its
 * buttons, of which it has machine.buttons, Start, the coin slot, the stick) */
enum { MAP_B1, MAP_START = MACHINE_BUTTONS, MAP_COIN, MAP_UP, MAP_DOWN, MAP_LEFT, MAP_RIGHT, MAP_COUNT };
/* the devices that have a mapping of their own */
enum { DEV_PAD, DEV_USB, DEV_KBD, DEV_COUNT };   /* NES/SNES ports, the USB pads, keyboards */
#define MAP_NONE 0xFF

typedef struct {
    /* picture */
    uint8_t frameskip;             /* SKIP_* */
    uint8_t crt;                   /* CRT_* */
    uint8_t vga;                   /* a DISPLAY_800 machine at 640x480: from the next start */
    /* sound */
    uint8_t audio_out, volume;     /* volume 0..10 */
    uint8_t voice[VOICES_MAX];     /* each of the machine's voices heard */
    /* the machine's DIP switches: an option each */
    uint8_t dip[DIPS_MAX];
    /* system */
    uint8_t welcome;
    uint8_t psram, flash;          /* the memory clocks: from the next start */
    /* controls */
    uint8_t player[IN_COUNT];      /* PLAYER_*: whose buttons each input presses */
    /* map[dev][MAP_*]: pads a FRANK_PAD_* bit number (0..16), keyboards a
     * HID usage; MAP_NONE: nothing */
    uint8_t map[DEV_COUNT][MAP_COUNT];
    char last_file[64];            /* the zip played last: chosen in the list */
} settings_t;

extern settings_t g_set;

void settings_defaults(void);
/* the memory clocks back to the defaults (126 / 126 MHz), from the next start */
void settings_default_clocks(void);
/* DEL held at power-on (frank-sdk: plain DVI this boot, the sound moved off
 * HDMI): the sound back to the board's own output, so the next boots start
 * in DVI too, and the memory clocks to the defaults; saved. Once a boot:
 * call it after each frank_input_poll */
void settings_dvi_check(void);
/* the default mapping of one device */
void settings_default_map(int dev);
void settings_load(void);
/* true when the card took it */
bool settings_save(void);
/* One "key = value" line of the settings file; true if it set something */
bool settings_apply_line(char *line);

extern const char *const set_aout_names[AOUT_COUNT];
extern const char *const set_skip_names[SKIP_COUNT];
extern const char *const set_crt_names[CRT_COUNT];
extern const char *const set_vga_names[2];
extern const char *const set_psram_names[PSRAM_STEPS];
extern const char *const set_flash_names[FLASH_STEPS];
extern const uint16_t set_psram_mhz[PSRAM_STEPS], set_flash_mhz[FLASH_STEPS];
/* a mapped input's name ("Attack", "Start" ...); NULL: the machine has no
 * such button */
const char *set_map_name(int m);
extern const char *const set_player_names[PLAYER_COUNT];
extern const char *const set_input_names[IN_COUNT];   /* "NES port 1" ... */
extern const char *const set_input_keys[IN_COUNT];    /* their keys in the file */
