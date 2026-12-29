/*
 * frank-arcade — the picture of the list of ROM sets (see browser_view.h)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "browser_view.h"

#include <stdio.h>
#include <string.h>

#include "app/library.h"
#include "app/settings.h"
#include "ui_core.h"

void bv_clean_name(const char *file, char *out, int n) {
    snprintf(out, (size_t)n, "%s", file);
    char *dot = strrchr(out, '.');
    if (dot && dot != out && !strchr(dot, ' ')) *dot = 0;
}

/* ---- the page ---- */

void bv_draw_page(const char *board, const char *version) {
    gfx_fill(0, 0, GFX_W, BV_HEADER_H, C_BAR);
    gfx_fill(0, BV_HEADER_H - 2, GFX_W, 2, C_ACCENT);
    gfx_fill(0, BV_HEADER_H, GFX_W, BV_FOOTER_Y - BV_HEADER_H, C_BG);
    gfx_fill(0, BV_FOOTER_Y, GFX_W, GFX_H - BV_FOOTER_Y, C_BAR);
    gfx_hline(0, BV_FOOTER_Y, GFX_W, C_DIVIDER);

    /* the logo: FRANK in greys, ARCADE in the accent colour */
    static const uint8_t grey_rows[PIX_H] = {RAMP_CHROME + 15, RAMP_CHROME + 15, RAMP_CHROME + 14,
                                             RAMP_CHROME + 13, RAMP_CHROME + 12, RAMP_CHROME + 11,
                                             RAMP_CHROME + 10};
    static const uint8_t accent_rows[PIX_H] = {RAMP_ACCENT + 15, RAMP_ACCENT + 15, RAMP_ACCENT + 15,
                                            RAMP_ACCENT + 14, RAMP_ACCENT + 13, RAMP_ACCENT + 12,
                                            RAMP_ACCENT + 11};
    int x = pix_draw(BV_LOGO_X, 15, "FRANK", 3, 0, grey_rows, C_BLACK);
    pix_draw(x + 12, 15, "ARCADE", 3, 0, accent_rows, C_BLACK);

    char right[48];
    snprintf(right, sizeof right, "%s  \xC2\xB7  v%s", board, version);
    text_level_max(9);
    text_draw(&font_small, GFX_W - 24 - text_width(&font_small, right, -1), 31, right, RAMP_CHROME);
    text_level_max(15);
}

/* ---- the list ---- */

/* a set's line: its version, or the game's name when it has none */
static const char *set_line(const rom_set_t *s) { return s->note && s->note[0] ? s->note : s->title; }

static void draw_row(int i, int y, bool chosen) {
    const library_item_t *e = library_item(i);
    const int x = BV_LIST_X;
    uint8_t ramp = e->missing ? RAMP_MUTED : RAMP_TEXT, dim = RAMP_MUTED;
    if (chosen) {
        gfx_round_rect(x - 8, y, BV_LIST_W + 16, BV_ROW_H - 3, 7, RAMP_ACCENT);
        ramp = dim = RAMP_ONSEL;
    }
    text_draw_fit(&font_bold, x, y + 17, BV_LIST_W, set_line(&machine.sets[e->set]), ramp);
    char s[96];
    if (e->missing) snprintf(s, sizeof s, "%s  \xC2\xB7  incomplete", e->file);
    else snprintf(s, sizeof s, "%s  \xC2\xB7  %lu.%lu MB", e->file, (unsigned long)(e->size >> 20),
                  (unsigned long)((e->size >> 10) % 1024 * 10 / 1024));
    text_level_max(chosen ? 12 : 15);
    text_draw_fit(&font_small, x, y + 32, BV_LIST_W, s, dim);
    text_level_max(15);
}

void bv_draw_list(const bv_t *v) {
    char count[24];
    snprintf(count, sizeof count, "%d", v->count);
    const int cw = text_width(&font_small, count, -1);
    if (v->count) text_draw(&font_small, BV_LIST_X + BV_LIST_W - cw, 80, count, RAMP_MUTED);
    text_draw_fit(&font_small, BV_LIST_X, 80, BV_LIST_W - cw - 20, "ROM sets on the card", RAMP_ACCENT);

    for (int r = 0; r < BV_ROWS && v->top + r < v->count; r++)
        draw_row(v->top + r, BV_LIST_Y + r * BV_ROW_H, v->top + r == v->sel);
    const int tx = BV_LIST_X + BV_LIST_W + 11;
    if (v->count <= BV_ROWS) {   /* the panels' divider, where the scroll bar would be */
        gfx_fill(tx, BV_HEADER_H + 16, 1, BV_FOOTER_Y - BV_HEADER_H - 32, C_DIVIDER);
    } else {
        const int ty = BV_LIST_Y, th = BV_ROWS * BV_ROW_H - 3;
        gfx_fill(tx - 1, ty, 2, th, C_DIVIDER);
        int h = th * BV_ROWS / v->count;
        if (h < 16) h = 16;
        gfx_fill(tx - 1, ty + (th - h) * v->top / (v->count - BV_ROWS), 2, h, C_GREY_MID);
    }
    if (!v->count) {
        char s[160];
        if (v->card) snprintf(s, sizeof s, "None found. Copy %s.zip (a MAME set) into " ROM_DIR ".", machine.sets[0].name);
        else snprintf(s, sizeof s, "No card, or no " ROM_DIR " folder on it. Make the folder and copy %s.zip (a MAME set) into it.",
                      machine.sets[0].name);
        text_draw_wrap(&font_body, BV_LIST_X, BV_LIST_Y + 17, BV_LIST_W, 20, 6, s, RAMP_MUTED, true);
    }
}

/* ---- the detail ---- */

enum { CAB_BODY, CAB_SIDE, CAB_EDGE, CAB_ACCENT, CAB_ACCENT_DARK, CAB_GLASS, CAB_GLOW, CAB_WHITE, CAB_RED, CAB_COUNT };

void bv_cabinet_palette(void) {
    const uint32_t rgb[CAB_COUNT] = {0x2A2C34U, 0x1B1C22U, 0x5A5D68U, RGB_ACCENT, RGB_ACCENT_DARK, 0x07080BU,
                                     theme_accent(18), 0xF1F1F3U, 0xE0383CU};
    for (int i = 0; i < CAB_COUNT; i++) pal_set(ART_BASE + i, rgb[i]);
}

/* words of `t` in the pixel font, centred in w, as many lines as fit in h */
static void marquee(int x, int y, int w, int h, const char *t, uint8_t c) {
    char up[64];
    snprintf(up, sizeof up, "%s", t);
    for (char *p = up; *p; p++)
        if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
    char line[4][32];
    int n = 0;
    for (const char *p = up; *p && n < 4; n++) {
        while (*p == ' ') p++;
        int l = 0, brk = 0;
        char b[32];
        while (p[l] && l < 30) {
            snprintf(b, sizeof b, "%.*s", l + 1, p);
            if (pix_width(b, 1) > w) break;
            l++;
            if (!p[l] || p[l] == ' ') brk = l;
        }
        if (!brk) brk = l;
        if (!brk) break;
        snprintf(line[n], sizeof line[n], "%.*s", brk, p);
        p += brk;
    }
    int top = y + (h - (n * 11 - 4)) / 2;
    for (int i = 0; i < n; i++) pix_draw_center(x + w / 2, top + i * 11, line[i], 1, c, NULL, -1);
}

/* the cabinet, seen from the front */
static void draw_cabinet(int x, int y) {
    const uint8_t b = ART_BASE;
    const int w = 126, h = 200;
    gfx_fill(x, y + 4, w, h - 8, b + CAB_SIDE);                             /* the sides */
    gfx_fill(x + 6, y, w - 12, h, b + CAB_BODY);
    gfx_fill(x + 6, y, w - 12, 2, b + CAB_EDGE);
    gfx_fill(x + 10, y + 6, w - 20, 40, b + CAB_ACCENT_DARK);               /* the marquee */
    gfx_fill(x + 12, y + 8, w - 24, 36, b + CAB_ACCENT);
    marquee(x + 16, y + 8, w - 32, 36, machine.title, b + CAB_WHITE);
    gfx_fill(x + 10, y + 52, w - 20, 74, b + CAB_SIDE);                     /* the screen */
    gfx_fill(x + 15, y + 57, w - 30, 64, b + CAB_GLASS);
    for (int j = 0; j < 64; j += 2) gfx_fill(x + 15, y + 57 + j, w - 30, 1, b + CAB_GLOW);
    pix_draw_center(x + w / 2, y + 80, "INSERT", 2, b + CAB_ACCENT, NULL, -1);
    pix_draw_center(x + w / 2, y + 98, "COIN", 2, b + CAB_ACCENT, NULL, -1);
    gfx_fill(x - 4, y + 132, w + 8, 20, b + CAB_EDGE);                      /* the panel */
    gfx_fill(x - 4, y + 134, w + 8, 18, b + CAB_SIDE);
    for (int p = 0; p < 2; p++) {
        const int px = x + 8 + p * 58;
        gfx_fill(px + 4, y + 138, 2, 9, b + CAB_EDGE);                      /* a stick, its buttons */
        gfx_fill(px + 2, y + 136, 6, 5, b + CAB_RED);
        for (int k = 0; k < machine.buttons; k++) {
            const int row = machine.buttons > 3 ? k % 2 : 0, col = machine.buttons > 3 ? k / 2 : k;
            gfx_fill(px + 20 + col * 9, y + (machine.buttons > 3 ? 137 + row * 7 : 141), 5, 4, b + CAB_ACCENT);
        }
    }
    gfx_fill(x + w / 2 - 20, y + 160, 40, 30, b + CAB_SIDE);                /* the coin door */
    for (int k = 0; k < 2; k++) {
        gfx_fill(x + w / 2 - 13 + k * 17, y + 165, 9, 13, b + CAB_RED);
        gfx_fill(x + w / 2 - 9 + k * 17, y + 168, 1, 7, b + CAB_WHITE);
    }
    gfx_fill(x + w / 2 - 14, y + 183, 28, 3, b + CAB_GLASS);
}

static void pill(int *x, int y, const char *label, uint8_t ramp) {
    const int w = text_width(&font_small, label, -1) + 16;
    gfx_round_frame(*x, y, w, 20, 10, ramp);
    text_draw(&font_small, *x + 8, y + 14, label, ramp);
    *x += w + 6;
}

void bv_draw_detail(const bv_t *v, int dx) {
    const int ax = BV_DETAIL_X + dx, ay = BV_ART_Y + 4;
    const library_item_t *e = v->count ? library_item(v->sel) : NULL;
    gfx_shadow(ax + 8, ay + 8, 134, 198, 4, 14, 9, RAMP_SHADOW);
    draw_cabinet(ax + 12, ay);

    /* beside it: the game, who made it, the version */
    const int tx = BV_DETAIL_X + BV_ART_W + 16, tw = 640 - 24 - tx;
    text_draw(&font_small, tx, BV_ART_Y + 12, "ARCADE MACHINE", RAMP_ACCENT);
    int y = BV_ART_Y + 40;
    y += 28 * text_draw_wrap(&font_head, tx, y, tw, 28, 4, e ? machine.sets[e->set].title : machine.title, RAMP_TEXT, true);
    y += 20 * text_draw_wrap(&font_bold, tx, y, tw, 20, 2, machine.maker, RAMP_MUTED, true);
    if (e && machine.sets[e->set].note)
        y += 17 * text_draw_wrap(&font_small, tx, y + 2, tw, 17, 2, machine.sets[e->set].note, RAMP_MUTED, true);
    char buf[24];
    snprintf(buf, sizeof buf, "%d PLAYER%s", machine.players, machine.players == 1 ? "" : "S");
    int px = tx;
    pill(&px, y, buf, RAMP_ACCENT);

    /* under both: what the zip lacks, or the machine */
    const int dy = BV_ART_Y + BV_ART_H + 36;
    char t[200];
    if (e && e->missing) {
        snprintf(t, sizeof t, "This zip cannot be played: %d of the set's files %s not in it, %s first. Get a complete %s.zip.",
                 e->missing, e->missing == 1 ? "is" : "are", e->missing_name, machine.sets[e->set].name);
        text_draw_wrap(&font_body, BV_DETAIL_X, dy, BV_DETAIL_W, 20, 5, t, RAMP_TEXT, true);
    } else {
        int max = text_draw_wrap(&font_body, BV_DETAIL_X, dy, BV_DETAIL_W, 20, 3, machine.hardware, RAMP_TEXT, true);
        text_draw(&font_small, BV_DETAIL_X, dy + max * 20 + 4, "Coins: Select on a pad, 5 on a keyboard.", RAMP_MUTED);
    }
}

/* ---- the footer: the pad's buttons as on the pad ---- */

void bv_draw_footer(const bv_t *v) {
    const int y = BV_FOOTER_Y + 13;
    int x = 24;
    if (v->count && !library_item(v->sel)->missing) x = ui_hint(x, y, UI_BTN_A, "Play");
    x = ui_hint(x, y, UI_BTN_MENU, "Settings");
    if (v->count > 1) {
        char pos[24];
        snprintf(pos, sizeof pos, "%d / %d", v->sel + 1, v->count);
        text_level_max(9);
        text_draw(&font_small, GFX_W - 24 - text_width(&font_small, pos, -1), y + 18, pos, RAMP_CHROME);
        text_level_max(15);
    }
}
