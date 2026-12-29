/*
 * frank-arcade — the Wolf Unit and the T-Unit: memory map, inputs, security chip, screen,
 * the frame. After MAME's midwunit and midtunit (see wolf.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "wolf.h"

#include <stdio.h>
#include <string.h>

#include "cores/tms34010/tms34010.h"
#include "draw.h"
#include "sound.h"
#include "store.h"

#define HOT ARC_HOT("wolf")

#define RAM_BYTES (TMS_RAM_BITS / 8)
#ifdef TUNIT
#define CMOS_WORDS 0x2000
#define VBANK 0x20                   /* the control register's: the CPU sees the video RAM's pixels, not their palettes */
#define PPC 2                        /* pixels to a clock of the CPU's video counters */
#else
#define CMOS_WORDS 0x6000
#define VBANK 0x800
#define PPC 1
#endif

static uint8_t ram[RAM_BYTES + 8] ARC_COLD_BSS __attribute__((aligned(32)));      /* 512 KB */
uint16_t vram[VRAM_WORDS + 1024] ARC_COLD_BSS __attribute__((aligned(32)));         /* 512 KB */
uint16_t pal[32768] ARC_COLD_BSS;
static uint16_t cmos[CMOS_WORDS] ARC_COLD_BSS;
static uint16_t shiftreg[1024] ARC_COLD_BSS;
static bool row_uniform;             /* the row register: one value all along */
static view_t view;                  /* where this frame's picture is */
#ifdef WOLF_CHECK
/* draw.c against MAME's way: a video RAM everything is drawn into, shown line by line */
static uint16_t screen[WOLF_W * WOLF_H], whole[VRAM_WORDS + 1024];
#define CHECK(x) x
#else
#define CHECK(x)
#endif

#ifdef WOLF_STATS
wolf_stats_t wolf_stats;
#endif

static struct {
    uint16_t dma[DMA_REGS];
    uint16_t control, io[8], in[4];
    uint8_t cmos_write, dma_busy;
#ifdef TUNIT
    uint16_t prot;
    uint16_t queue[5];               /* what NBA Jam's protection says next */
    uint8_t prot_i, busy;
#else
    uint8_t pic_buf, pic_i, pic_status;
#endif
    int32_t next_vcount;             /* the beam's line at which the CPU's scan timer fires */
    int32_t line;
    int64_t now, cpu, dma_end;       /* sixteenths of a CPU cycle: the time wanted, the CPU's own */
} W;
static uint16_t dsw;

/* where the time goes: `bench` on the console (bench.c) */
#ifdef WOLF_BENCH
#include "bench.h"
#else
#define BENCH_IN(part) ((void)0)
#define BENCH_OUT() ((void)0)
#define BENCH_FRAME() ((void)0)
#endif
static int cut;                      /* cycles taken off the CPU's slice */

#ifndef TUNIT
/* ---- the security chip: the serial number, as MAME's simulation gives it ---- */

static uint8_t pic_data[16];

static void pic_init(void) {
    const unsigned year = 1994, month = 12, day = 11;
    uint32_t sn = 123456u + 528u * 1000000u, t;
    uint8_t d[9], *p = pic_data;
    for (int i = 8; i >= 0; i--) d[i] = (uint8_t)(sn % 10), sn /= 10;
    p[12] = 0x12, p[13] = 0x34;
    t = 0x174 * (year - 1980) + 0x1f * (month - 1) + day;
    p[10] = (uint8_t)(t >> 8), p[11] = (uint8_t)t;
    t = d[4] + d[7] * 10u + d[1] * 100u;
    t = (t + 5u * p[13]) * 0x1bcd + 0x1f3f0;
    p[7] = (uint8_t)t, p[8] = (uint8_t)(t >> 8), p[9] = (uint8_t)(t >> 16);
    t = d[6] + d[8] * 10u + d[0] * 100u + d[2] * 10000u;
    t = (t + 2u * p[13] + p[12]) * 0x107f + 0x71e259;
    p[3] = (uint8_t)t, p[4] = (uint8_t)(t >> 8), p[5] = (uint8_t)(t >> 16), p[6] = (uint8_t)(t >> 24);
    t = d[5] * 10u + d[3] * 100u;
    t = (t + p[12]) * 0x245 + 0x3d74;
    p[0] = (uint8_t)t, p[1] = (uint8_t)(t >> 8), p[2] = (uint8_t)(t >> 16);
}

static void pic_write(uint32_t v) {
    W.pic_status = (v >> 4) & 1;
    if (!W.pic_status) W.pic_buf = v & 15 ? v & 15 : pic_data[W.pic_i++ & 15];
}
#endif

/* ---- the DMA chip ---- */

/* n bytes of the graphics, on core 0; those that cross into another page: a copy, until the next call */
const uint8_t *HOT wolf_gfx(uint32_t at, uint32_t n) {
    static uint8_t two[1200] ARC_COLD_BSS __attribute__((aligned(4)));
#ifdef WOLF_STATS
    void trace_gfx(uint32_t, uint32_t);
    trace_gfx(at, n);
#endif
    if (at + n + 4 > GFX_SIZE) at = 0;
    const uint32_t o = at & (PG_SIZE - 1);
    const uint8_t *p = store_page(at >> PG_SHIFT) + o;
    n += 3;
    if (o + n <= PG_SIZE) return p;
    memcpy(two, p, PG_SIZE - o);
    memcpy(two + (PG_SIZE - o), store_page((at >> PG_SHIFT) + 1), n - (PG_SIZE - o));
    return two;
}

static void HOT dma_write(uint32_t r, uint32_t v) {
    if ((r == 12 || r == 13) && !(W.dma[DMA_CONFIG] & 0x20)) r += 4;
    W.dma[r] = (uint16_t)v;
    if (r != DMA_COMMAND) return;
    tms_irq(0, false);
    if (!(v & 0x8000)) return;
    const uint16_t *d = W.dma;
    wolf_blit_t b = {
        .command = (uint16_t)v, .palette = d[DMA_PALETTE] & 0x7f00, .color = d[DMA_COLOR] & 0xff,
        .xpos = d[DMA_XSTART] & 0x3ff, .ypos = d[DMA_YSTART] & 0x1ff,
        .width = d[DMA_WIDTH] & 0x3ff, .height = d[DMA_HEIGHT] & 0x3ff,
        .topclip = d[DMA_TOPCLIP] & 0x1ff, .botclip = d[DMA_BOTCLIP] & 0x1ff,
        .leftclip = d[DMA_LEFTCLIP] & 0x3ff, .rightclip = d[DMA_RIGHTCLIP] & 0x3ff,
        .xstep = d[DMA_SCALE_X] ? d[DMA_SCALE_X] : 0x100, .ystep = d[DMA_SCALE_Y] ? d[DMA_SCALE_Y] : 0x100,
        .startskip = v & 0x40 ? d[DMA_LRSKIP] & 0xff : 0, .endskip = v & 0x40 ? d[DMA_LRSKIP] >> 8 : d[DMA_LRSKIP],
    };
    uint32_t o = d[DMA_OFFSETLO] | (uint32_t)d[DMA_OFFSETHI] << 16, pixels = 0;
    if ((v & 15) == 12) o = 0;
#ifdef GFX_SMALL                     /* the board without the third bank's ROMs: they are seen from 2000000 on as well */
    if (o >= 0x02000000u) o -= 0x02000000u;
#endif
    if (o >= 0xf8000000u) o -= 0xf8000000u;
    if (o < 0x10000000u) {
        b.offset = o;
        BENCH_IN(B_BLIT);
        draw_blit(&b);
        CHECK(wolf_blit(&b, whole);)
        BENCH_OUT();
        pixels = b.xstep == 0x100 && b.ystep == 0x100
                     ? (uint32_t)b.width * (uint32_t)b.height
                     : ((uint32_t)b.width << 8) / b.xstep * (((uint32_t)b.height << 8) / b.ystep);
    }
    STAT(dma_cycles += pixels * 41 / 160);
    /* 41 ns a pixel, then the interrupt: the CPU's slice ends there */
    W.dma_busy = 1;
    W.dma_end = W.cpu - (int64_t)(tms.icount + cut) * 16 + (int64_t)pixels * 41 / 10;
    const int left = (int)((W.dma_end - (W.cpu - (int64_t)(tms.icount + cut) * 16) + 15) / 16);
    if (tms.icount > left) cut += tms.icount - left, tms.icount = left;
}

/* ---- the CPU's memory ---- */

#ifndef TUNIT
static uint32_t io_read(uint32_t r) {
    if (r < 4) return W.in[r];
    if (r == 4) return (uint32_t)W.pic_status << 12 | dcs_control();
    return 0xffff;
}

static void io_write(uint32_t r, uint32_t v) {
    if (r == 1) {
        dcs_reset_line(v & 0x10);
        if (v & 0x20) W.pic_i = W.pic_status = W.pic_buf = 0;
    }
    W.io[r] = (uint16_t)v;
}
#endif

/* the CPU's time, in sixteenths of a cycle, for the sound board */
static int64_t cpu_now(void) { return W.cpu - (int64_t)(tms.icount + cut) * 16; }

static void HOT sound_sync(int64_t t) {
    BENCH_IN(B_DSP);
    SND(sync)(t);
    BENCH_OUT();
}

#ifndef SOUND_ADPCM
static uint32_t sound_in(void) {
    bool empty;
    BENCH_IN(B_DSP);
    const uint32_t v = dcs_read(cpu_now(), &empty) & 0xff;
    BENCH_OUT();
    if (empty) tms.icount -= 4444;   /* it waits for the sound board: let that catch up */
    return v;
}
#endif

#ifdef PROT_MK
/* the protection chip counts through these from the one it is told */
static const uint8_t mk_prot[] = {
    0x13, 0x27, 0x0f, 0x1f, 0x3e, 0x3d, 0x3b, 0x37, 0x2e, 0x1c, 0x38, 0x31, 0x22, 0x05, 0x0a, 0x15, 0x2b, 0x16, 0x2d, 0x1a,
    0x34, 0x28, 0x10, 0x21, 0x03, 0x06, 0x0c, 0x19, 0x32, 0x24, 0x09, 0x13, 0x27, 0x0f, 0x1f, 0x3e, 0x3d, 0x3b, 0x37, 0x2e,
    0x1c, 0x38, 0x31, 0x22, 0x05, 0x0a, 0x15, 0x2b, 0x16, 0x2d, 0x1a, 0x34, 0x28, 0x10, 0x21, 0x03, 0xff};
static uint32_t mk_prot_read(void) {
    if (W.prot_i >= sizeof mk_prot) W.prot_i = 0;
    return (uint32_t)mk_prot[W.prot_i++] << 9;
}
static void mk_prot_write(uint32_t v) {
    W.prot_i = 0;
    for (unsigned i = 0; i < sizeof mk_prot; i++) if (mk_prot[i] == (v >> 9 & 0x3f)) { W.prot_i = (uint8_t)i; break; }
}
#endif
#ifdef PROT_NBAJAM
static const uint32_t nbajam_prot[64] = {
    0x21283b3b, 0x2439383b, 0x31283b3b, 0x302b3938, 0x31283b3b, 0x302b3938, 0x232f2f2f, 0x26383b3b,
    0x21283b3b, 0x2439383b, 0x312a1224, 0x302b1120, 0x312a1224, 0x302b1120, 0x232d283b, 0x26383b3b,
    0x2b3b3b3b, 0x2e2e2e2e, 0x39383b1b, 0x383b3b1b, 0x3b3b3b1b, 0x3a3a3a1a, 0x2b3b3b3b, 0x2e2e2e2e,
    0x2b39383b, 0x2e2e2e2e, 0x393a1a18, 0x383b1b1b, 0x3b3b1b1b, 0x3a3a1a18, 0x2b39383b, 0x2e2e2e2e,
    0x01202b3b, 0x0431283b, 0x11202b3b, 0x1021283b, 0x11202b3b, 0x1021283b, 0x03273b3b, 0x06302b39,
    0x09302b39, 0x0c232f2f, 0x19322e06, 0x18312a12, 0x19322e06, 0x18312a12, 0x0b31283b, 0x0e26383b,
    0x03273b3b, 0x06302b39, 0x11202b3b, 0x1021283b, 0x13273938, 0x12243938, 0x03273b3b, 0x06302b39,
    0x0b31283b, 0x0e26383b, 0x19322e06, 0x18312a12, 0x1b332f05, 0x1a302b11, 0x0b31283b, 0x0e26383b,
};
#endif

static void HOT pal_write(uint32_t i, uint32_t v) {
    pal[i] = (uint16_t)v;
    draw_palette(i);
}

uint32_t HOT tms_bus_read(uint32_t a) {
    if (a < 0x00400000u) {
        const uint32_t w = (a >> 4) * 2;
        const uint16_t *v = vram + w;
        STAT(vram_rd++);
        if (w >= VRAM_WORDS) return 0;
        draw_peek(w, true);
        if (W.control & VBANK) return (v[0] & 0xffu) | (uint32_t)(v[1] & 0xff) << 8;
        return v[0] >> 8 | (v[1] & 0xff00u);
    }
#ifdef TUNIT
    if (a >= 0x02000000u && a < 0x08000000u) {
        const uint32_t o = (a - 0x02000000u) >> 3;
        const uint8_t *p = wolf_gfx((o & 0x3fffff) + (o & 0x400000 ? 0x400000u : GFX_SIZE > 0x800000u && W.control & 0x80 ? 0x800000u : 0), 2);
#else
    if (a >= 0x02000000u && a < 0x07000000u) {
        const uint8_t *p = wolf_gfx(((a - 0x02000000u) >> 3) + 0x800000u * ((W.control >> 8) & 3), 2);
#endif
        STAT(gfx_rd++);
        return p[0] | (uint32_t)p[1] << 8;
    }
#ifdef TUNIT
    if (a - 0x1f800000u < 0x800000u) return tms.rom[(a & 0x7fffff) >> 3] | (uint32_t)tms.rom[((a & 0x7fffff) >> 3) + 1] << 8;
    switch (a >> 19) {
    case 0x01400000u >> 19: return a < 0x01420000u ? cmos[(a - 0x01400000u) >> 4] : 0xffff;
    case 0x01600000u >> 19: return a < 0x01600040u ? W.in[(a >> 4) & 3] : 0xffff;
    case 0x01800000u >> 19: return pal[(a >> 4) & 0x7fff];
    case 0x01a80000u >> 19: return W.dma[(a >> 4) & 15 ? (a >> 4) & 15 : 1];
    case 0x01d00000u >> 19:
#ifdef SOUND_ADPCM                   /* busy, for so many looks after a write: as MAME has it */
        if (a < 0x01d00020u) return W.busy ? W.busy--, 0 : 0xffff;
#else
        if (a < 0x01d00020u) {
            sound_sync(cpu_now());
            return dcs_control() >> 4;
        }
        if ((a & ~31u) == 0x01d01020u) return sound_in();
#endif
        break;
    }
#ifdef PROT_MK
    if (a - 0x01b00000u < 0x70000u) return mk_prot_read();
#endif
#ifdef PROT_NBAJAM
    if (a - 0x01b14020u < 0x11020u) return W.queue[W.prot_i < 4 ? W.prot_i++ : 4];
#endif
#ifdef MK2
    switch (a & ~15u) {
    case 0x01a190e0u: case 0x01a190f0u: case 0x01a3d0c0u: case 0x01a3d0d0u: case 0x01a3d0e0u: case 0x01a3d0f0u: return W.prot;
    case 0x01a191c0u: case 0x01a191d0u: return W.prot >> 1;
    case 0x01d9d1e0u: case 0x01d9d1f0u: case 0x01def920u: case 0x01def930u: return 2;
    }
#endif
#else
    switch (a >> 19) {
    case 0x01400000u >> 19: return a < 0x01460000u ? cmos[(a - 0x01400000u) >> 4] : 0xffff;
    case 0x01600000u >> 19: W.pic_status = 1; return W.pic_buf;
    case 0x01680000u >> 19: return sound_in();
    case 0x01800000u >> 19: sound_sync(cpu_now()); return io_read((a >> 4) & 7);
    case 0x01880000u >> 19: return pal[(a >> 4) & 0x7fff];
    case 0x01a00000u >> 19: case 0x01a80000u >> 19: return W.dma[(a >> 4) & 15 ? (a >> 4) & 15 : 1];
    case 0x01b00000u >> 19: return W.control;
    }
#endif
    return 0xffff;
}

void HOT tms_bus_write(uint32_t a, uint32_t v) {
    if (a < 0x00400000u) {
        const uint32_t w = (a >> 4) * 2;
        uint16_t *d = vram + w;
        STAT(vram_wr++);
        if (w >= VRAM_WORDS) return;
        if ((w == draw_fill_next || !(w & 0x1ffff)) && W.control & VBANK) {
            const uint32_t px = (v & 0xff) | (W.dma[DMA_PALETTE] & 0xffu) << 8;
            CHECK(whole[w] = whole[w + 1] = (uint16_t)px;)
            if (px == (v >> 8 | (W.dma[DMA_PALETTE] & 0xff00u)) && draw_fill(w, 2, (uint16_t)px)) return;
        }
        const bool logged = draw_peek(w, !(W.control & VBANK));
        if (W.control & VBANK) {
            d[0] = (uint16_t)((v & 0xff) | (W.dma[DMA_PALETTE] & 0xffu) << 8);
            d[1] = (uint16_t)(v >> 8 | (W.dma[DMA_PALETTE] & 0xff00u));
        } else {
            d[0] = (uint16_t)((d[0] & 0xff) | (v & 0xff) << 8);
            d[1] = (uint16_t)((d[1] & 0xff) | (v & 0xff00));
        }
        CHECK(whole[w] = vram[w]; whole[w + 1] = vram[w + 1];)
        if (logged) draw_poke(w);
        return;
    }
#ifdef TUNIT
    switch (a >> 19) {
    case 0x01400000u >> 19: if (a < 0x01420000u) cmos[(a - 0x01400000u) >> 4] = (uint16_t)v; break;
    case 0x01800000u >> 19: pal_write((a >> 4) & 0x7fff, v); break;
    case 0x01a80000u >> 19: dma_write((a >> 4) & 15, v); break;
    case 0x01d00000u >> 19:
        if ((a & ~15u) == 0x01d01030u) {
            BENCH_IN(B_DSP);
            SND(sync)(cpu_now());
            SND(reset_line)(!(v & 0x100));
            SND(write)(cpu_now(), v & 0xff);
#ifdef SOUND_ADPCM
            W.busy = 128;
#endif
            BENCH_OUT();
        }
        break;
#ifdef PROT_MK
    case 0x01b00000u >> 19: if (a < 0x01b70000u) mk_prot_write(v); break;
#endif
#ifdef PROT_NBAJAM
    case 0x01b00000u >> 19:
        if (a - 0x01b14020u < 0x11020u) {
            const uint32_t p = nbajam_prot[((a - 0x01b14020u) >> 10) & 0x3f];     /* (its 128 are 64 twice) */
            W.queue[0] = (uint16_t)v;
            for (int i = 0; i < 4; i++) W.queue[1 + i] = (uint16_t)((p >> (24 - 8 * i) & 0xff) << 9);
            W.prot_i = 0;
        } else if (a < 0x01b00020u) W.control = (uint16_t)v;
        break;
#endif
#ifndef TUNIT_CONTROL_1F
    case 0x01b00000u >> 19:
#endif
    case 0x01f00000u >> 19: if ((a & 0x7ffffu) < 0x20) W.control = (uint16_t)v; break;
#ifdef MK2
    case 0x00f20c60u >> 19: if ((a & ~31u) == 0x00f20c60u || (a & ~31u) == 0x00f42820u) W.prot = (uint16_t)v; break;
#endif
    }
#else
    switch (a >> 19) {
    case 0x01400000u >> 19:
        if (a < 0x01460000u && W.cmos_write) cmos[(a - 0x01400000u) >> 4] = (uint16_t)v, W.cmos_write = 0;
        break;
    case 0x01480000u >> 19: W.cmos_write = 1; break;
    case 0x01600000u >> 19: if (!(a & 0x10)) pic_write(v); break;
    case 0x01680000u >> 19: if (!(a & 0x10)) { BENCH_IN(B_DSP); dcs_write(cpu_now(), v & 0xff); BENCH_OUT(); } break;
    case 0x01800000u >> 19: sound_sync(cpu_now()); io_write((a >> 4) & 7, v); break;
    case 0x01880000u >> 19: {
        pal_write((a >> 4) & 0x7fff, v);
        break;
    }
    case 0x01a00000u >> 19: case 0x01a80000u >> 19: dma_write((a >> 4) & 15, v); break;
    case 0x01b00000u >> 19: W.control = (uint16_t)v; break;
    }
#endif
}

/* v written n times from a on, each `bits` further; false: not the video RAM */
bool HOT tms_bus_fill(uint32_t a, uint32_t v, uint32_t n, uint32_t bits) {
    const uint32_t end = a + n * bits;
    if (a >= 0x00400000u || end > 0x00400000u || (end >> 4) * 2 > VRAM_WORDS) return false;
    uint32_t keep = 0, px[2];
    for (int i = 0; i < 2; i++) {
        const uint32_t w = bits == 32 && i ? v >> 16 : v & 0xffff;
        if (W.control & VBANK) px[i] = (w & 0xff) | (W.dma[DMA_PALETTE] & 0xffu) << 8 | (w >> 8) << 16 | (W.dma[DMA_PALETTE] & 0xff00u) << 16;
        else px[i] = (w & 0xff) << 8 | (w & 0xff00) << 16, keep = 0x00ff00ff;
    }
    uint32_t *d = (uint32_t *)(void *)vram + (a >> 4);
    uint32_t row = ~0u, i = 0;
    const uint32_t words = n * bits / 16;
    const bool even = !keep && px[0] == px[1] && px[0] >> 16 == (px[0] & 0xffff);
    for (bool ask = even; i < words; i++, d++) {
        const uint32_t w = (uint32_t)(d - (uint32_t *)(void *)vram), r = w >> 8;
        if (ask || (even && !(w & 0xffff))) {   /* at the start, and at a page's */
            const uint32_t k = draw_fill(w * 2, (words - i) * 2, (uint16_t)px[0]) / 2;
            CHECK(for (uint32_t j = 0; j < k * 2; j++) whole[w * 2 + j] = (uint16_t)px[0];)
            ask = false;
            if (k) {
                i += k - 1, d += k - 1;
                continue;
            }
        }
        if (r != row) draw_touch(row = r);
        *d = (*d & keep) | px[i & 1];
        CHECK(whole[w * 2] = vram[w * 2]; whole[w * 2 + 1] = vram[w * 2 + 1];)
    }
    return true;
}

/* rows to and from the CPU's register: how the game clears a page */
void tms_to_shiftreg(uint32_t a) {
    const uint32_t row = a >> 12 & 0x1fe;
    draw_row_out(row);
    memcpy(shiftreg, vram + row * 512, sizeof shiftreg);
    row_uniform = !memcmp(shiftreg, shiftreg + 1, sizeof shiftreg - 2);
}
void HOT tms_from_shiftreg(uint32_t a) {
    BENCH_IN(B_CLEAR);
    draw_row_in(a >> 12 & 0x1fe, shiftreg, row_uniform);
    CHECK(memcpy(whole + (a >> 12 & 0x1fe) * 512, shiftreg, sizeof shiftreg);)
    BENCH_OUT();
}

/* ---- the frame ---- */

static void HOT run_to(int64_t t) {
    while (W.cpu < t) {
        int64_t end = t;
        if (W.dma_busy && W.dma_end < end) end = W.dma_end;
        if (end > W.cpu) {
            const int n = (int)((end - W.cpu + 15) >> 4);
            tms.icount = 0;
            cut = 0;
            W.cpu += (int64_t)n * 16;     /* while it runs, W.cpu is the slice's end */
            const int ran = tms_run(n);
            W.cpu += (int64_t)(ran - n) * 16 - (int64_t)cut * 16;
            cut = 0;
        }
        if (W.dma_busy && W.dma_end <= W.cpu) {
            W.dma_busy = 0;
            W.dma[DMA_COMMAND] &= 0x7fff;
            tms_irq(0, true);
        }
    }
}

/* the beam comes to a line. (At line 274 the game shows the page it has drawn and
 * clears the other whole, by row transfers from row 510: no picture keeps anything
 * of the one before.) */
static void HOT line_begin(int line) {
    if (line == W.next_vcount) {
        const bool master = tms.io[REG_DPYCTL] & 0x2000;
        int vtotal = tms.io[REG_VTOTAL], v = W.next_vcount;
        if (!master && vtotal > WOLF_LINES - 1) vtotal = WOLF_LINES - 1;
        tms_scanline(v);
        BENCH_IN(B_LINE);
        if (v >= WOLF_Y0 && v < WOLF_Y0 + WOLF_H) {
            tms_display_t d;
            tms_display(&d);
            if (v == WOLF_Y0) {      /* the whole picture from here on, as the game shows it */
                view.on = d.enabled;
                view.row = (int16_t)(d.row & 0x1ff);
                view.col = (int16_t)(((d.col << 1) + WOLF_X0 - d.heblnk * PPC) & 0x1ff);
                const int x0 = d.heblnk * PPC - WOLF_X0, x1 = d.hsblnk * PPC - WOLF_X0;
                view.x0 = (int16_t)(x0 < 0 ? 0 : x0 > WOLF_W ? WOLF_W : x0);
                view.x1 = (int16_t)(x1 < 0 ? 0 : x1 > WOLF_W ? WOLF_W : x1);
            }
#ifdef WOLF_CHECK
            uint16_t *to = screen + (v - WOLF_Y0) * WOLF_W;
            if (d.enabled) {
                const uint16_t *from = whole + ((d.row << 9) & 0x3fe00);
                uint32_t c = (uint32_t)d.col << 1;
                for (int x = 0; x < WOLF_W; x++) {
                    const int sx = x + WOLF_X0;
                    to[x] = sx >= d.heblnk * PPC && sx < d.hsblnk * PPC ? from[(c + (uint32_t)(sx - d.heblnk * PPC)) & 0x1ff] & 0x7fff : 0xffff;
                }
            } else memset(to, 0xff, WOLF_W * 2);
#endif
        } else {
            tms_display_t d;
            tms_display(&d);
        }
        BENCH_OUT();
        W.next_vcount = v + 1 > vtotal ? 0 : v + 1;
    }
}

static void inputs(const machine_in_t *in) {
    uint32_t a = 0, b = 0, c = 0;
#ifdef INPUT_NBAJAM
    static const uint16_t coins[4] = {1, 2, 0x80, 0x100}, starts[4] = {4, 0x20, 0x200, 0x400};
    for (int p = 0; p < 4; p++) {
        const uint32_t v = (in->p[p] & 15) | (in->p[p] >> 8 & 7u) << 4;       /* shoot, pass, turbo */
        if (p < 2) a |= v << (8 * p);
        else b |= v << (8 * (p - 2));
        if (in->p[p] & IN_COIN) c |= coins[p];
        if (in->p[p] & IN_START) c |= starts[p];
    }
#else
    for (int p = 0; p < 2; p++) {
        const uint32_t v = in->p[p];
        /* HP LP HK LK block run */
        const uint32_t hp = v >> 8 & 1, lp = v >> 9 & 1, hk = v >> 10 & 1, lk = v >> 11 & 1, bl = v >> 12 & 1, rn = v >> 13 & 1;
        a |= ((v & 15) | hp << 4 | bl << 5 | hk << 6) << (8 * p);
#ifdef INPUT_MK
        c |= (lp | lk << 1) << (p ? 9 : 12);
        (void)rn;
#else
        b |= (lp | lk << 1 | rn << 2) << (4 * p);
#endif
    }
    if (in->p[0] & IN_COIN) c |= 1;
    if (in->p[1] & IN_COIN) c |= 2;
    if (in->p[0] & IN_START) c |= 4;
    if (in->p[1] & IN_START) c |= 0x20;
#endif
    if (in->service) c |= 0x40;
    if (in->test) c |= 0x10;
    W.in[0] = (uint16_t)~a;
#ifdef TUNIT
    W.in[1] = (uint16_t)~c;
    W.in[2] = (uint16_t)~b;
    W.in[3] = dsw;
#else
    W.in[1] = (uint16_t)~b;
    W.in[2] = dsw;
    W.in[3] = (uint16_t)~c;
#endif
}

static void HOT wolf_frame(const machine_in_t *in, bool want) {
    (void)want;
    BENCH_IN(B_CPU);
    inputs(in);
    /* a frame ends where the picture does, as MAME's: the first one is short */
    do {
        line_begin(W.line);
        W.now += LINE16;
        run_to(W.now);
        W.line = W.line + 1 == WOLF_LINES ? 0 : W.line + 1;
    } while (W.line != WOLF_Y0 + WOLF_H);
    W.cpu += (int64_t)tms_catch_up() * 16;
    sound_sync(W.now);
    BENCH_OUT();
    BENCH_FRAME();
}

static bool wolf_idle(void) { return store_idle() || draw_idle(); }

static void wolf_draw(uint16_t *fb) {
    (void)fb;
    draw_show(&view);
#ifdef WOLF_CHECK
    extern uint16_t wolf_check[];
#ifdef WOLF_LATE   /* the picture there now is the one before */
    static uint16_t now[WOLF_W * WOLF_H];
    memcpy(wolf_check, now, sizeof now);
#define wolf_check now
#endif
    for (int i = 0; i < WOLF_W * WOLF_H; i++) {
        const uint32_t v = screen[i] == 0xffff ? 0 : pal[screen[i]];
        wolf_check[i] = (uint16_t)((v >> 10 & 31) | (v & 0x3e0) | (v & 31) << 10);
    }
#undef wolf_check
#endif
}

/* ---- the machine ---- */

static bool wolf_init(int set, uint8_t *const *region) {
    (void)set;
    /* the frame buffer is at its start */
    uint16_t *f = (uint16_t *)machine_fast, *lut = f + WOLF_W * WOLF_H, *band = lut + 32768, *tab = band + WOLF_W * 16;
    _Static_assert((WOLF_W * WOLF_H + 32768 + WOLF_W * 16 + PG_COUNT) * 2 + STORE_WORK + DRAW_AHEAD <= MACHINE_FAST, "");
    if (!store_begin(tab, tab + PG_COUNT)) {
        machine_error = "Not enough memory for its graphics";
        return false;
    }
    draw_begin(f, lut, band, (uint8_t *)(tab + PG_COUNT) + STORE_WORK);
    tms.ram = ram;
    tms.rom = region[R_MAIN];
    static const uint16_t pages[TMS_KEEP] = KEEP_PAGES;
    tms_keep(pages, TMS_KEEP);
#ifdef SLOW_WORDS
    tms_slow_words = SLOW_WORDS;
#endif
#ifdef SOUND_ADPCM
    adpcm_init(region[R_SND], region[R_OKI]);
#else
    dcs_init(region[R_DCS], wolf_regions[R_DCS].size);
#endif
#ifndef TUNIT
    pic_init();
#endif
    return true;
}

static void wolf_reset(void) {
    memset(&W, 0, sizeof W);
    memset(ram, 0, RAM_BYTES);
    memset(vram, 0, sizeof vram);
    draw_reset();
    SND(reset)();
    tms_reset();
}


static void wolf_set_dips(const uint8_t *o) {
    dsw = GAME_DSW;
    for (int i = 0; i < GAME_DIPS; i++) {
        const unsigned k = o && o[i] < wolf_dips[i].count ? o[i] : wolf_dips[i].def;
        dsw = (uint16_t)((dsw & ~wolf_dips[i].mask) | wolf_dips[i].values[k]);
    }
}

static int blocks(machine_block_t *b) {
    int n = SND(blocks)(b);
    b[n].p = &W, b[n++].n = sizeof W;
    b[n].p = &tms, b[n++].n = TMS_STATE_BYTES;
    b[n].p = pal, b[n++].n = sizeof pal;
    b[n].p = cmos, b[n++].n = sizeof cmos;
    b[n].p = shiftreg, b[n++].n = sizeof shiftreg;
    b[n].p = ram, b[n++].n = RAM_BYTES;
    b[n].p = vram, b[n++].n = VRAM_WORDS * 2;
    return n;
}

static size_t wolf_save(uint8_t *to, size_t max) {
    machine_block_t b[20];
    draw_flush();
    tms_ram_out();
#ifdef SOUND_ADPCM
    adpcm_saving();
#endif
    return machine_blocks_save(STATE_MAGIC, b, blocks(b), to, max);
}

static bool wolf_load(const uint8_t *from, size_t n) {
    machine_block_t b[20];
    if (!machine_blocks_load(STATE_MAGIC, b, blocks(b), from, n)) return false;
    draw_reset();
    CHECK(memcpy(whole, vram, sizeof whole);)
    row_uniform = !memcmp(shiftreg, shiftreg + 1, sizeof shiftreg - 2);
    tms_restored();
    SND(restored)();
    return true;
}

static int wolf_pause(machine_block_t *b, uint32_t *magic) {
    draw_flush();
    draw_stop();
    tms_ram_out();
#ifdef SOUND_ADPCM
    adpcm_saving();
#endif
    *magic = STATE_MAGIC;
    return blocks(b);
}

static void wolf_wake(bool loaded) {
    store_drop();
    draw_stop();
    if (!loaded) return;
    draw_reset();
    CHECK(memcpy(whole, vram, sizeof whole);)
    row_uniform = !memcmp(shiftreg, shiftreg + 1, sizeof shiftreg - 2);
    tms_restored();
    SND(restored)();
}

static void wolf_stat(uint32_t n) {
    (void)n;
    const draw_stat_t *d = &draw_stat;
    printf("stat: pictures: %lu drawn, %lu as before, %lu never drawn; %lu pages by way of the video RAM; %lu copied; %lu bands late\n",
           (unsigned long)d->shown, (unsigned long)d->same, (unsigned long)d->dropped, (unsigned long)d->flushes,
           (unsigned long)d->copied, (unsigned long)d->late);
    const store_stat_t *s = &store_stat;
    printf("stat: graphics pages: %lu unpacked, avg %lu us, most %lu us; %lu without room\n", (unsigned long)s->loads,
           (unsigned long)(s->loads ? s->us / s->loads : 0), (unsigned long)s->most_us, (unsigned long)s->full);
    memset(&draw_stat, 0, sizeof draw_stat);
    memset(&store_stat, 0, sizeof store_stat);
}

#ifdef SOUND_ADPCM
static const char *const voices[] = {"Music", "Voices", "Effects"};
#else
static const char *const voices[] = {"Sound"};
#endif

const machine_t machine = {
    .id = GAME_ID,
    .title = GAME_TITLE,
    .maker = GAME_MAKER,
    .hardware = GAME_HARDWARE,
    .accent = GAME_ACCENT,
    .sets = wolf_sets,
    .n_sets = WOLF_SETS,
    .regions = wolf_regions,
    .n_regions = R_COUNT,
    .w = WOLF_W,
    .h = WOLF_H,
    .mhz_refresh = 54707,      /* 8 MHz / 506 / 289 */
#ifdef ARC_RGB444
    .rgb444 = true,
#endif
    .n_fb = 1,
    .display = DISPLAY_800,
    .idle = wolf_idle,
    .audio_rate = SND_RATE,
    .players = GAME_PLAYERS,
    .buttons = GAME_BUTTONS,
    .button = GAME_BUTTON_NAMES,
    .dips = wolf_dips,
    .n_dips = GAME_DIPS,
    .voices = voices,
    .n_voices = sizeof voices / sizeof *voices,
    .init = wolf_init,
    .reset = wolf_reset,
    .frame = wolf_frame,
    .draw = wolf_draw,
    .work = draw_work,
    .stat = wolf_stat,
    .pause = wolf_pause,
    .wake = wolf_wake,
    .store = &wolf_store,
    .audio_begin = SND(audio_begin),
    .audio = SND(audio),
#ifdef SOUND_ADPCM
    .sound_both = true,
#endif
    .set_dips = wolf_set_dips,
    .set_voices = SND(set_voices),
    .state_max = 0x130000,
    .save = wolf_save,
    .load = wolf_load,
    .nvram = (uint8_t *)cmos,
    .nvram_size = sizeof cmos,
};
