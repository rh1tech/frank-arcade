/*
 * frank-arcade — the DCS sound program between its loops, native: a voice's
 * bands, one after another, the bit stream's way of coding each and what the
 * decoder's loop needs for it; and before them the bands' levels.
 *
 * As adsp2105_loops.inc: only for a program whose words have the checksum
 * below, every register, flag and stack left as the interpreter would, and
 * the same instructions counted. tools/host.c's ADSP_CHECK runs both.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

/* the places these begin at, of the parts of the program they are */
enum { B_BAND = 0x40, B_CODING, B_WIDTH, B_SHORT, B_LONG, B_AFTER, B_NEXT, B_LEVELS, B_LEVEL };
#define AT_BAND 0x8bd
#define AT_CODING 0x8e9
#define AT_WIDTH 0x90d
#define AT_SHORT 0x932
static const uint16_t band_parts[][2] = {{AT_BAND, GO_EXACT}, {GO_MIX - 2, GO_MIX}, {AT_NEXT, GO_DONE}, {GO_WORD - 6, GO_WORD}, {AT_LEVELS - 2, GO_HIGH}, {GO_HIGH + 2, AT_END}};

static void bands_scan(void)
{
	uint32_t sum = 2166136261u;
	for (unsigned k = 0; k < sizeof band_parts / sizeof *band_parts; k++)
		for (uint32_t i = band_parts[k][0]; i < band_parts[k][1]; i++) sum = (sum ^ (adsp_pgm[i] & 0xffffff)) * 16777619u;
#ifdef ADSP_LOOPS
	extern int printf(const char *, ...);
	printf("the bands: %08x\n", (unsigned)sum);
#endif
	if (sum != BANDS_SUM) return;
	static const uint16_t at[] = {AT_BAND, AT_CODING, AT_WIDTH, AT_SHORT, AT_LONG, AT_AFTER, AT_NEXT, AT_LEVELS, AT_LEVEL};
	for (unsigned k = 0; k < sizeof at / sizeof *at; k++) adsp_pgm[at[k]] = (adsp_pgm[at[k]] & 0xffffff) | (B_BAND + k) << 24;
	for (unsigned k = 0; k < sizeof band_parts / sizeof *band_parts; k++)
		for (uint32_t i = band_parts[k][0]; i < band_parts[k][1]; i++) marked |= 1u << (i >> 7);
}

/* x + y, x - y as they go to AR: limited; the flags to *f */
static inline uint32_t to_ar(uint32_t r, uint32_t f) { return f & VFLAG ? f & CFLAG ? 0x8000 : 0x7fff : r & 0xffff; }
static inline uint32_t add_ar(uint32_t x, uint32_t y, uint32_t *f) { const uint32_t r = x + y; *f = F_ADD(x, y, r); return to_ar(r, *f); }
static inline uint32_t sub_ar(uint32_t x, uint32_t y, uint32_t *f) { const uint32_t r = x - y; *f = F_SUB(x, y, r); return to_ar(r, *f); }
/* AF's, never limited */
static inline uint32_t sub_af(uint32_t x, uint32_t y, uint32_t *f) { const uint32_t r = x - y; *f = F_SUB(x, y, r); return r & 0xffff; }
#define IS_EQ(f) ((f) & ZFLAG)
#define IS_LT(f) (((f) >> 1 ^ (f) >> 2) & 1)
#define SR32 A.core.sr.sr
#define SR0 A.core.sr.srx.sr0.u
#define DM(a) (*((a) < 0x800 ? &adsp_dm[(a) & 0x7ff] : &adsp_iram[(a) & 0x1ff]))   /* below 0x800, or from 0x3800 */
#define I_IS(k, v) (A.i[k] = A.base[k] = (uint32_t)(v) & 0x3fff)   /* (its length is 0) */
#define I_AT(k, v, j) (I_IS(k, v), I_ADD(k, j))
#define M_IS(k, v) (A.m[k] = sext((int32_t)(v), 14))
#define I_ADD(k, j) (A.i[k] = (A.i[k] + (uint32_t)A.m[j]) & 0x3fff)
#define RD16(a) (data_read(a) & 0xffff)

static void ARC_HOT("adsp") bands_run(uint32_t k)
{
	adsp_core *const c = &A.core;
	if ((A.mstat & MODES) != (MSTAT_INTEGER | MSTAT_SATURATE) || (A.l[0] | A.l[2] | A.l[4] | A.l[6]) ||
	    (A.lmask[0] | A.lmask[2] | A.lmask[4] | A.lmask[6]) != 0x3fff || (A.loop >= AT_BAND && A.loop < AT_END))
		return;
	int left = A.icount;
	uint32_t f = A.astat & FLAGS4, pc, ar = c->ar.u, x;
	(void)x;
	switch (k)
	{
		case B_BAND: goto band;
		case B_CODING: goto coding;
		case B_WIDTH: goto width;
		case B_SHORT: goto short_codes;
		case B_LONG: goto long_codes;
		case B_AFTER: goto after;
		case B_NEXT: goto next;
		case B_LEVELS: goto levels;
		case B_LEVEL: goto level;
		default: return;
	}

next:
	if (left < 4) { pc = AT_NEXT; goto out; }
	left -= 4;
	I_IS(0, DM(V_NTH));
	I_ADD(0, 1);
	DM(V_NTH) = (uint16_t)A.i[0];

band:
	if (left < 38) { pc = AT_BAND; goto out; }
	c->ay0.u = DM(V_END);
	ar = sub_ar(A.i[6] & 0xffff, c->ay0.u, &f);
	if (IS_EQ(f)) { left -= 4, pc = GO_DONE; goto out; }
	c->si.u = DM(V_BANK);
	data_write(0x3000, DM(V_CODE_BANK));
	ar = RD16(A.i[6]); I_ADD(6, 5);
	data_write(0x3000, c->si.u);
	c->ay0.u = 0x7f;
	ar &= 0x7f;
	c->af.u = (uint16_t)sub_af(ar, 0x7f, &f);
	if (IS_EQ(f)) { left -= 13, pc = GO_DONE; goto out; }
	DM(V_WIDE) = (uint16_t)(ar >> 6);
	data_write(V_CODING, ar);
	x = ar >> 6;
	M_IS(3, DM(V_NTH));
	I_AT(0, V_COUNTS, 3);
	M_IS(6, RD16(A.i[0])); I_ADD(0, 0);
	if (x)
	{
		M_IS(2, 2);
		c->si.u = (uint16_t)A.m[6];
		M_IS(6, (uint32_t)c->si.u >> 1);
		left -= 13 + 11 + 4 + 10;
	}
	else
	{
		M_IS(2, 1);
		left -= 13 + 11 + 2 + 10;
	}
	c->si.u = DM(V_VOICE);
	SR32 = (uint32_t)c->si.u << 4;
	M_IS(3, SR0);
	I_AT(0, V_LEVELS, 3);
	M_IS(3, DM(V_NTH));
	I_ADD(0, 3);
	ar = RD16(A.i[0]); I_ADD(0, 0);
	f = F_NZ(ar);
	if (IS_EQ(f)) { pc = 0x8e5; goto out; }

coding:
	if (left < 30) { pc = AT_CODING; goto out; }
	DM(V_HOW) = (uint16_t)ar;
	SR0 = (uint16_t)data_read(V_CODING);
	ar = RD16(V_FIRST);
	f = F_NZ(ar);
	left -= 5;
	if (IS_EQ(f))
	{
		ar = DM(V_NTH);
		c->af.u = (uint16_t)sub_af(ar, 3, &f);
		if (IS_LT(f))
		{
			M_IS(3, ar);
			I_AT(0, V_THREE, 3);
			x = RD16(A.i[0]); I_ADD(0, 0);
			ar = add_ar(RD16(V_CODING), x, &f);
			data_write(V_CODING, ar);
			c->ay0.u = V_LOW;
			left -= 4 + 9 + 12;
		}
		else
		{
			c->af.u = (uint16_t)sub_af(ar, 6, &f);
			c->ay0.u = IS_LT(f) ? 0x320 : 0x330;
			left -= 4 + 3 + (IS_LT(f) ? 2 : 1) + 12;
		}
		I_IS(0, add_ar(DM(V_HOW), c->ay0.u, &f));
		x = RD16(A.i[0]); I_ADD(0, 0);
		c->ay0.u = c->si.u = (uint16_t)x;
		SR32 = x >> 8;
		DM(V_HOW) = SR0;
		c->ax0.u = 0xff;
		c->ay1.u = (uint16_t)data_read(V_CODING);
		ar = add_ar(x & 0xff, c->ay1.u, &f);
		SR0 = (uint16_t)ar;
	}

width:
	if (left < 37) { pc = AT_WIDTH; goto out; }
	left -= 18;
	x = SR0;
	I_IS(0, (x & 3) + V_SCALES);
	c->si.u = (uint16_t)data_read(A.i[0]); I_ADD(0, 0);
	x = x << 10 & 0xffff;
	x >>= 12;
	c->se.s = (int8_t)sub_ar(x, 15, &f);
	SR32 = shl(c->si.u, c->se.s);
	c->my0.u = SR0;
	I_IS(2, V_VALUES);
	ar = DM(V_HOW);
	c->ay1.u = 6;
	c->af.u = (uint16_t)sub_af(ar, 6, &f);
	if (!IS_EQ(f) && !IS_LT(f)) { pc = GO_EXACT; goto out; }
	left -= 19;
	c->si.u = DM(V_BANK);
	data_write(0x3000, c->si.u);
	M_IS(3, DM(V_HOW));
	I_AT(0, V_BITS, 3);
	DM(V_LEN) = (uint16_t)data_read(A.i[0]); I_ADD(0, 0);
	c->se.s = (int8_t)sub_ar((uint32_t)A.m[3] & 0xffff, 1, &f);
	SR32 = shl(1, c->se.s);
	DM(V_HALF) = SR0;
	c->mr.mrx.mr0.u = 3;
	data_write(0x3000, 3);
	ar = (uint32_t)A.m[3] & 0xffff;
	c->ay0.u = 3;
	c->af.u = (uint16_t)sub_af(ar, 3, &f);
	if (!IS_EQ(f) && !IS_LT(f)) goto long_codes;

short_codes:
	if (left < 17) { pc = AT_SHORT; goto out; }
	left -= 17;
	I_AT(0, V_TABLES, 3);
	c->si.u = (uint16_t)data_read(A.i[0]); I_ADD(0, 0);
	DM(V_TABLE) = c->si.u;
	pc = 0x943;
	goto table;

long_codes:
	if (left < 30) { pc = AT_LONG; goto out; }
	left -= 30;
	A.pc = AT_LONG + 1;
	pc_stack_push();
	SR32 = ((uint32_t)A.m[3] & 0xffff) << 1;
	M_IS(3, SR0);
	I_AT(0, 0x2000, 3);
	SR32 = RD16(A.i[0]) << 8; I_ADD(0, 1);
	SR32 |= data_read(A.i[0]) & 0xff; I_ADD(0, 1);
	M_IS(3, SR0);
	I_AT(0, 0x2000, 3);
	DM(V_TABLE) = (uint16_t)A.i[0];
	pc_stack_pop();
	pc = GO_LONG;

table:
	write_reg1(1, DM(V_WORDS));
	write_reg1(9, 2);
	c->ay1.u = 0x10;
	c->ax0.u = 8;
	c->se.s = (int8_t)DM(V_SHIFT);
	c->ay0.u = DM(V_LEN);
	c->mr.mrx.mr2.s = (int8_t)sub_ar(c->ay0.u, 0x10, &f);
	I_IS(4, DM(V_FROM));
	ar = (uint16_t)c->se.s;
	c->si.u = (uint16_t)data_read(A.i[1]); modify_address(1, 1);
	cntr_stack_push(), A.cntr = (uint32_t)A.m[6] & 0x3fff;
	goto out;

after:
	if (left < 10) { pc = AT_AFTER; goto out; }
	left -= 10;
	modify_address(1, 1);
	DM(V_WORDS) = (uint16_t)A.i[1];
	DM(V_SHIFT) = (uint16_t)ar;
	DM(V_FROM) = (uint16_t)A.i[4];
	c->si.u = DM(V_BANK);
	data_write(0x3000, c->si.u);
	write_reg1(9, 0);
	I_IS(2, V_VALUES);
	cntr_stack_push(), A.cntr = (uint32_t)A.m[6] & 0x3fff;
	pc = GO_MIX;
	goto out;

levels:
	if (left < 6) { pc = AT_LEVELS; goto out; }
	left -= 6;
	I_IS(2, V_TREE);
	c->ax0.u = (uint16_t)data_read(A.i[2]); I_ADD(2, 0);
	c->ax1.u = 0xff;
	c->ay1.u = 0x10;
	write_reg1(1, DM(V_WORDS));
	c->ay0.u = 1;

level:
	/* a bit at a time along the tree of the levels' code */
	for (;;)
	{
		if (left < 17) { pc = AT_LEVEL; goto out; }
		I_IS(0, V_SHIFT);
		A.pc = AT_LEVEL + 2;
		pc_stack_push();
		ar = add_ar(DM(V_SHIFT), c->ay0.u, &f); I_ADD(0, 0);
		c->si.u = (uint16_t)data_read(A.i[1]); modify_address(1, 0);
		c->se.s = (int8_t)ar;
		data_write(A.i[0], ar); I_ADD(0, 0);
		SR32 = shl(c->si.u, c->se.s);
		c->mr.mrx.mr1.u = c->sr.srx.sr1.u, c->mr.mrx.mr2.s = (int16_t)(c->sr.srx.sr1.s >> 15);
		ar = sub_ar(ar, c->ay1.u, &f);
		left -= 8;
		if (!IS_LT(f)) { pc = GO_WORD; goto out; }      /* the word is used up */
		ar = (uint32_t)c->mr.mrx.mr1.u & c->ay0.u;
		pc_stack_pop();
		if (!ar) modify_address(2, 1), left -= 4;
		else
		{
			M_IS(3, c->ax0.u);
			I_ADD(2, 3);
			left -= 6;
		}
		c->ax0.u = (uint16_t)data_read(A.i[2]); I_ADD(2, 0);
		ar = c->ax0.u;
		f = F_NZ(ar);
		left -= 3;
		if (ar & 0x8000) break;
	}
	if (left < 19) { pc = GO_LAST; goto out; }
	c->ay0.u = c->ax1.u;
	ar &= c->ay0.u;
	c->ay0.u = 0x1e;
	c->af.u = (uint16_t)sub_af(ar, 0x1e, &f);
	left -= 5;
	if (!IS_EQ(f) && !IS_LT(f)) { pc = GO_HIGH; goto out; }
	c->ay0.u = 15;
	ar = sub_ar(ar, 15, &f);
	c->si.u = DM(V_VOICE);
	SR32 = (uint32_t)c->si.u << 4;
	M_IS(3, SR0);
	I_AT(0, V_LEVELS, 3);
	M_IS(3, DM(V_NTH));
	I_ADD(0, 3);
	c->ay0.u = (uint16_t)data_read(A.i[0]); I_ADD(0, 0);
	ar = add_ar(ar, c->ay0.u, &f);
	data_write(A.i[0], ar); I_ADD(0, 0);
	left -= 3 + 11;
	pc_stack_pop();
	pc = A.pc;

out:
	c->ar.u = (uint16_t)ar;
	A.astat = (A.astat & ~FLAGS4) | f;
	A.pc = pc;
	A.icount = left;
}
