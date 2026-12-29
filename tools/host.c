/*
 * frank-arcade — a machine on a computer, without a screen: its frames to
 * PPM files, its sound to a WAV, a hash of each frame, save states tried.
 *
 *   host ZIP [-n FRAMES] [-ppm DIR EVERY] [-wav FILE] [-hash FILE]
 *        [-light FILE] (each frame's mean brightness and share of near-white, 0..100)
 *        [-in SCRIPT] [-state FRAME] [-dip N=OPTION] [-nv FILE]   (kept memory: read)
 * SCRIPT: lines "FRAME PLAYER NAMES HOLD", NAMES of up,down,left,right,
 * start,coin,b1..b6,service joined by +: "120 1 coin 6".
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "app/romset.h"
#include "machines/machine.h"

static size_t file_read(void *u, uint32_t at, void *to, size_t n) {
    fseek(u, at, SEEK_SET);
    return fread(to, 1, n, u);
}

typedef struct { int at, p, hold; uint16_t bits; bool service; } press_t;
static press_t script[4096];
static int n_script;

static void script_read(const char *path) {
    FILE *f = fopen(path, "r");
    char names[128];
    press_t e;
    if (!f) exit((perror(path), 1));
    while (n_script < 4096 && fscanf(f, "%d %d %127s %d", &e.at, &e.p, names, &e.hold) == 4) {
        e.bits = 0, e.service = false;
        for (char *s = strtok(names, "+"); s; s = strtok(NULL, "+")) {
            static const char *const nm[] = {"up", "down", "left", "right", "start", "coin"};
            for (int i = 0; i < 6; i++)
                if (!strcmp(s, nm[i])) e.bits |= (uint16_t)(1 << i);
            if (s[0] == 'b') e.bits |= (uint16_t)IN_B(atoi(s + 1) - 1);
            if (!strcmp(s, "service")) e.service = true;
        }
        script[n_script++] = e;
    }
    fclose(f);
}

static void ppm(const char *path, const uint16_t *fb) {
    FILE *f = fopen(path, "wb");
    if (!f) exit((perror(path), 1));
    fprintf(f, "P6\n%d %d\n255\n", machine.w, machine.h);
    for (int i = 0; i < machine.w * machine.h; i++) {
        const unsigned v = fb[i], c[3] = {v & 31, v >> 5 & 31, v >> 10 & 31};
        if (machine.rgb444) {
            for (int k = 8; k >= 0; k -= 4) fputc((int)(v >> k & 15) * 17, f);
            continue;
        }
        for (int k = 0; k < 3; k++) fputc((int)(c[k] << 3 | c[k] >> 2), f);
    }
    fclose(f);
}

static void wav_head(FILE *f, uint32_t frames) {
    const uint32_t rate = machine.audio_rate, bytes = frames * 4;
    uint32_t h[11] = {0x46464952, bytes + 36, 0x45564157, 0x20746d66, 16, 2 << 16 | 1, rate, rate * 4,
                      16 << 16 | 4, 0x61746164, bytes};
    fwrite(h, 4, 11, f);
}

void machine_busy(void) {}
void machine_waiting(void) {}
static size_t alloc_left = ~(size_t)0;     /* -room BYTES: what a board has for the machine */
void *machine_alloc(size_t n) {
    if (n > alloc_left) return NULL;
    alloc_left -= n;
    return calloc(1, n);
}
static uint8_t lent[2 * 640 * 480];
uint8_t *machine_lent(uint32_t *bytes) { *bytes = sizeof lent; return lent; }
uint32_t machine_us(void) { return 0; }
#ifndef HOST_FLASH
#define HOST_FLASH 0xf20000
#endif
static uint8_t host_flash[HOST_FLASH];
const uint8_t *machine_flash(uint32_t *room) { *room = sizeof host_flash; return host_flash; }
bool machine_flash_write(uint32_t at, const uint8_t *s) {
    if (at + 4096 > sizeof host_flash) return false;
    memcpy(host_flash + at, s, 4096);
    return true;
}

/* the machine's own store (machine_store_t), kept between runs in FILE */
static bool store_in(const romset_io_t *io, const romset_t *rs, void *work, const char *path) {
    const machine_store_t *s = machine.store;
    FILE *f = path ? fopen(path, "rb") : NULL;
    if (f) (void)!fread(host_flash, 1, sizeof host_flash, f), fclose(f);
    uint8_t *w = malloc(s->window), *region[16] = {0};
    region[s->region] = w;
    if (s->have(rs->set)) goto rest;
    for (uint32_t at = 0, n = machine.regions[s->region].size; at < n; at += s->window) {
        const char *why = NULL;
        memset(w, 0, s->window);
        if (!romset_load_part(io, rs, region, at, at + s->window, work, NULL, &why) || !s->put(rs->set, at, w, s->window, &why))
            return fprintf(stderr, "host: store: %s\n", why), false;
    }
    if (path && (f = fopen(path, "wb"))) fwrite(host_flash, 1, sizeof host_flash, f), fclose(f);
rest:
    for (uint32_t at = s->rest ? s->rest(rs->set) : ~0u, n = machine.regions[s->region].size; at < n; at += s->window) {
        const char *why = NULL;
        const uint32_t k = n - at < s->window ? n - at : s->window;
        if (!romset_load_part(io, rs, region, at, at + k, work, NULL, &why) || !s->put_rest(rs->set, at, w, k, &why))
            return fprintf(stderr, "host: the rest: %s\n", why), false;
    }
    free(w);
    return s->have(rs->set);
}
#ifdef WOLF_CHECK
uint16_t wolf_check[400 * 254];
#endif
__attribute__((weak)) void host_frame(int f, int of) { (void)f, (void)of; }   /* a machine's own tool looks at each frame */

static int bad_frames;
/* core 1's part, the beam out of its way */
static void draw_all(void) {
#ifndef WOLF_LATE   /* (the driver does it itself, late) */
    static uint32_t beam;
    if (!machine.work) return;
    while (machine.work(beam)) beam = beam / machine.h * machine.h + machine.h;
#endif
}

int main(int argc, char **argv) {
    int idle = 0;              /* pieces of machine.idle() before a frame; 0: now some, now none */
    const char *zip = NULL, *dir = NULL, *wav = NULL, *hash = NULL, *nv = NULL, *store = NULL, *light = NULL;
    int n = 600, every = 60, from = -1, state_at = -1, pause_every = 0;
    uint8_t dip[16];
    for (int i = 0; i < machine.n_dips; i++) dip[i] = machine.dips[i].def;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (!strcmp(a, "-n")) n = atoi(argv[++i]);
        else if (!strcmp(a, "-ppm")) dir = argv[++i], every = atoi(argv[++i]);
        else if (!strcmp(a, "-at")) from = atoi(argv[++i]);     /* 8 frames from there on of each EVERY */
        else if (!strcmp(a, "-wav")) wav = argv[++i];
        else if (!strcmp(a, "-hash")) hash = argv[++i];
        else if (!strcmp(a, "-light")) light = argv[++i];
        else if (!strcmp(a, "-nv")) nv = argv[++i];
        else if (!strcmp(a, "-room")) alloc_left = strtoul(argv[++i], NULL, 0);
        else if (!strcmp(a, "-idle")) idle = atoi(argv[++i]);
        else if (!strcmp(a, "-store")) store = argv[++i];
        else if (!strcmp(a, "-in")) script_read(argv[++i]);
        else if (!strcmp(a, "-pause")) pause_every = atoi(argv[++i]);
        else if (!strcmp(a, "-state")) state_at = atoi(argv[++i]);
        else if (!strcmp(a, "-dip")) { int k, v; if (sscanf(argv[++i], "%d=%d", &k, &v) == 2 && k < machine.n_dips) dip[k] = (uint8_t)v; }
        else zip = a;
    }
    FILE *z = zip ? fopen(zip, "rb") : NULL;
    if (!z) return fprintf(stderr, "host: no zip\n"), 1;
    fseek(z, 0, SEEK_END);
    const romset_io_t io = {file_read, z, (uint32_t)ftell(z)};
    static romset_t rs;
    if (!romset_scan(&io, &rs) || rs.set < 0) return fprintf(stderr, "host: %s: not one of this machine's sets\n", zip), 1;
    printf("set %s (%s), %d files missing%s%s\n", machine.sets[rs.set].name, machine.sets[rs.set].note, rs.missing,
           rs.missing ? ", first " : "", rs.missing ? rs.missing_name : "");
    if (rs.missing) return 1;
    uint8_t *region[16] = {0};
    for (int i = 0; i < machine.n_regions; i++) 
        if (!machine.store || machine.store->region != i) region[i] = calloc(1, machine.regions[i].size);
    const char *err = NULL;
    void *work = malloc(ROMSET_WORK);
    if (!romset_load(&io, &rs, region, work, NULL, &err)) return fprintf(stderr, "host: %s: bad\n", err), 1;
    char part[1024];   /* qsound.zip beside it */
    snprintf(part, sizeof part, "%s", zip);
    char *sl = strrchr(part, '/');
    snprintf(sl ? sl + 1 : part, 64, "qsound.zip");
    FILE *q = fopen(part, "rb");
    if (q) {
        fseek(q, 0, SEEK_END);
        const romset_io_t qo = {file_read, q, (uint32_t)ftell(q)};
        static romset_t qs;
        if (romset_scan(&qo, &qs) && qs.set >= 0 && qs.part) printf("qsound.zip: %s\n", romset_load(&qo, &qs, region, work, NULL, &err) ? "used" : err);
        fclose(q);
    }
    if (machine.store && !store_in(&io, &rs, work, store)) return 1;
    if (!machine.init(rs.set, region)) return fprintf(stderr, "host: init: %s\n", machine_error ? machine_error : "?"), 1;
    if (machine.set_dips) machine.set_dips(dip);
    if (nv && machine.nvram) {
        FILE *f = fopen(nv, "rb");
        if (!f || fread(machine.nvram, 1, machine.nvram_size, f) != machine.nvram_size) return perror(nv), 1;
        fclose(f);
    }
    machine.reset();

    FILE *w = wav ? fopen(wav, "wb") : NULL, *hf = hash ? fopen(hash, "w") : NULL, *lf = light ? fopen(light, "w") : NULL;
    if (w) wav_head(w, 0);
    uint32_t samples = 0;
    static int16_t lr[2 * 4096];
    static uint16_t fb_own[1024 * 512], *fb;
    fb = machine.work ? (uint16_t *)machine_fast : fb_own;
    uint8_t *st = malloc(8u << 20);
    size_t st_n = 0;
    uint64_t st_hash = 0;
    double t_emu = 0, t_draw = 0, t_snd = 0;
#define NOW() ((double)clock() / CLOCKS_PER_SEC)
    for (int f = 0; f < n; f++) {
        machine_in_t in = {0};
        for (int k = 0; k < n_script; k++)
            if (f >= script[k].at && f < script[k].at + script[k].hold) {
                in.p[script[k].p - 1] |= script[k].bits;
                in.service |= script[k].service;
            }
        double t0 = NOW();
        if (f % 3 || idle) for (int k = idle ? idle : f % 7; k && machine.idle && machine.idle(); k--) {}   /* (now and then some of what can wait) */
        machine.frame(&in, true);
        double t1 = NOW();
        machine.draw(fb), draw_all();
        double t2 = NOW();
        machine.audio_begin();
        uint64_t h = 1469598103934665603ull;
        for (int k; (k = machine.audio(lr, 4096)) > 0; samples += (uint32_t)k) {
            if (w) fwrite(lr, 4, (size_t)k, w);
            for (int i = 0; i < 2 * k; i++) h = (h ^ (uint16_t)lr[i]) * 1099511628211ull;
        }
        double t3 = NOW();
#ifdef WOLF_CHECK
        int bad = 0, x0 = 0, y0 = 0;
        for (int i = machine.w * machine.h - 1; i >= 0; i--) if ((fb[i] ^ wolf_check[i]) & 0x7fff) bad++, x0 = i % machine.w, y0 = i / machine.w;
        if (bad) { static int told; if (told++ < 20) printf("frame %d: %d pixels are not the video RAM's, the first at %d, %d\n", f, bad, x0, y0); bad_frames++; }
#endif
        t_emu += t1 - t0, t_draw += t2 - t1, t_snd += t3 - t2;
        for (int i = 0; i < machine.w * machine.h; i++) h = (h ^ (fb[i] & 0x7fff)) * 1099511628211ull;
        if (hf) fprintf(hf, "%d %016llx\n", f, (unsigned long long)h);
        if (dir && (from >= 0 ? (f + every - from) % every < 8 : f % every <= 1 || f % every == every - 1)) {   /* and the next: MAME's palette is a frame ahead of its pixels */
            char p[512];
            snprintf(p, sizeof p, "%s/%06d.ppm", dir, f);
            ppm(p, fb);
        }
        if (lf) {
            const int px = machine.w * machine.h;
            int sum = 0, white = 0;
            for (int i = 0; i < px; i++) {
                const int r = fb[i] & 31, g = fb[i] >> 5 & 31, b = fb[i] >> 10 & 31;
                sum += r + g + b, white += r > 23 && g > 23 && b > 23;
            }
            fprintf(lf, "%d %d %d\n", f, (int)(100ll * sum / (93ll * px)), 100 * white / px);
        }
        host_frame(f, n);
        if (pause_every && machine.pause && f % pause_every == pause_every - 1) {   /* the menu, and back */
            machine_block_t b[16];
            uint32_t magic;
            machine.pause(b, &magic);
            memset(machine_fast, 0x5a, MACHINE_FAST);
            memset(lent, 0x55, sizeof lent);
            machine.wake(f % (2 * pause_every) == pause_every - 1);
        }
        /* a state saved here, 120 frames on it is loaded and they are run again: the same? */
        if (f == state_at) st_n = machine.save(st, 8u << 20), printf("state: %zu bytes\n", st_n);
        if (st_n && f > state_at && f <= state_at + 120) st_hash = st_hash * 31 + h;
        if (st_n && f == state_at + 120) {
            if (!machine.load(st, st_n)) return fprintf(stderr, "state: not loaded\n"), 1;
            uint64_t again = 0;
            for (int g = state_at + 1; g <= state_at + 120; g++) {
                machine_in_t in2 = {0};
                for (int k = 0; k < n_script; k++)
                    if (g >= script[k].at && g < script[k].at + script[k].hold) in2.p[script[k].p - 1] |= script[k].bits;
                machine.frame(&in2, true);
                machine.draw(fb), draw_all();
                machine.audio_begin();
                uint64_t h2 = 1469598103934665603ull;
                for (int k; (k = machine.audio(lr, 4096)) > 0;)
                    for (int i = 0; i < 2 * k; i++) h2 = (h2 ^ (uint16_t)lr[i]) * 1099511628211ull;
                for (int i = 0; i < machine.w * machine.h; i++) h2 = (h2 ^ (fb[i] & 0x7fff)) * 1099511628211ull;
                again = again * 31 + h2;
            }
            printf("state: %s\n", again == st_hash ? "the same after loading" : "DIFFERENT after loading");
        }
    }
    if (bad_frames) printf("%d FRAMES DIFFER\n", bad_frames);
    printf("%d frames: cpu %.3f ms, draw %.3f ms, sound %.3f ms a frame\n", n, 1000 * t_emu / n, 1000 * t_draw / n,
           1000 * t_snd / n);
    if (machine.stat) machine.stat((uint32_t)n);
    if (w) rewind(w), wav_head(w, samples), fclose(w);
    if (hf) fclose(hf);
    if (lf) fclose(lf);
    return 0;
}
