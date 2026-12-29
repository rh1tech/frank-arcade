/*
 * frank-arcade — the DCS sound program's inner loops, native.
 *
 * Its transform, its bit stream's decoder and its copies are most of what the
 * DSP runs. A DO UNTIL CE loop whose words have one of the checksums below is
 * run here a whole round at a time, and leaves every register as the
 * interpreter would; anything unforeseen (another mode, a circular buffer, not
 * enough cycles left for a round) is left to the interpreter.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "dcs_program.h"

enum { K_NONE, K_CLEAR, K_SPLIT, K_ORDER, K_FIRST, K_PASS, K_BUTTERFLY, K_SCALE, K_COPY, K_DECODE, K_DECODE2, K_MIX, K_SCANNED = 0x80 };
#define MODES (MSTAT_REVERSE | MSTAT_STICKYV | MSTAT_SATURATE | MSTAT_INTEGER)
typedef struct { uint8_t len, id, modes, need; uint32_t sum; } loop_t;
static ARC_HOT_CONST loop_t loops[] = {
	{ 1, K_CLEAR, 0, 1, 0xffec5b8c },
	{ 15, K_SPLIT, MSTAT_SATURATE, 15, 0x89bf1157 },
	{ 13, K_ORDER, MSTAT_SATURATE | MSTAT_REVERSE, 13, 0x9b4251c7 },
	{ 10, K_FIRST, MSTAT_SATURATE, 10, 0x9f4c6f78 },
	{ 17, K_PASS, MSTAT_SATURATE, 17, SUM_PASS },
	{ 9, K_BUTTERFLY, MSTAT_SATURATE, 9, 0xa722a192 },
	{ 4, K_SCALE, MSTAT_SATURATE, 4, 0x07590923 },
	{ 4, K_COPY, MSTAT_SATURATE | MSTAT_REVERSE, 4, 0xe3efe3ed },
	{ DECODE_LEN, K_DECODE, MSTAT_INTEGER | MSTAT_SATURATE, DECODE_LEN, SUM_DECODE },
	{ DECODE_LEN + 1, K_DECODE2, MSTAT_INTEGER | MSTAT_SATURATE, DECODE_LEN + 1, SUM_DECODE2 },
	{ 6, K_MIX, MSTAT_INTEGER | MSTAT_SATURATE, 6, 0xa605695f },
};

/* a word's top byte: which loop starts there, or that a DO has been looked at.
 * Of the blocks of 128 words with such marks, a bit each */
static uint32_t marked;

void adsp_unmark(void)
{
	for (int i = 0; i < 0x1000; i++) adsp_pgm[i] &= 0xffffff;
	marked = 0;
}
static inline void pgm_changed(uint32_t a)
{
	if (a < 0x1000 && (marked >> (a >> 7) & 1)) adsp_unmark();
}

/* a word of it written as data: its upper 16 bits */
void adsp_word_write(uint32_t a, uint32_t v)
{
	pgm_changed(a);
	uint32_t *const p = ADSP_PGM(a);
	*p = v << 8 | (*p & 0xff);
}

static void bands_scan(void);
static void bands_run(uint32_t k);

/* the DO at `at`, its loop at A.pc..A.loop */
static void loop_scan(uint32_t at)
{
	const uint32_t from = A.pc, to = A.loop;
	if (at >= 0x1000 || to >= 0x1000 || to < from) return;
	adsp_pgm[at] |= (uint32_t)K_SCANNED << 24;
	marked |= 1u << (at >> 7);
	const uint32_t len = to - from + 1;
	if (len > 55) return;
	uint32_t sum = 2166136261u;
	for (uint32_t i = from; i <= to; i++) sum = (sum ^ (adsp_pgm[i] & 0xffffff)) * 16777619u;
#ifdef ADSP_LOOPS     /* on the computer: what loops there are */
	{
		extern int printf(const char *, ...);
		int id = 0;
		for (unsigned k = 0; k < sizeof loops / sizeof *loops; k++) if (loops[k].len == len && loops[k].sum == sum) id = loops[k].id;
		printf("DO at %03x: %03x..%03x, %u words, sum %08x: %d\n", (unsigned)at, (unsigned)from, (unsigned)to, (unsigned)len, (unsigned)sum, id);
	}
#endif
	for (unsigned k = 0; k < sizeof loops / sizeof *loops; k++)
		if (loops[k].len == len && loops[k].sum == sum)
		{
			adsp_pgm[from] = (adsp_pgm[from] & 0xffffff) | (k + 1) << 24;
			marked |= 1u << (from >> 7) | 1u << (to >> 7);
			if (loops[k].id == K_DECODE || loops[k].id == K_DECODE2) bands_scan();
		}
}

/* arithmetic as alu_op_ar's and mac_op_mr's */
#define F_NZ(r) ((((r) & 0xffff) == 0) | (((r) >> 14) & 2))
#define F_ADD(x, y, r) (F_NZ(r) | ((((x) ^ (y) ^ (r) ^ ((r) >> 1)) >> 13) & 4) | (((r) >> 13) & 8))
#define F_SUB(x, y, r) (F_NZ(r) | ((((x) ^ (y) ^ (r) ^ ((r) >> 1)) >> 13) & 4) | ((~(r) >> 13) & 8))
#define FLAGS4 (CFLAG | VFLAG | NFLAG | ZFLAG)
static inline int32_t sat16(int32_t v)
{
#ifdef __arm__
	__asm__("ssat %0, #16, %1" : "=r"(v) : "r"(v) : "cc");
	return v;
#else
	return v < -32768 ? -32768 : v > 32767 ? 32767 : v;
#endif
}
#define FRAC(x, y) ((int32_t)((uint32_t)((x) * (y)) << 1))
/* MR's middle word after MR -+= x*y (RND) */
#define RND(t2, sum) ((((t2) & 0xffff) == 0x8000 ? ((sum) + 0x8000) & ~0x10000u : (sum) + 0x8000))
static inline void set_mr(int64_t r)
{
	const uint32_t t = (uint32_t)((uint64_t)r >> 31) & 0x1ff;
	A.astat = (A.astat & ~MVFLAG) | (t && t != 0x1ff ? MVFLAG : 0);
	A.core.mr.mr = (uint64_t)r;
}
static inline int64_t rnd64(int64_t base, int32_t t2)   /* base: with t2 in it */
{
	int64_t r = base + 0x8000;
	if ((t2 & 0xffff) == 0x8000) r &= ~(int64_t)0x10000;
	return r;
}
#define RD(a) ((int32_t)(int16_t)data_read(a))
#define WR(a, v) data_write(a, (uint32_t)(v))
#define ON(i, m) (i) = ((i) + (uint32_t)(m)) & 0x3fff
#define L0(...) (!(L0_(__VA_ARGS__, 0, 0, 0, 0)))
#define L0_(a, b, c, d, ...) (A.l[a] | A.l[b] | A.l[c] | A.l[d])

/* n butterflies from the registers, which keep all but what the last leaves */
static void ARC_HOT("adsp") butterflies(uint32_t n)
{
	uint32_t i0 = A.i[0], i1 = A.i[1], i2 = A.i[2];
	const int32_t m0 = A.m[0], m1 = A.m[1], c = A.core.my0.s, s = A.core.my1.s;
	int32_t x0 = A.core.mx0.s, x1, y0, y1, re, im, t1, t2, r;
	do
	{
		x1 = RD(i1); ON(i1, m1);
		t2 = FRAC(x1, s);
		re = (int16_t)(RND(t2, (uint32_t)FRAC(x0, c) - (uint32_t)t2) >> 16);
		y0 = RD(i0); ON(i0, m1);
		t1 = FRAC(x1, c), t2 = FRAC(x0, s);
		im = (int16_t)(RND(t2, (uint32_t)t1 + (uint32_t)t2) >> 16);
		y1 = RD(i0); ON(i0, m0);
		x0 = RD(i1); ON(i1, m1);
		WR(i0, sat16(y0 - re)); ON(i0, m1);
		WR(i2, sat16(re + y0)); ON(i2, m1);
		WR(i0, sat16(y1 - im)); ON(i0, m1);
		r = im + y1;
		WR(i2, sat16(r)); ON(i2, m1);
	} while (--n);
	A.i[0] = i0, A.i[1] = i1, A.i[2] = i2;
	A.core.mx0.s = (int16_t)x0, A.core.mx1.s = (int16_t)x1, A.core.ay0.s = (int16_t)y0, A.core.ay1.s = (int16_t)y1;
	A.core.ax0.s = (int16_t)re, A.core.ar.s = (int16_t)sat16(r);
	set_mr(rnd64((int64_t)t1 + t2, t2));
	const uint32_t x = (uint16_t)im, y = (uint16_t)y1, u = x + y;
	A.astat = (A.astat & ~FLAGS4) | F_ADD(x, y, u);
}

/* the decoder's step: which entry a count of bits gives, a shift by SE as the chip's */
static inline uint32_t shl(uint32_t v, int sc) { return sc > 0 ? (sc < 32 ? v << sc : 0) : sc > -32 ? v >> -sc : 0; }
#define ALU_FLAGS(f) (A.astat = (A.astat & ~FLAGS4) | (uint32_t)(f))
/* AR, limited where it went over (AF never is) */
#define SET_AR(r) (A.core.ar.u = (uint16_t)(GET_V ? GET_C ? 0x8000 : 0x7fff : (r)))
#define LT() ((A.astat >> 1 ^ A.astat >> 2) & 1)

static inline uint32_t rd_i(int i, int m) { const uint32_t v = data_read(A.i[i]) & 0xffff; modify_address((uint32_t)i, (uint32_t)m); return v; }
static inline void wr_i(int i, int m, uint32_t v) { data_write(A.i[i], v); modify_address((uint32_t)i, (uint32_t)m); }

/* one value of the stream; its instructions, or 0 when it has gone out of the loop's straight way (A.pc is set) */
static inline __attribute__((always_inline)) int decode_in(bool wide, uint32_t from)
{
	adsp_core *const c = &A.core;
	int n = 0;
	uint32_t x, y, r;
	c->sr.sr = shl((uint32_t)c->si.u << 16, c->se.s);
	c->si.u = (uint16_t)rd_i(1, 1);
	c->sr.sr |= shl(c->si.u, c->se.s);
	c->se.s = (int8_t)c->mr.mrx.mr2.s;
	c->sr.sr = shl(c->sr.srx.sr1.u, c->se.s);
	if (wide) c->sr.sr = (uint32_t)c->sr.srx.sr0.u << 1;
	A.m[3] = sext(c->sr.srx.sr0.s, 14);
	write_reg1(0, (int32_t)data_read(V_TABLE));
	c->se.s = (int8_t)c->ar.s;
	modify_address(0, 3);
	c->ar.u = (uint16_t)rd_i(0, 1);
	if (!wide)
	{
		c->sr.sr = (uint32_t)c->ar.u << 8;
		c->ar.u &= 0xff;
	}
	else
	{
		const uint32_t len = c->ar.u & 0xff;
		c->ax1.u = (uint16_t)rd_i(0, 0);
		c->ar.u = c->ax1.u & 0xff;
		c->sr.srx.sr0.u = (uint16_t)len;
	}
	c->ay0.u = 0x80;
	r = c->ar.u & 0x80;
	c->af.u = (uint16_t)r;
	ALU_FLAGS(F_NZ(r));
	/* what the entry says is the bits' count: in SR1, or SR0 */
	const uint32_t bits = wide ? c->sr.srx.sr0.u : c->sr.srx.sr1.u;
	if (r)
	{
		const uint32_t v = (uint32_t)A.m[0] & 0xffff;
		c->ar.u = (uint16_t)v;
		wr_i(2, 1, v);
		wr_i(2, 1, v);
		y = A.cntr & 0xffff;
		r = y - 1;
		ALU_FLAGS(F_NZ(r));
		if (y == 0x8000) SET_V;
		else if (y == 0) SET_C;
		SET_AR(r);
		c->ay0.u = (uint16_t)bits;
		A.cntr = c->ar.u & 0x3fff;
		n = 14 + 7;
	}
	else
	{
		y = data_read(V_HALF) & 0xffff, x = c->ar.u;
		r = x - y;
		ALU_FLAGS(F_SUB(x, y, r));
		SET_AR(r);
		c->ay0.u = (uint16_t)bits;
		wr_i(2, 1, c->ar.u);
		n = 14 + 3;
	}
	if (wide) n++;
	x = (uint16_t)c->se.s, y = c->ay0.u;
	r = x + y;
	ALU_FLAGS(F_ADD(x, y, r));
	SET_AR(r);
	x = c->ar.u, y = c->ay1.u;
	r = x - y;
	ALU_FLAGS(F_SUB(x, y, r));
	c->af.u = (uint16_t)r;
	c->se.s = (int8_t)x;
	n += 4;
	if (!LT())
	{
		c->se.s = (int8_t)c->ax0.s;
		data_write(0x3000, data_read(V_BANK));
		const uint32_t hi = rd_i(4, 5) & 0xffff;
		c->si.u = (uint16_t)hi;
		c->sr.sr = shl(hi, c->se.s);
		c->mr.mrx.mr0.u = c->ar.u;
		c->sr.sr |= rd_i(4, 5) & 0xff;
		x = c->mr.mrx.mr0.u, y = c->ay1.u;
		wr_i(1, 1, c->sr.srx.sr0.u);
		r = x - y;
		ALU_FLAGS(F_SUB(x, y, r));
		SET_AR(r);
		c->si.u = 3;
		data_write(0x3000, 3);
		c->sr.sr = (A.i[4] & 0xffff) << 3;
		c->ay0.u = 0xff;
		x = c->sr.srx.sr0.u;
		ALU_FLAGS(F_ADD(x, 0u, x));
		c->af.u = (uint16_t)x;
		c->se.s = (int8_t)c->ar.s;
		n += 16;
		if (LT())         /* the ROM's bank is at its end */
		{
			A.icount -= n;
			A.pc = from + (wide ? 0x2d : 0x2c);
			return 0;
		}
	}
	c->si.u = (uint16_t)rd_i(1, 1);
	return n + 1;
}

static int ARC_HOT("adsp") decode_1(uint32_t from) { return decode_in(false, from); }
static int ARC_HOT("adsp") decode_2(uint32_t from) { return decode_in(true, from); }

/* the loop at A.pc, as many whole rounds as there are cycles for */
static void ARC_HOT("adsp") loop_run(uint32_t k)
{
	if (k >= 0x40) { bands_run(k); return; }
	const loop_t *const q = &loops[k - 1];
	if (A.loop != A.pc + q->len - 1) return;       /* (jumped to, not round it) */
	if ((A.mstat & MODES) != q->modes && !(q->id == K_CLEAR && !(A.mstat & MSTAT_REVERSE))) return;
	const uint32_t from = A.pc;
	uint32_t left = A.cntr ? A.cntr : 1, n = (uint32_t)A.icount / q->need;
	if (n > left) n = left;
	if (!n || A.icount <= 0) return;
	adsp_core *const c = &A.core;

	switch (q->id)
	{
	case K_CLEAR:
	{
		if (!L0(0)) return;
		uint32_t i = A.i[0];
		for (uint32_t r = n; r--;) { WR(i, 0); ON(i, A.m[1]); }
		A.i[0] = i;
		break;
	}
	case K_SPLIT:
	{
		if (!L0(0, 1)) return;
		uint32_t i0 = A.i[0], i1 = A.i[1], f = 0;
		const int32_t m0 = A.m[0], m1 = A.m[1], m3 = A.m[3], w = c->my1.s;
		int32_t x, y, t = 0;
		for (uint32_t r = n; r--;)
		{
			x = RD(i0); ON(i0, m0);
			y = RD(i1); ON(i1, m0);
			WR(i0, FRAC(sat16(x + y), w) >> 16); ON(i0, m1);
			WR(i1, FRAC(sat16(x - y), w) >> 16); ON(i1, m1);
			x = RD(i0); ON(i0, m0);
			y = RD(i1); ON(i1, m0);
			WR(i1, FRAC(sat16(x + y), w) >> 16); ON(i1, m3);
			t = sat16(x - y);
			WR(i0, FRAC(t, w) >> 16); ON(i0, m1);
			f = ((uint32_t)x & 0xffff) << 16 | ((uint32_t)y & 0xffff);
		}
		A.i[0] = i0, A.i[1] = i1;
		c->ax0.u = (uint16_t)(f >> 16), c->ay0.u = (uint16_t)f, c->ar.s = (int16_t)t;
		const uint32_t u = (f >> 16) - (f & 0xffff);
		A.astat = (A.astat & ~FLAGS4) | F_SUB(f >> 16, f & 0xffff, u);
		set_mr(FRAC(t, w));
		break;
	}
	case K_ORDER:
	{
		if (!L0(0, 1, 4, 5)) return;
		uint32_t i0 = A.i[0], i1 = A.i[1], i4 = A.i[4], i5 = A.i[5];
		const int32_t m2 = A.m[2], m4 = A.m[4], m5 = A.m[5], m6 = A.m[6], m7 = A.m[7];
		int32_t cs = 0, sn = 0, x1 = 0, x0 = 0, y0 = 0, y1 = 0, re = 0, im = 0, t1 = 0, t2 = 0;
		for (uint32_t r = n; r--;)
		{
			cs = RD(reverse14(i0)); ON(i0, m2);
			sn = RD(reverse14(i1)); ON(i1, m2);
			x1 = RD(i5); ON(i5, m6);
			x0 = RD(i5); ON(i5, m5);
			t2 = FRAC(x0, cs);
			re = (int16_t)(RND(t2, (uint32_t)FRAC(x1, sn) - (uint32_t)t2) >> 16);
			y0 = RD(i4); ON(i4, m5);
			t1 = FRAC(x1, cs), t2 = FRAC(x0, sn);
			im = (int16_t)(RND(t2, (uint32_t)t1 + (uint32_t)t2) >> 16);
			y1 = RD(i4); ON(i4, m4);
			WR(i4, sat16(re + y1)); ON(i4, m6);
			WR(i5, sat16(re - y1)); ON(i5, m6);
			WR(i4, sat16(im + y0)); ON(i4, m7);
			WR(i5, sat16(y0 - im)); ON(i5, m6);
		}
		A.i[0] = i0, A.i[1] = i1, A.i[4] = i4, A.i[5] = i5;
		c->my0.s = (int16_t)cs, c->my1.s = (int16_t)sn, c->mx1.s = (int16_t)x1, c->mx0.s = (int16_t)x0;
		c->ay0.s = (int16_t)y0, c->ay1.s = (int16_t)y1, c->ax0.s = (int16_t)re, c->ar.s = (int16_t)sat16(y0 - im);
		set_mr(rnd64((int64_t)t1 + t2, t2));
		const uint32_t x = (uint16_t)y0, y = (uint16_t)im, u = x - y;
		A.astat = (A.astat & ~FLAGS4) | F_SUB(x, y, u);
		break;
	}
	case K_FIRST:
	{
		if (!L0(0, 2)) return;
		uint32_t i0 = A.i[0], i2 = A.i[2];
		const int32_t m0 = A.m[0], m1 = A.m[1], m2 = A.m[2];
		int32_t a = 0, b = 0, d = 0, e = 0;
		for (uint32_t r = n; r--;)
		{
			a = RD(i0); ON(i0, m1);
			b = RD(i2); ON(i2, m0);
			d = RD(i0); ON(i0, m2);
			WR(i0, sat16(a + b)); ON(i0, m1);
			WR(i2, sat16(a - b)); ON(i2, m1);
			e = RD(i2); ON(i2, m0);
			WR(i0, sat16(d + e)); ON(i0, m1);
			WR(i2, sat16(d - e)); ON(i2, m1);
		}
		A.i[0] = i0, A.i[2] = i2;
		c->ax0.s = (int16_t)a, c->ay0.s = (int16_t)b, c->ax1.s = (int16_t)d, c->ay1.s = (int16_t)e;
		c->ar.s = (int16_t)sat16(d - e);
		const uint32_t x = (uint16_t)d, y = (uint16_t)e, u = x - y;
		A.astat = (A.astat & ~FLAGS4) | F_SUB(x, y, u);
		break;
	}
	case K_PASS:
	{
		/* a group's butterflies, the loop within run too */
		if (!L0(0, 1, 2, 2) || !L0(4, 5) || A.pc_sp >= PC_STACK_DEPTH || A.cntr_sp >= CNTR_STACK_DEPTH ||
		    A.loop_sp >= LOOP_STACK_DEPTH)
			return;
		uint32_t did = 0;
		const uint32_t m = data_read(V_GROUPS) & 0x3fff, each = 8 + 9 * (m ? m : 1);
		n = (uint32_t)A.icount / each;
		if (n > left) n = left;
		if (!n) return;
		for (; did < n; did++)
		{
			if ((data_read(V_GROUPS) & 0x3fff) != m) break;
			c->my0.s = (int16_t)RD(A.i[4]); ON(A.i[4], A.m[5]);
			c->my1.s = (int16_t)RD(A.i[5]); ON(A.i[5], A.m[5]);
			c->mx0.s = (int16_t)RD(A.i[1]); ON(A.i[1], A.m[1]);
			butterflies(m ? m : 1);
			ON(A.i[2], A.m[2]);
			ON(A.i[1], A.m[3]);
			ON(A.i[0], A.m[2]);
		}
		if (!did) return;
		n = did;
		A.icount -= (int)((each - q->need) * n);
		/* what the loop within leaves above the stacks' tops */
		A.cntr_stack[A.cntr_sp] = left - n + 1;
		A.pc_stack[A.pc_sp] = from + 5;
		A.loop_stack[A.loop_sp] = (from + 13) << 4 | 14;
		break;
	}
	case K_BUTTERFLY:
		if (!L0(0, 1, 2, 2)) return;
		butterflies(n);
		break;
	case K_SCALE:
	{
		if (!L0(0)) return;
		uint32_t i0 = A.i[0];
		const int32_t m0 = A.m[0], m1 = A.m[1], w = c->my0.u;
		int32_t x = 0, t = 0;
		adsp_mac mr = c->mr;
		for (uint32_t r = n; r--;)
		{
			x = RD(i0); ON(i0, m0);
			t = FRAC(x, w);      /* 32 bits: MV cannot come of it, nor a limit */
			WR(i0, t >> 16); ON(i0, m1);
		}
		(void)mr;
		A.i[0] = i0;
		c->mx0.s = (int16_t)x;
		set_mr(t);
		break;
	}
	case K_COPY:
	{
		if (!L0(0, 1, 4, 4)) return;
		uint32_t i0 = A.i[0], i1 = A.i[1], i4 = A.i[4];
		int32_t v = 0;
		for (uint32_t r = n; r--;)
		{
			WR(i4, RD(reverse14(i0))); ON(i0, A.m[2]); ON(i4, A.m[5]);
			v = RD(reverse14(i1));
			WR(i4, v); ON(i1, A.m[2]); ON(i4, A.m[5]);
		}
		A.i[0] = i0, A.i[1] = i1, A.i[4] = i4;
		c->ar.s = (int16_t)v;
		break;
	}
	case K_MIX:
	{
		if (!L0(2, 3)) return;
		uint32_t i2 = A.i[2], i3 = A.i[3];
		const int32_t m1 = A.m[1], m0 = A.m[0], m2 = A.m[2];
		const int32_t a = c->my0.u, b = c->my1.u;
		int32_t v = c->ar.s, last = 0, x = 0;
		uint32_t f = 0;
		adsp_mac mr = c->mr;
		int64_t s = 0;
		for (uint32_t r = n; r--;)
		{
			last = v;
			f = (uint16_t)v;
			v = RD(i2); ON(i2, m1);
			mr.mr = (uint64_t)(int64_t)(int32_t)(v * a);
			x = mr.mrx.mr0.s;
			mr.mrx.mr1.s = (int16_t)RD(i3); ON(i3, m0);
			mr.mrx.mr2.s = (int16_t)(mr.mrx.mr1.s >> 15);
			s = (int64_t)mr.mr + (int32_t)(x * b);
			mr.mr = (uint64_t)s;
			WR(i3, mr.mrx.mr1.s); ON(i3, m2);
		}
		A.i[2] = i2, A.i[3] = i3;
		c->ar.s = (int16_t)v, c->af.s = (int16_t)last, c->mx0.s = (int16_t)x;
		set_mr(s);
		ALU_FLAGS(F_ADD(f, 0u, f));
		break;
	}
	case K_DECODE: case K_DECODE2:
		while (A.icount >= q->need)
		{
			const int t = q->id == K_DECODE ? decode_1(from) : decode_2(from);
			if (!t) return;
			A.icount -= t;
			if ((int32_t)--A.cntr <= 0) goto done;
		}
		return;
	default:
		return;
	}

	A.icount -= (int)(n * q->need);
	A.cntr = left - n;
	if (A.cntr) return;
done:
	cntr_stack_pop();
	loop_stack_pop();
	pc_stack_pop_val();
	A.pc = from + q->len;
}

#include "adsp2105_bands.inc"
