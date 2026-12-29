/*
 * frank-arcade — the list of the machine's ROM sets found on the card.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum { BROWSER_PLAY, BROWSER_SETTINGS, BROWSER_INTERRUPTED } browser_result_t;

/* Shows the list (faded in) until a set is chosen (BROWSER_PLAY: *item is its
 * library_item), the settings are asked for, or interrupted() says so (a set
 * asked for from the console); faded out each way. */
browser_result_t browser_run(int *item, const char *board, const char *version, bool (*interrupted)(void));

/* The page while a set loads: `what` it is; progress as romset_load gives it.
 * loading_error: why it did not, until a button is pressed */
void loading_begin(const char *what, const char *board, const char *version);
void loading_progress(uint32_t done, uint32_t of, const char *name);
void loading_error(const char *why);
