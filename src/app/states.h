/*
 * frank-arcade — what a machine leaves on the card: save states (four slots
 * a set, each with its picture) and the memory a cabinet keeps (states.c).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* the set that runs: its files' names */
void states_begin(const char *set);

/* the machine as it is now, taken before the menus take machine_fast; shot:
 * the menu's picture of it. False: no memory */
bool states_take(const uint8_t *shot);
bool states_thumb(int slot, uint8_t *thumb);
bool states_save(int slot);
/* reads the slot; the machine gets it from states_give(), once machine_fast
 * is back */
bool states_load(int slot);
bool states_give(void);   /* true: a state was given */

void nvram_load(void);
void nvram_save(void);    /* if it has changed */
