/*
 * frank-arcade — ROMs out of a MAME zip (romset.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "romset.h"

#include <string.h>

#include "miniz.h"

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t le16(const uint8_t *p) { return p[0] | p[1] << 8; }
static bool rd(const romset_io_t *io, uint32_t at, void *to, size_t n) { return io->read(io->user, at, to, n) == n; }

/* the end of central directory record: its directory's place and entries */
static bool find_dir(const romset_io_t *io, uint32_t *at, unsigned *count) {
    uint8_t b[256];
    for (uint32_t back = 22; back <= io->size && back < 65536 + 22 + sizeof b; back += sizeof b - 22) {
        const uint32_t from = io->size - back > sizeof b - 22 ? io->size - back - (sizeof b - 22) : 0;
        const size_t n = io->size - from < sizeof b ? io->size - from : sizeof b;
        if (!rd(io, from, b, n)) return false;
        for (int i = (int)n - 22; i >= 0; i--)
            if (le32(b + i) == 0x06054b50) {
                *count = le16(b + i + 10);
                *at = le32(b + i + 16);
                return *at < io->size;
            }
    }
    return false;
}

bool romset_scan(const romset_io_t *io, romset_t *r) {
    memset(r, 0, sizeof *r);
    r->set = -1;
    uint32_t at;
    unsigned count;
    if (!find_dir(io, &at, &count)) return false;
    /* how much of each set the zip has */
    uint32_t have[16] = {0};
    const int sets = machine.n_sets < 16 ? machine.n_sets : 16;
    for (int pass = 0; pass < 2; pass++) {
        uint32_t p = at;
        for (unsigned i = 0; i < count; i++) {
            uint8_t h[46];
            if (!rd(io, p, h, sizeof h) || le32(h) != 0x02014b50) return false;
            const uint32_t crc = le32(h + 16);
            for (int s = 0; s < sets; s++) {
                if (pass && s != r->set) continue;
                const rom_set_t *set = &machine.sets[s];
                for (int k = 0; k < set->n_files; k++) {
                    if (set->files[k].crc != crc || set->files[k].size != le32(h + 24)) continue;
                    if (!pass) {
                        have[s] |= 1u << k;
                    } else {
                        r->f[k].have = true;
                        r->f[k].method = (uint16_t)le16(h + 10);
                        r->f[k].csize = le32(h + 20), r->f[k].size = le32(h + 24), r->f[k].at = le32(h + 42);
                    }
                }
            }
            p += 46 + le16(h + 28) + le16(h + 30) + le16(h + 32);
        }
        if (!pass) {
            int best = 99;
            for (int s = 0; s < sets; s++) {
                int miss = 0;
                for (int k = 0; k < machine.sets[s].n_files; k++)
                    if (!(have[s] >> k & 1) && !(machine.sets[s].files[k].flags & ROM_OPTIONAL)) miss++;
                if (have[s] && miss < best) best = miss, r->set = s;
            }
            if (r->set < 0) return true;
            r->missing = best;
        }
    }
    const rom_set_t *set = &machine.sets[r->set];
    r->part = true;
    for (int k = 0; k < set->n_files; k++)
        if (r->f[k].have && !(set->files[k].flags & ROM_OPTIONAL)) r->part = false;
    for (int k = 0; k < set->n_files && !r->missing_name; k++)
        if (!r->f[k].have && !(set->files[k].flags & ROM_OPTIONAL)) r->missing_name = set->files[k].name;
    return true;
}

/* where a file ends in its region */
static uint32_t file_end(const rom_file_t *f) {
    return f->offset + (f->skip ? (f->size - 1) / f->group * (uint32_t)(f->group + f->skip) + f->group : f->size);
}

/* n bytes of a file, from byte `pos` of it, into their places: those that are in from..to of the region, whose byte `from` is d[0] */
static void place(const rom_file_t *f, uint8_t *d, uint32_t from, uint32_t to, uint32_t pos, const uint8_t *s, size_t n) {
    if (!f->skip) {
        uint32_t at = f->offset + pos, k = 0;
        if (at < from) k = from - at;
        if (k >= n || at + k >= to) return;
        n -= k, at += k;
        memcpy(d + (at - from), s + k, n < to - at ? n : to - at);
        return;
    }
    const uint32_t g = f->group, step = g + f->skip;
    for (size_t i = 0; i < n; i++, pos++) {
        const uint32_t at = f->offset + pos / g * step + pos % g;
        if (at >= from && at < to) d[at - from] = s[i];
    }
}

bool romset_load_part(const romset_io_t *io, const romset_t *r, uint8_t *const *region, uint32_t from, uint32_t to_, void *work,
                      romset_progress_t progress, const char **error) {
    tinfl_decompressor *inf = work;
    uint8_t *dict = (uint8_t *)work + 11 * 1024, *in = dict + 32768;
    const uint32_t in_size = 16384;
    _Static_assert(sizeof(tinfl_decompressor) <= 11 * 1024, "ROMSET_WORK");
#define WANTED(f) (region[(f)->region] && file_end(f) > from && (f)->offset < to_)
    const rom_set_t *set = &machine.sets[r->set];
    uint32_t of = 0, done = 0;
    for (int k = 0; k < set->n_files; k++)
        if (r->f[k].have && WANTED(&set->files[k])) of += r->f[k].size;
    for (int k = 0; k < set->n_files; k++) {
        const rom_file_t *f = &set->files[k];
        if (!r->f[k].have || !WANTED(f)) continue;
        uint8_t *const to = region[f->region];
        *error = f->name;
        uint8_t h[30];
        if (!rd(io, r->f[k].at, h, sizeof h) || le32(h) != 0x04034b50) return false;
        uint32_t at = r->f[k].at + 30 + le16(h + 26) + le16(h + 28), left = r->f[k].csize;
        uint32_t pos = 0;
        mz_ulong crc = MZ_CRC32_INIT;
        if (r->f[k].method == 0) {
            while (left) {
                const uint32_t n = left < in_size ? left : in_size;
                if (!rd(io, at, in, n)) return false;
                crc = mz_crc32(crc, in, n);
                place(f, to, from, to_, pos, in, n);
                at += n, left -= n, pos += n, done += n;
                if (progress) progress(done, of, f->name);
            }
        } else if (r->f[k].method == 8) {
            tinfl_init(inf);
            uint32_t have = 0, used = 0, dpos = 0;
            tinfl_status st = TINFL_STATUS_NEEDS_MORE_INPUT;
            while (st > TINFL_STATUS_DONE) {
                if (used == have) {
                    have = left < in_size ? left : in_size, used = 0;
                    if (have && !rd(io, at, in, have)) return false;
                    at += have, left -= have;
                }
                size_t in_n = have - used, out_n = 32768 - dpos;
                st = tinfl_decompress(inf, in + used, &in_n, dict, dict + dpos, &out_n,
                                      left ? TINFL_FLAG_HAS_MORE_INPUT : 0);
                used += (uint32_t)in_n;
                if (out_n) {
                    if (pos + out_n > f->size) return false;
                    crc = mz_crc32(crc, dict + dpos, out_n);
                    place(f, to, from, to_, pos, dict + dpos, out_n);
                    pos += (uint32_t)out_n, done += (uint32_t)out_n;
                    dpos = (dpos + (uint32_t)out_n) & 32767;
                    if (progress) progress(done, of, f->name);
                }
                if (st < TINFL_STATUS_DONE) return false;
            }
        } else {
            return false;
        }
        if (pos != f->size || (uint32_t)crc != f->crc) return false;
    }
    *error = NULL;
    return true;
}

bool romset_load(const romset_io_t *io, const romset_t *r, uint8_t *const *region, void *work,
                 romset_progress_t progress, const char **error) {
    return romset_load_part(io, r, region, 0, ~0u, work, progress, error);
}
