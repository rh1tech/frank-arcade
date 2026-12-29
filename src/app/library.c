/*
 * frank-arcade — the ROM sets on the card (library.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "library.h"

#include <stdio.h>
#include <string.h>

#include "app/settings.h"
#include "ff.h"
#include "frank/platform.h"

static library_item_t item[LIBRARY_MAX] ARC_COLD_BSS;
static int n_items;
static FIL file;       /* one open at a time */
static romset_t rs ARC_COLD_BSS;

static size_t file_read(void *user, uint32_t at, void *to, size_t n) {
    FIL *f = user;
    UINT br = 0;
    frank_watchdog_feed();
    if (f_tell(f) != at && f_lseek(f, at) != FR_OK) return 0;
    return f_read(f, to, (UINT)n, &br) == FR_OK ? br : 0;
}

static bool open_zip(const char *name, romset_io_t *io) {
    char path[96];
    snprintf(path, sizeof path, ROM_DIR "/%s", name);
    if (f_open(&file, path, FA_READ) != FR_OK) return false;
    io->read = file_read;
    io->user = &file;
    io->size = (uint32_t)f_size(&file);
    return true;
}

int library_scan(bool *card) {
    FFDIR d;
    FILINFO fi;
    n_items = 0;
    *card = f_opendir(&d, ROM_DIR) == FR_OK;
    if (!*card) return 0;
    while (n_items < LIBRARY_MAX && f_readdir(&d, &fi) == FR_OK && fi.fname[0]) {
        const char *dot = strrchr(fi.fname, '.');
        if (fi.fattrib & AM_DIR || fi.fname[0] == '.' || !dot || strcasecmp(dot, ".zip")) continue;
        if (strlen(fi.fname) >= sizeof item->file) continue;
        romset_io_t io;
        if (!open_zip(fi.fname, &io)) continue;
        if (romset_scan(&io, &rs) && rs.set >= 0 && !rs.part) {
            library_item_t *it = &item[n_items++];
            strcpy(it->file, fi.fname);
            it->size = io.size, it->set = rs.set, it->missing = rs.missing, it->missing_name = rs.missing_name;
        }
        f_close(&file);
    }
    f_closedir(&d);
    /* in the order of the machine's table */
    for (int i = 1; i < n_items; i++)
        for (int k = i; k && item[k].set < item[k - 1].set; k--) {
            const library_item_t t = item[k];
            item[k] = item[k - 1], item[k - 1] = t;
        }
    return n_items;
}

const library_item_t *library_item(int i) { return &item[i]; }

int library_find(const char *name) {
    for (int i = 0; i < n_items; i++) {
        const size_t l = strlen(name);
        if (!strcasecmp(item[i].file, name) || (!strncasecmp(item[i].file, name, l) && item[i].file[l] == '.')) return i;
    }
    return -1;
}

bool library_load(int i, uint8_t *const *region, uint32_t from, uint32_t to, void *work, romset_progress_t progress,
                  const char **error) {
    romset_io_t io;
    if (!open_zip(item[i].file, &io)) {
        *error = "the card cannot be read";
        return false;
    }
    bool ok = romset_scan(&io, &rs) && rs.set == item[i].set;
    if (ok) ok = romset_load_part(&io, &rs, region, from, to, work, progress, error);
    else *error = "the zip has changed";
    f_close(&file);
    /* a chip's own ROM that MAME keeps apart: used if the card has it */
    bool more = false;
    const rom_set_t *set = &machine.sets[item[i].set];
    for (int k = 0; ok && k < set->n_files; k++) more |= !rs.f[k].have && set->files[k].flags & ROM_OPTIONAL && region[set->files[k].region];
    if (more && open_zip("qsound.zip", &io)) {
        const char *why;
        if (romset_scan(&io, &rs) && rs.set >= 0 && rs.part && !romset_load_part(&io, &rs, region, from, to, work, NULL, &why))
            printf("library: qsound.zip: %s is bad\n", why);
        f_close(&file);
    }
    return ok;
}
