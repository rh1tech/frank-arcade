/*
 * frank-arcade — the list of ROM sets, and the page while one loads (see
 * browser.h). Every frame the loop reads the buttons, moves the choice, and
 * redraws what changed into ui_back, then copies those rectangles in after
 * the vertical blank. The detail column fades when the choice moves.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "browser.h"

#include <stdio.h>
#include <string.h>

#include "app/library.h"
#include "app/settings.h"
#include "browser_view.h"
#include "ui_core.h"

static bv_t v;
static bool scanned;

static void draw_list(void) {
    ui_back_restore(BV_LIST_RECT);
    gfx_target(ui_back);
    bv_draw_list(&v);
    gfx_target(NULL);
}

static void draw_footer(void) {
    ui_back_restore(BV_FOOTER_RECT);
    gfx_target(ui_back);
    bv_draw_footer(&v);
    gfx_target(NULL);
}

/* the detail of item `of` at level 0..15 (0: nothing) */
static void draw_detail(int of, int level) {
    ui_back_restore(BV_DETAIL_RECT);
    if (level > 0) {
        bv_t d = v;
        d.sel = of;
        gfx_target(ui_back);
        text_level_max(level);
        bv_draw_detail(&d, 0);
        text_level_max(15);
        gfx_target(NULL);
    }
}

browser_result_t browser_run(int *item, const char *board, const char *version, bool (*interrupted)(void)) {
    if (!scanned) {
        v.count = library_scan(&v.card);
        const int i = g_set.last_file[0] ? library_find(g_set.last_file) : 0;
        v.sel = i > 0 ? i : 0;
        scanned = v.count > 0;
    }
    if (v.sel >= v.count) v.sel = 0;
    if (v.sel >= BV_ROWS) v.top = v.sel - BV_ROWS + 1;

    theme_load_palette();
    bv_cabinet_palette();
    gfx_target(ui_bg);
    bv_draw_page(board, version);
    gfx_target(NULL);
    memcpy(ui_back, ui_bg, GFX_W * GFX_H);
    draw_list();
    draw_footer();
    int shown = v.sel, level = 15;
    draw_detail(shown, level);
    ui_show(0);
    ui_present();
    ui_fade_in(14);
    ui_input_flush();

    uint32_t looked = ui_hal_ms();
    for (;;) {
        const uint32_t in = ui_input(NULL);
        bool list_dirty = false, footer_dirty = ui_hints_stale(), detail_dirty = false;
        const int old = v.sel;
        if (v.count) {
            if (in & UI_BTN_UP) v.sel = (v.sel + v.count - 1) % v.count;
            if (in & UI_BTN_DOWN) v.sel = (v.sel + 1) % v.count;
            if (in & (UI_BTN_L | UI_BTN_LEFT)) v.sel = v.sel > BV_ROWS ? v.sel - BV_ROWS : 0;
            if (in & (UI_BTN_R | UI_BTN_RIGHT)) v.sel = v.sel + BV_ROWS < v.count ? v.sel + BV_ROWS : v.count - 1;
            if (in & (UI_BTN_A | UI_BTN_START) && !(in & UI_BTN_MENU) && !library_item(v.sel)->missing) {
                *item = v.sel;
                snprintf(g_set.last_file, sizeof g_set.last_file, "%s", library_item(v.sel)->file);
                ui_fade_out(12);
                return BROWSER_PLAY;
            }
        } else if (ui_hal_ms() - looked > 2000) {   /* a card put in, or a file on it */
            looked = ui_hal_ms();
            const bool card = v.card;
            v.count = library_scan(&v.card);
            if (v.count || card != v.card) list_dirty = footer_dirty = detail_dirty = true;
            scanned = v.count > 0;
        }
        if (in & UI_BTN_MENU) {
            ui_fade_out(10);
            return BROWSER_SETTINGS;
        }
        if (interrupted && interrupted()) {
            ui_fade_out(8);
            return BROWSER_INTERRUPTED;
        }
        if (v.sel != old) {
            if (v.sel < v.top) v.top = v.sel;
            if (v.sel >= v.top + BV_ROWS) v.top = v.sel - BV_ROWS + 1;
            list_dirty = footer_dirty = true;
        }
        /* the old detail out, the new one in */
        if (shown != v.sel) {
            level = level > 5 ? level - 5 : 0;
            if (!level) shown = v.sel;
            detail_dirty = true;
        } else if (level < 15) {
            level = level + 3 > 15 ? 15 : level + 3;
            detail_dirty = true;
        }
        if (list_dirty) draw_list();
        if (footer_dirty) draw_footer();
        if (detail_dirty) draw_detail(shown, level);
        ui_hal_wait_vblank();
        if (list_dirty) ui_copy_rect(BV_LIST_RECT);
        if (footer_dirty) ui_copy_rect(BV_FOOTER_RECT);
        if (detail_dirty) ui_copy_rect(BV_DETAIL_RECT);
    }
}

/* ---- the page while a set loads ---- */

#define BAR_X 120
#define BAR_Y 270
#define BAR_W 400
static const uint8_t accent_rows[PIX_H] = {RAMP_ACCENT + 15, RAMP_ACCENT + 15, RAMP_ACCENT + 15, RAMP_ACCENT + 14,
                                           RAMP_ACCENT + 13, RAMP_ACCENT + 12, RAMP_ACCENT + 11};
static int bar_w;
static char bar_name[32];

void loading_begin(const char *what, const char *board, const char *version) {
    theme_load_palette();
    gfx_target(ui_bg);
    bv_draw_page(board, version);
    pix_draw_center(GFX_W / 2, 176, "LOADING", 3, 0, accent_rows, C_BLACK);
    text_draw_center(&font_body, GFX_W / 2, 232, what, RAMP_TEXT);
    gfx_fill(BAR_X, BAR_Y, BAR_W, 6, C_DIVIDER);
    gfx_target(NULL);
    memcpy(ui_back, ui_bg, GFX_W * GFX_H);
    bar_w = 0, bar_name[0] = 0;
    ui_show(0);
    ui_present();
    ui_fade_in(8);
}

void loading_progress(uint32_t done, uint32_t of, const char *name) {
    const int w = of ? (int)((uint64_t)done * BAR_W / of) : 0;
    const bool new_name = name && strncmp(name, bar_name, sizeof bar_name - 1);
    if (w == bar_w && !new_name) return;
    bar_w = w;
    gfx_target(ui_back);
    gfx_fill(BAR_X, BAR_Y, w, 6, C_ACCENT);
    if (new_name) {
        snprintf(bar_name, sizeof bar_name, "%s", name);
        ui_back_restore(BAR_X, BAR_Y + 14, BAR_W, 24);
        text_draw_center(&font_small, GFX_W / 2, BAR_Y + 30, bar_name, RAMP_MUTED);
    }
    gfx_target(NULL);
    ui_present_rect(BAR_X, BAR_Y, BAR_W, 40);
}

void loading_error(const char *why) {
    char line[64];
    gfx_target(ui_bg);
    bv_draw_page("", "");
    pix_draw_center(GFX_W / 2, 176, "CANNOT LOAD IT", 3, 0, accent_rows, C_BLACK);
    text_draw_center(&font_body, GFX_W / 2, 232, why ? why : "The machine did not start", RAMP_TEXT);
    text_draw_center(&font_small, GFX_W / 2, 270, ui_hint_line(line, sizeof line, "back to the list", "back"), RAMP_MUTED);
    gfx_target(NULL);
    memcpy(ui_back, ui_bg, GFX_W * GFX_H);
    ui_show(256);
    ui_present();
    ui_input_flush();
    while (!(ui_input(NULL) & (UI_BTN_A | UI_BTN_B | UI_BTN_START))) ui_hal_wait_vblank();
    ui_fade_out(8);
}
