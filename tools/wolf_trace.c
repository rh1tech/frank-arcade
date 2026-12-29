/*
 * frank-arcade — what a Wolf Unit or T-Unit game asks of a computer, for tools/host.c built with
 *   tools/host.sh GAME -DTMS_PROFILE -DADSP_PROFILE -DWOLF_STATS
 * Environment: TRACE=FILE, a line a frame; TRACE_FROM=FRAME, where the sums
 * printed at the end begin.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#if defined TMS_PROFILE && defined ADSP_PROFILE && defined WOLF_STATS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cores/tms34010/tms34010.h"
#include "machines/wolf/wolf.h"

extern uint64_t adsp_ops, tms_ops;
extern uint32_t adsp_pc_count[0x2000], tms_op_count[4096];
#ifdef SOUND_ADPCM          /* no DSP: its numbers are 0 */
uint64_t adsp_ops;
uint32_t adsp_pc_count[0x2000], adsp_pgm[0x1000], adsp_pgm_high[0x1000];
#endif

#define PG 10                                   /* 1 KB pages */
static uint32_t pc_n[1 << 16], code_pg[1024], ram_rd[512], ram_wr[512];
static uint8_t gfx_pg[GFX_SIZE >> 12];          /* 4 KB: seen */
static uint32_t gfx_frame[GFX_SIZE >> 12];
static uint32_t instr, gfx_new, gfx_used, ram_acc, frame_no, idle, loops;
static uint32_t hist[8][8192];                  /* a number's values, for percentiles */
static int n_f;
static wolf_stats_t sum;
static uint64_t dsp0, sum_dsp;

/* a loop that goes round with nothing written between is waiting */
static uint32_t wait_n[1 << 19], wait_c[1 << 19]; static uint8_t wait_len[1 << 19];
static uint32_t last_target, wrote, loop_len;
void tms_profile_pc(uint32_t pc) {
    static uint32_t prev;
    instr++;
    loop_len++;
    pc_n[(pc >> 4) & 0xffff ? ((pc & 0x7fffff) >> 7) & 0xffff : 0]++;
    code_pg[((pc & 0x7fffff) >> 3) >> PG]++;
    if (pc < prev && prev - pc < 0x400) {
        if (pc == last_target && !wrote && loop_len < 24) { idle += loop_len, loops++; if (frame_no > 2000) wait_n[(pc & 0x7fffff) >> 4] += loop_len, wait_len[(pc & 0x7fffff) >> 4] = (uint8_t)loop_len, wait_c[(pc & 0x7fffff) >> 4]++; }
        last_target = pc;
        wrote = 0;
        loop_len = 0;
    }
    prev = pc;
}
void trace_ram(uint32_t a, int write) {
    ram_acc++;
    (write ? ram_wr : ram_rd)[((a >> 3) & 0x7ffff) >> PG]++;
    if (write) wrote = 1;
}
void trace_gfx(uint32_t at, uint32_t n) {
    for (uint32_t p = at >> 12; p <= (at + n - 1) >> 12 && p < GFX_SIZE >> 12; p++) {
        if (!gfx_pg[p]) gfx_pg[p] = 1, gfx_new++;
        if (gfx_frame[p] != frame_no + 1) {
            gfx_frame[p] = frame_no + 1, gfx_used++;
            static FILE *q;   /* TRACE_PAGES=FILE: (frame, page) pairs, 32 bits each */
            if (!q && getenv("TRACE_PAGES")) q = fopen(getenv("TRACE_PAGES"), "wb");
            if (q) fwrite((uint32_t[2]){frame_no, p}, 4, 2, q);
        }
    }
}

static int up(const void *a, const void *b) { return *(const uint32_t *)a < *(const uint32_t *)b ? -1 : 1; }
static int down(const void *a, const void *b) { return *(const uint32_t *)a > *(const uint32_t *)b ? -1 : 1; }

void host_frame(int f, int of) {
    static FILE *o;
    static int from = -1;
    if (from < 0) {
        const char *p = getenv("TRACE");
        from = getenv("TRACE_FROM") ? atoi(getenv("TRACE_FROM")) : 0;
        if (p) o = fopen(p, "w"), fprintf(o, "frame instr idle blits pixels rows srcbytes dma_cyc vram_rd vram_wr gfx_rd ramacc gfx_pages gfx_new dsp dpystrt \n");
    }
    const uint32_t dsp = (uint32_t)(adsp_ops - dsp0);
    dsp0 = adsp_ops;
    const wolf_stats_t *w = &wolf_stats;
    if (o) fprintf(o, "%d %u %u %u %u %u %u %u %u %u %u %u %u %u %u %04x\n", f, instr, idle, w->blits, w->pixels, w->rows,
                   w->src_bytes, w->dma_cycles, w->vram_rd, w->vram_wr, w->gfx_rd, ram_acc, gfx_used, gfx_new, dsp, tms.io[REG_DPYSTRT]);
    if (f >= from) {
        const uint32_t v[8] = {instr, instr - idle, w->pixels, w->vram_rd + w->vram_wr, ram_acc, gfx_used * 4, dsp, w->blits};
        for (int i = 0; i < 8; i++) if (n_f < 8192) hist[i][n_f] = v[i];
        for (int i = 0; i < 16; i++) sum.mode[i] += w->mode[i];
        for (int i = 0; i < 8; i++) sum.bpp[i] += w->bpp[i];
        sum.scaled += w->scaled, sum.blits += w->blits, sum_dsp += dsp, n_f++;
    } else {
        memset(code_pg, 0, sizeof code_pg), memset(ram_rd, 0, sizeof ram_rd), memset(ram_wr, 0, sizeof ram_wr);
        memset(tms_op_count, 0, sizeof tms_op_count), memset(pc_n, 0, sizeof pc_n), memset(adsp_pc_count, 0, sizeof adsp_pc_count);
    }
    memset(&wolf_stats, 0, sizeof wolf_stats);
    instr = idle = gfx_new = gfx_used = ram_acc = loops = 0;
    frame_no++;
    if (f != of - 1) return;

    static const char *const nm[8] = {"instructions", "  without waiting", "pixels blitted", "CPU accesses to VRAM",
                                      "CPU accesses to RAM", "KB of graphics ROM", "DSP instructions", "blits"};
    printf("%-22s %10s %10s %10s %10s\n", "a frame", "median", "90%", "99%", "most");
    for (int i = 0; i < 8; i++) {
        const int n = n_f < 8192 ? n_f : 8192;
        qsort(hist[i], (size_t)n, 4, up);
        printf("%-22s %10u %10u %10u %10u\n", nm[i], hist[i][n / 2], hist[i][n * 9 / 10], hist[i][n * 99 / 100], hist[i][n - 1]);
    }
    printf("blits by mode:"); for (int i = 0; i < 16; i++) if (sum.mode[i]) printf(" %x:%u", i, sum.mode[i]);
    printf("; bpp:"); for (int i = 0; i < 8; i++) if (sum.bpp[i]) printf(" %d:%u", i ? i : 8, sum.bpp[i]);
    printf("; scaled %u of %u\n", sum.scaled, sum.blits);
    uint32_t g = 0; for (uint32_t i = 0; i < GFX_SIZE >> 12; i++) g += gfx_pg[i];
    printf("graphics ROM read so far: %u KB\n", g * 4);
    static uint32_t all[512];
    for (int k = 0; k < 2; k++) {
        const uint32_t *src = k ? all : code_pg; const int n = k ? 512 : 1024;
        if (k) for (int i = 0; i < 512; i++) all[i] = ram_rd[i] + ram_wr[i];
        uint32_t *s = malloc((size_t)n * 4); uint64_t t = 0, c = 0; memcpy(s, src, (size_t)n * 4); qsort(s, (size_t)n, 4, down);
        for (int i = 0; i < n; i++) t += s[i];
        printf("%s: hottest 1 KB pages hold:", k ? "main RAM" : "program");
        for (int i = 0; i < n && s[i]; i++) { c += s[i]; if (!(i + 1 & i) && i >= 3) printf(" %d KB %.1f%%", i + 1, 100.0 * (double)c / (double)t); }
        printf("\n"); free(s);
    }
    uint64_t t = 0; for (int i = 0; i < 4096; i++) t += tms_op_count[i];
    if (getenv("TRACE_OPS")) {   /* for tools/gen_tms_hot.py */
        FILE *q = fopen(getenv("TRACE_OPS"), "w");
        for (int i = 0; i < 4096; i++) if (tms_op_count[i]) fprintf(q, "%03x %u\n", i, tms_op_count[i]);
        fclose(q);
    }
    printf("opcodes:"); for (int k = 0; k < 40; k++) { int b = 0; for (int i = 1; i < 4096; i++) if (tms_op_count[i] > tms_op_count[b]) b = i;
        printf(" %03x:%.1f", b, 100.0 * tms_op_count[b] / (double)t); tms_op_count[b] = 0; }
    printf("\nhot code (128 bits each):"); for (int k = 0; k < 12; k++) { int b = 0; for (int i = 1; i < 65536; i++) if (pc_n[i] > pc_n[b]) b = i;
        printf(" %08x:%.1f", 0xff800000u + ((uint32_t)b << 7), 100.0 * pc_n[b] / (double)t); pc_n[b] = 0; }
    printf("\nDSP code (32 words each):"); uint32_t d[256] = {0}; for (int i = 0; i < 0x2000; i++) d[i >> 5] += adsp_pc_count[i];
    for (int k = 0; k < 16; k++) { int b = 0; for (int i = 1; i < 256; i++) if (d[i] > d[b]) b = i; printf(" %04x:%.1f", b << 5, 100.0 * d[b] / (double)(sum_dsp + 1)); d[b] = 0; }
    printf("\n");
    for (int i = 0; i < 1 << 19; i++) if (wait_n[i] > 5000) printf("wait loop %08x: %d instructions, %.1f rounds a frame, %.1f instructions\n", 0xff800000u + ((unsigned)i << 4), wait_len[i], (double)wait_c[i] / n_f, (double)wait_n[i] / n_f);
    printf("RAM pages (1 KB: reads, writes a frame):"); for (int i = 0; i < 512; i++) if (ram_rd[i] + ram_wr[i] > 60u * (unsigned)n_f) printf(" %x:%.0f,%.0f", i, (double)ram_rd[i] / n_f, (double)ram_wr[i] / n_f);
    printf("\ncode pages:"); for (int i = 0; i < 1024; i++) if (code_pg[i] > 60u * (unsigned)n_f) printf(" %x:%.0f", i, (double)code_pg[i] / n_f);
    printf("\n");
    if (getenv("TRACE_DSP")) {
        extern uint32_t adsp_pgm[0x1000], adsp_pgm_high[0x1000];
        FILE *q = fopen(getenv("TRACE_DSP"), "w");
        for (int i = 0; i < 0x2000; i++) if (adsp_pc_count[i]) fprintf(q, "%04x %06x %.1f\n", i, (i < 0x1000 ? adsp_pgm[i] : adsp_pgm_high[i - 0x1000]) & 0xffffff, (double)adsp_pc_count[i] / n_f);
        fclose(q);
    }
    if (o) fclose(o);
}
#endif
