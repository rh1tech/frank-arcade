/*
 * frank-arcade — what the shared code (menus, card, video, sound) knows of a
 * machine. One firmware holds one machine: `machine` below, defined by
 * src/machines/<name>/. Nothing here needs the board: tools/host.c runs the
 * same interface on a computer.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef PICO_ON_DEVICE
#define ARC_HOT(name) __attribute__((section(".time_critical." name)))
#define ARC_COLD_BSS __attribute__((section(".psram_bss")))   /* seldom used data */
#define ARC_HOT_CONST __attribute__((section(".data.hot")))   /* a table read all the time: in SRAM */
#else
#define ARC_HOT(name)
#define ARC_COLD_BSS
#define ARC_HOT_CONST const
#endif

/* ---- ROMs: files of a MAME zip, found by their CRC-32 ---- */

#define ROM_OPTIONAL 1u   /* the machine runs without it */

typedef struct {
    const char *name;     /* MAME's, for messages */
    uint32_t size, crc;
    uint8_t region;
    uint8_t flags;
    uint8_t group, skip;  /* bytes stored in a row, then passed over (MAME's ROM_LOAD16_BYTE: 1, 1) */
    uint32_t offset;
} rom_file_t;

typedef struct {
    const char *name;     /* the zip's name, without .zip */
    const char *title;
    const char *note;     /* "World 4 Players, version X" */
    const rom_file_t *files;
    uint8_t n_files;
} rom_set_t;

typedef struct {
    const char *name;
    uint32_t size;
} rom_region_t;

/* ---- inputs ---- */

/* a player's, set = pressed */
#define IN_UP 0x01u
#define IN_DOWN 0x02u
#define IN_LEFT 0x04u
#define IN_RIGHT 0x08u
#define IN_START 0x10u
#define IN_COIN 0x20u
#define IN_B(n) (0x100u << (n))   /* button n, 0-5 */

#define MACHINE_PLAYERS 4
#define MACHINE_BUTTONS 6

typedef struct {
    uint16_t p[MACHINE_PLAYERS];
    bool service, test;
} machine_in_t;

/* a DIP switch the settings show: `port` and `mask` are the machine's */
typedef struct {
    const char *name;
    const char *help;
    uint8_t port, def, count;     /* def: an index into the options */
    uint16_t mask;
    const char *const *options;
    const uint16_t *values;
} machine_dip_t;

/* a save state's blocks: in and out through one list */
typedef struct {
    void *p;
    uint32_t n;
} machine_block_t;

/* ---- the machine ---- */

/* the picture doubled in: 640x480 at 60 Hz; 800x600 at the machine's own refresh (video.c's game_timing) */
enum { DISPLAY_640, DISPLAY_800 };

/* ROMs of which there are more than memory: one region is not kept in it, but
 * put into the flash once, a window at a time, by the machine's own packing */
typedef struct {
    uint8_t region;
    uint32_t window;
    bool (*have)(int set);        /* it is there already */
    /* the region's bytes from `at` on (0: the start of it all; its end: the end) */
    bool (*put)(int set, uint32_t at, const uint8_t *data, uint32_t n, const char **why);
    /* what the flash had no room for, kept in memory: at every start the region's bytes from here on (its end: none) are
     * put there, a window at a time; then n = 0, the window freed: a chance to move them into its place */
    uint32_t (*rest)(int set);
    bool (*put_rest)(int set, uint32_t at, const uint8_t *data, uint32_t n, const char **why);
} machine_store_t;

typedef struct {
    const char *id;               /* "tmnt": the files on the card */
    const char *title;            /* the welcome screen's */
    const char *maker;            /* "Konami, 1989" */
    const char *hardware;         /* a line on what is emulated */
    uint8_t accent[3];            /* the menus' colour */

    const rom_set_t *sets;
    uint8_t n_sets;
    const rom_region_t *regions;
    uint8_t n_regions;

    uint16_t w, h;                /* the picture */
    uint32_t mhz_refresh;         /* 1/1000 Hz */
    bool rgb444;                  /* draw()'s pixels are 0x0RGB, what the HDMI sends, not BGR555 */
    uint8_t n_fb;                 /* the frame buffers at machine_fast's start: 2 taken in turns, or 1 */
    uint8_t display;              /* DISPLAY_* */
    uint32_t audio_rate;          /* audio()'s samples a second */
    uint8_t players, buttons;
    const char *button[MACHINE_BUTTONS];
    const machine_dip_t *dips;
    uint8_t n_dips;
    const char *const *voices;    /* sounds the settings can turn off */
    uint8_t n_voices;

    /* the ROMs are in the regions (each at least 8-byte aligned). `fast`:
     * MACHINE_FAST bytes of SRAM, the machine's until the menus take them (then
     * put aside and brought back whole). False: `machine_error` says why */
    bool (*init)(int set, uint8_t *const *region);
    void (*reset)(void);
    /* a frame: the CPUs run; `draw` false: the picture is not wanted */
    void (*frame)(const machine_in_t *in, bool draw);
    /* the frame's picture, `w` x `h` BGR555 (bit 15 to be ignored), or RGB444 */
    void (*draw)(uint16_t *fb);
    /* or draw() only says what to draw, and this does it, core 1's on the
     * board, a piece a call: only rows the beam has left (`beam`: rows shown
     * since the start, machine.h a frame). False: nothing to do now. NULL: none */
    bool (*work)(uint32_t beam);
    bool (*idle)(void);             /* a piece of what can wait, under a millisecond, while core 0 has time. false: nothing left. NULL: none */
    void (*stat)(uint32_t frames);  /* `stat` on the console: its own lines, since the last. NULL: none */
    /* the frame's sound: audio_begin (core 0, after frame()) queues it,
     * audio (core 1 on the board) makes `max` stereo samples more of the
     * oldest frame queued; fewer (0 too) at its end, and only there */
    bool (*audio_begin)(void);
    int (*audio)(int16_t *lr, int max);
    bool sound_core0;               /* core 1 has enough to draw: the sound is made on core 0, while it waits for the display */
    bool sound_both;                /* core 1 has nearly enough: core 0 makes some of it too, while it waits (one of them at a time) */
    void (*set_dips)(const uint8_t *option);   /* an index for each dip */
    void (*set_voices)(uint32_t on);
    /* save states: everything not in the regions, in `fast` or not. save:
     * bytes written; load: false when they are not this version's */
    size_t state_max;
    size_t (*save)(uint8_t *to, size_t max);
    bool (*load)(const uint8_t *from, size_t n);
    /* or, for a machine too big for a copy: its state where it is, none of it
     * in machine_fast. pause: before the menus take that, the state's blocks;
     * wake: machine_fast is the machine's again, but nothing it had there;
     * loaded: the blocks are another state's */
    int (*pause)(machine_block_t *b, uint32_t *magic);
    void (*wake)(bool loaded);
    const machine_store_t *store;   /* NULL: every region is in memory */
    /* what the cabinet keeps with the power off; NULL: nothing */
    uint8_t *nvram;
    size_t nvram_size;
} machine_t;

extern const machine_t machine;
extern const char *machine_error;

/* called now and then by a machine's long work (init): the watchdog's food */
void machine_busy(void);
/* called over and over where a machine's frame waits for core 1 */
void machine_waiting(void);
/* what a machine's store and big buffers stand on */
void *machine_alloc(size_t n);                   /* slow memory (PSRAM), never the last of it */
uint8_t *machine_lent(uint32_t *bytes);          /* the menus' screens, a machine's own while it runs; written over in a pause */
uint32_t machine_us(void);
const uint8_t *machine_flash(uint32_t *room);    /* the flash free for it, to read */
bool machine_flash_write(uint32_t at, const uint8_t *sector);   /* 4 KB, in SRAM; in order from 0 or 4096 */
static inline void machine_barrier(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }

/* the SRAM the menus' screen and the machine share (640 x 480) */
#define MACHINE_FAST (640 * 480)
extern uint8_t machine_fast[MACHINE_FAST];

/* (save states through machine_block_t) */
size_t machine_blocks_save(uint32_t magic, const machine_block_t *b, int n, uint8_t *to, size_t max);
bool machine_blocks_load(uint32_t magic, const machine_block_t *b, int n, const uint8_t *from, size_t size);

#ifdef __cplusplus
}
#endif
