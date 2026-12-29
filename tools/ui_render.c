/*
 * frank-arcade — the menus of a machine drawn on this computer by the
 * firmware's own code, saved as PPM: ui_render OUTDIR
 * (./tools/host.sh MACHINE ui builds it). KBD=1: the hints for a keyboard.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/library.h"
#include "app/settings.h"
#include "ui/browser.h"
#include "ui/ingame.h"
#include "ui/padview.h"
#include "ui/settings_ui.h"
#include "ui/ui_core.h"
#include "ui/welcome.h"

static uint8_t fb[UI_SCREEN_W * UI_SCREEN_H];
static uint32_t pal_shown[256], ms, held_now;
static int frame;
static const char *out_dir;

typedef struct {
    int frame;
    uint32_t buttons;   /* held from this frame on */
    const char *dump;   /* or the screen saved as this */
} step_t;
static const step_t *script;

static void dump(const char *name) {
    char path[512];
    snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
    FILE *f = fopen(path, "wb");
    if (!f) exit(1);
    fprintf(f, "P6\n640 480\n255\n");
    for (size_t i = 0; i < sizeof fb; i++) {
        const uint32_t c = pal_shown[fb[i]];
        const uint8_t p[3] = {(uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c};
        fwrite(p, 1, 3, f);
    }
    fclose(f);
}

uint8_t *ui_hal_fb(void) { return fb; }
void ui_hal_wait_vblank(void) {
    ms += 16, frame++;
    if (frame > 5000) fprintf(stderr, "ui_render: a screen did not end\n"), exit(1);
    for (const step_t *s = script; s && s->frame; s++)
        if (s->frame == frame) {
            if (s->dump) dump(s->dump);
            else held_now = s->buttons;
        }
}
void ui_hal_palette(const uint32_t *rgb) {
    for (int i = 0; i < 256; i++) pal_shown[i] = ui_hal_quantize(rgb[i]);
}
void *ui_hal_alloc(size_t n) { return calloc(1, n); }
uint32_t ui_hal_ms(void) { return ms; }
uint32_t ui_hal_buttons(void) { return held_now; }
bool ui_hal_kbd_hints(void) { return getenv("KBD") != NULL; }
bool ui_hal_text_crisp(void) { return false; }
int ui_hal_char(void) { return 0; }
void ui_hal_audio(const int16_t *s, int n) { (void)s, (void)n; }
uint32_t ui_hal_pad_raw(int dev, int port) { (void)dev, (void)port; return 0; }
bool ui_hal_key_held(uint8_t key) { (void)key; return false; }
int ui_hal_key_pressed(void) { return 0; }
uint32_t ui_hal_quantize(uint32_t c) {   /* HSTX: 5 bits a channel */
    uint32_t out = 0;
    for (int sh = 0; sh <= 16; sh += 8) out |= (uint32_t)(((c >> sh & 255) >> 3) * 255 / 31) << sh;
    return out;
}
bool settings_save(void) { return true; }
void machine_busy(void) {}
void machine_waiting(void) {}

/* a card with every set of the machine, the second one incomplete */
static library_item_t items[LIBRARY_MAX];
static int n_items;
int library_scan(bool *card) {
    *card = true;
    return n_items;
}
const library_item_t *library_item(int i) { return &items[i]; }
int library_find(const char *f) { (void)f; return 0; }

static void begin(const step_t *s) { script = s, frame = 0, held_now = 0; }
static int present(int in) { return in == IN_NES1 || in == IN_KBD; }
static bool thumb(int slot, uint8_t *t) {
    for (int i = 0; i < THUMB_W * THUMB_H; i++) t[i] = (uint8_t)((i % THUMB_W + i / THUMB_W) >> 3 & 63);
    return slot == 0;
}
static bool yes(int slot) { (void)slot; return true; }

int main(int argc, char **argv) {
    if (argc < 2) return 2;
    out_dir = argv[1];
    settings_defaults();
    ui_init();
    welcome_run("M2", "1.00", "504 / 126 / 126 MHz") ;
    static const step_t w[] = {{130, 0, "welcome"}, {140, UI_BTN_A, NULL}, {0, 0, NULL}};
    begin(w);
    welcome_run("M2", "1.00", "504 / 126 / 126 MHz");

    int item = 0;
    static const step_t e[] = {{30, 0, "list-empty"}, {40, UI_BTN_MENU, NULL}, {0, 0, NULL}};
    begin(e);
    browser_run(&item, "M2", "1.00", NULL);
    for (n_items = 0; n_items < machine.n_sets && n_items < LIBRARY_MAX; n_items++) {
        library_item_t *it = &items[n_items];
        snprintf(it->file, sizeof it->file, "%s.zip", machine.sets[n_items].name);
        it->size = 2900000, it->set = n_items, it->missing = n_items == 1 ? 2 : 0;
        it->missing_name = machine.sets[n_items].files[1].name;
    }
    static const step_t l[] = {{30, 0, "list"}, {35, UI_BTN_DOWN, NULL}, {37, 0, NULL}, {70, 0, "list-incomplete"},
                               {75, UI_BTN_MENU, NULL}, {0, 0, NULL}};
    begin(l);
    browser_run(&item, "M2", "1.00", NULL);

    static const step_t o[] = {{20, 0, "loading"}, {0, 0, NULL}};
    begin(o);
    loading_begin(machine.sets[0].title, "M2", "1.00");
    for (int i = 0; i < 60; i++) loading_progress((uint32_t)i, 60, machine.sets[0].files[i / 10 % machine.sets[0].n_files].name);

    /* the settings: every category's items */
    static const char *const names[] = {"set-picture", "set-sound", "set-voices", "set-dips", "set-controls", "set-system"};
    const settings_ui_ctx_t c = {.board = "M2", .version = "1.00", .input_present = present, .psram_steps = 4, .flash_steps = 4};
    for (int k = 0; k < 6; k++) {
        static step_t s[32];
        int n = 0, f = 20;
        memset(s, 0, sizeof s);
        if (k) s[n++] = (step_t){f, UI_BTN_DOWN, NULL}, s[n++] = (step_t){f + 2, 0, NULL}, f += 4;
        s[n++] = (step_t){f, UI_BTN_A, NULL}, s[n++] = (step_t){f + 2, 0, NULL};
        s[n++] = (step_t){f + 6, 0, names[k]};
        s[n++] = (step_t){f + 8, UI_BTN_B, NULL}, s[n++] = (step_t){f + 10, 0, NULL}, s[n++] = (step_t){f + 12, UI_BTN_B, NULL};
        begin(s);
        settings_ui_run(&c);
    }
    static const step_t p[] = {{40, 0, "controls"}, {45, UI_BTN_B, NULL}, {0, 0, NULL}};
    begin(p);
    padview_run("M2", "1.00");

    static uint8_t shot[SHOT_W * SHOT_H], rgb[64][3];
    for (int i = 0; i < 64; i++) rgb[i][0] = (uint8_t)((i >> 4) * 85), rgb[i][1] = (uint8_t)((i >> 2 & 3) * 85), rgb[i][2] = (uint8_t)((i & 3) * 85);
    for (int i = 0; i < SHOT_W * SHOT_H; i++) shot[i] = (uint8_t)((i % SHOT_W / 40) * 8 + (i / SHOT_W / 30));
    const ingame_ctx_t g = {shot, (const uint8_t (*)[3])rgb, machine.title, thumb, yes, yes};
    static const step_t m[] = {{30, 0, "ingame"}, {32, UI_BTN_DOWN, NULL}, {34, 0, NULL}, {36, UI_BTN_A, NULL}, {38, 0, NULL},
                               {46, 0, "slots"}, {48, UI_BTN_B, NULL}, {50, 0, NULL}, {54, UI_BTN_B, NULL}, {0, 0, NULL}};
    begin(m);
    ingame_menu(&g);
    return 0;
}
