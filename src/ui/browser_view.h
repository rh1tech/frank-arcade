/*
 * frank-arcade — the picture of the list of the machine's ROM sets: the sets
 * found on the left, the chosen one on the right. Drawing only.
 *
 *   header   0..51     logo, board and version
 *   list     16..271   the sets
 *   detail   296..623  a cabinet, beside it the game and the version, under
 *                      both the machine, or what the zip lacks
 *   footer   428..479  the buttons
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define BV_HEADER_H 52
#define BV_LOGO_X 24        /* the logo's left edge: the screens' titles start there too */
#define BV_FOOTER_Y 428
#define BV_LIST_X 24        /* the list lines up with the logo */
#define BV_LIST_W 240       /* the chosen row reaches 8 beyond */
#define BV_LIST_Y 92        /* the first row */
#define BV_ROW_H 42         /* two lines: the version, the file */
#define BV_ROWS 7
#define BV_DETAIL_X 296
#define BV_DETAIL_W (640 - 24 - BV_DETAIL_X)
#define BV_ART_W 150
#define BV_ART_H 207
#define BV_ART_Y 68

typedef struct {
    bool card;                 /* the ROM folder could be read */
    int count, sel, top;       /* library_item()s; top: the first row shown */
} bv_t;

/* Without a trailing extension or (...) tags */
void bv_clean_name(const char *file, char *out, int n);
/* The cabinet's colours, in the art entries */
void bv_cabinet_palette(void);
/* The header, footer and empty panels, into the current target */
void bv_draw_page(const char *board, const char *version);
void bv_draw_list(const bv_t *v);
/* The detail column, dx to the right (a slide), its text at the current
 * text_level_max (a fade) */
void bv_draw_detail(const bv_t *v, int dx);
void bv_draw_footer(const bv_t *v);
/* The rectangles they own: for ui_back_restore / ui_copy_rect */
#define BV_LIST_RECT BV_LIST_X - 8, BV_HEADER_H + 4, BV_LIST_W + 20, BV_FOOTER_Y - BV_HEADER_H - 8
#define BV_DETAIL_RECT BV_DETAIL_X - 24, BV_HEADER_H + 4, 640 - BV_DETAIL_X + 24, BV_FOOTER_Y - BV_HEADER_H - 8
#define BV_FOOTER_RECT 0, BV_FOOTER_Y + 1, 640, 480 - BV_FOOTER_Y - 1
