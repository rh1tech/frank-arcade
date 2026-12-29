/*
 * frank-arcade — a machine's ROMs out of a MAME zip: found by CRC-32 (names
 * change between MAME's versions), unpacked straight into their regions.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "machines/machine.h"

#define ROMSET_MAX_FILES 32

typedef struct {
    size_t (*read)(void *user, uint32_t at, void *to, size_t n);   /* bytes read */
    void *user;
    uint32_t size;
} romset_io_t;

typedef struct {
    int set;                             /* the machine's best match, -1 none */
    int missing;                         /* files of it not in the zip (not the optional ones) */
    const char *missing_name;            /* the first of them */
    bool part;                           /* it has nothing but optional files (qsound.zip): not a set, but romset_load takes them from it */
    struct {
        uint32_t at, csize, size;        /* the local header; as stored, unpacked */
        uint16_t method;
        bool have;
    } f[ROMSET_MAX_FILES];
} romset_t;

/* the zip's directory against the machine's sets */
bool romset_scan(const romset_io_t *io, romset_t *r);
/* every file of the set into region[] (NULL: that region skipped), its CRC
 * checked; `work`: ROMSET_WORK bytes. progress: bytes done, of */
#define ROMSET_WORK (11 * 1024 + 32768 + 16384)
typedef void (*romset_progress_t)(uint32_t done, uint32_t of, const char *name);
bool romset_load(const romset_io_t *io, const romset_t *r, uint8_t *const *region, void *work,
                 romset_progress_t progress, const char **error);
/* only the files that start in from..to-1 of their region; region[] point at `from` */
bool romset_load_part(const romset_io_t *io, const romset_t *r, uint8_t *const *region, uint32_t from, uint32_t to,
                      void *work, romset_progress_t progress, const char **error);
