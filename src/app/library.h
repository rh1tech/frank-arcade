/*
 * frank-arcade — the machine's ROM sets on the card: every zip in
 * /arcade/roms that is one of its sets, whole or not.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "romset.h"

#define LIBRARY_MAX 24

typedef struct {
    char file[64];               /* "tmnt.zip" */
    uint32_t size;
    int set;                     /* machine.sets */
    int missing;                 /* files it lacks, and the first of them */
    const char *missing_name;
} library_item_t;

/* looks again; how many there are. *card: the folder could be read */
int library_scan(bool *card);
const library_item_t *library_item(int i);
int library_find(const char *file);   /* -1: not there */

/* the item's ROMs into region[] (see romset_load) */
/* only its files that start in from..to-1 of their region, which region[] then point at */
bool library_load(int i, uint8_t *const *region, uint32_t from, uint32_t to, void *work, romset_progress_t progress,
                  const char **error);
