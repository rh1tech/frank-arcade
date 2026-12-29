// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/*
 * ADSP-2105, from MAME's adsp2100 (Aaron Giles) as plain C: made from its
 * sources, without the family's other chips. The memory is dcs.c's.
 * Changes for frank-arcade: (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 */
#ifdef WOLF_GAME
#include WOLF_GAME
#endif
#include "adsp2105.h"

#include <string.h>

#pragma GCC diagnostic ignored "-Wsign-compare"

adsp2105_t adsp;
#define A adsp

typedef adsp_core_t adsp_core;

enum { SSFLAG = 0x80, MVFLAG = 0x40, QFLAG = 0x20, SFLAG = 0x10, CFLAG = 0x08, VFLAG = 0x04, NFLAG = 0x02, ZFLAG = 0x01 };
enum { ADSP2101_IRQ0, ADSP2101_IRQ1, ADSP2101_IRQ2, ADSP2101_SPORT0_RX, ADSP2101_SPORT0_TX, ADSP2101_TIMER };

#define BIT_1(x, n) (((x) >> (n)) & 1)
#define BIT_W(x, n, w) (((x) >> (n)) & ((1u << (w)) - 1))
#define BIT_PICK(a, b, c, f, ...) f
#define BIT(...) BIT_PICK(__VA_ARGS__, BIT_W, BIT_1, 0)(__VA_ARGS__)
#define sext(v, n) ((int32_t)((uint32_t)(v) << (32 - (n))) >> (32 - (n)))
static inline int clz32(uint32_t v) { return v ? __builtin_clz(v) : 32; }

static inline uint32_t data_read(uint32_t a)
{
	if (a < 0x800) return adsp_dm[a];
	if (a < 0x1000) return adsp_pgm[a] >> 8 & 0xffff;   /* the program's memory, as data */
	return adsp_data_read(a);
}
static inline void data_write(uint32_t a, uint32_t v) { if (a < 0x800) adsp_dm[a] = (uint16_t)v; else adsp_data_write(a, v & 0xffff); }
static void loop_scan(uint32_t at);
static void loop_run(uint32_t k);
static inline void pgm_changed(uint32_t a);
static inline uint32_t program_read(uint32_t a) { return *ADSP_PGM(a & 0x1fff); }
static inline void program_write(uint32_t a, uint32_t v) { a &= 0x1fff, pgm_changed(a), *ADSP_PGM(a) = v & 0xffffff; }
static inline uint32_t opcode_read(uint32_t pc)
{
	if (__builtin_expect(pc < 0x1000, 1)) return adsp_pgm[pc];
	return *ADSP_PGM(pc & 0x1fff);
}

static void check_irqs(void);

/* a circular buffer of l words starts at a multiple of the power of two that holds it */
static inline uint32_t length_mask(uint32_t l) { return l <= 1 ? 0x3fff : 0x3fff & ~((2u << (31 - __builtin_clz(l - 1))) - 1); }
static inline uint32_t reverse14(uint32_t i)
{
#ifdef __arm__
	__asm__("rbit %0, %1" : "=r"(i) : "r"(i));
	return i >> 18;
#else
	uint32_t r = 0;
	for (int k = 0; k < 14; k++) r |= (i >> k & 1) << (13 - k);
	return r;
#endif
}
// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/*===========================================================================
    ASTAT -- ALU/MAC status register
===========================================================================*/

// extracts flags
#define GET_SS          (A.astat & SSFLAG)
#define GET_MV          (A.astat & MVFLAG)
#define GET_Q           (A.astat &  QFLAG)
#define GET_S           (A.astat &  SFLAG)
#define GET_C           (A.astat &  CFLAG)
#define GET_V           (A.astat &  VFLAG)
#define GET_N           (A.astat &  NFLAG)
#define GET_Z           (A.astat &  ZFLAG)

// clears flags
#define CLR_SS          (A.astat &= ~SSFLAG)
#define CLR_MV          (A.astat &= ~MVFLAG)
#define CLR_Q           (A.astat &=  ~QFLAG)
#define CLR_S           (A.astat &=  ~SFLAG)
#define CLR_C           (A.astat &=  ~CFLAG)
#define CLR_V           (A.astat &=  ~VFLAG)
#define CLR_N           (A.astat &=  ~NFLAG)
#define CLR_Z           (A.astat &=  ~ZFLAG)

// sets flags
#define SET_SS          (A.astat |= SSFLAG)
#define SET_MV          (A.astat |= MVFLAG)
#define SET_Q           (A.astat |=  QFLAG)
#define SET_S           (A.astat |=  SFLAG)
#define SET_C           (A.astat |=  CFLAG)
#define SET_V           (A.astat |=  VFLAG)
#define SET_Z           (A.astat |=  ZFLAG)
#define SET_N           (A.astat |=  NFLAG)

// flag clearing; must be done before setting
#define CLR_FLAGS       (A.astat &= A.astat_clear)

// compute flags
#define CALC_Z(r)       (A.astat |= ((r & 0xffff) == 0))
#define CALC_N(r)       (A.astat |= (r >> 14) & 0x02)
#define CALC_V(s,d,r)   (A.astat |= ((s ^ d ^ r ^ (r >> 1)) >> 13) & 0x04)
#define CALC_C(r)       (A.astat |= (r >> 13) & 0x08)
#define CALC_C_SUB(r)   (A.astat |= (~r >> 13) & 0x08)
#define CALC_NZ(r)      CLR_FLAGS; CALC_N(r); CALC_Z(r)
#define CALC_NZV(s,d,r) CLR_FLAGS; CALC_N(r); CALC_Z(r); CALC_V(s,d,r)
#define CALC_NZVC(s,d,r) CLR_FLAGS; CALC_N(r); CALC_Z(r); CALC_V(s,d,r); CALC_C(r)
#define CALC_NZVC_SUB(s,d,r) CLR_FLAGS; CALC_N(r); CALC_Z(r); CALC_V(s,d,r); CALC_C_SUB(r)




/*===========================================================================
    MSTAT -- ALU/MAC control register
===========================================================================*/

// flag definitions
enum
{
	MSTAT_BANK      = 0x01,             // register bank select
	MSTAT_REVERSE   = 0x02,             // bit-reverse addressing enable (DAG1)
	MSTAT_STICKYV   = 0x04,             // sticky ALU overflow enable
	MSTAT_SATURATE  = 0x08,             // AR saturation mode enable
	MSTAT_INTEGER   = 0x10,             // MAC result placement; 0=fractional, 1=integer
	MSTAT_TIMER     = 0x20,             // timer enable
	MSTAT_GOMODE    = 0x40              // go mode enable
};

// you must call this in order to change MSTAT
static inline void update_mstat(void)
{
	if ((A.mstat ^ A.mstat_prev) & MSTAT_BANK)
	{
		adsp_core temp = A.core;
		A.core = A.alt;
		A.alt = temp;
	}
	if ((A.mstat ^ A.mstat_prev) & MSTAT_TIMER)
	{
		adsp_timer_enable((A.mstat & MSTAT_TIMER) != 0);
	}
	if (A.mstat & MSTAT_STICKYV)
		A.astat_clear = ~(CFLAG | NFLAG | ZFLAG);
	else
		A.astat_clear = ~(CFLAG | VFLAG | NFLAG | ZFLAG);
	A.mstat_prev = A.mstat;
}


/*===========================================================================
    SSTAT -- stack status register
===========================================================================*/

// flag definitions
enum
{
	PC_EMPTY        = 0x01,            // PC stack empty
	PC_OVER         = 0x02,            // PC stack overflow
	COUNT_EMPTY     = 0x04,            // count stack empty
	COUNT_OVER      = 0x08,            // count stack overflow
	STATUS_EMPTY    = 0x10,            // status stack empty
	STATUS_OVER     = 0x20,            // status stack overflow
	LOOP_EMPTY      = 0x40,            // loop stack empty
	LOOP_OVER       = 0x80             // loop stack overflow
};


/*===========================================================================
    PC stack handlers
===========================================================================*/

static inline uint32_t pc_stack_top(void)
{
	if (A.pc_sp > 0)
		return A.pc_stack[A.pc_sp - 1];
	else
		return A.pc_stack[0];
}

static inline void pc_stack_push(void)
{
	if (A.pc_sp < PC_STACK_DEPTH)
	{
		A.pc_stack[A.pc_sp] = A.pc;
		A.pc_sp++;
		A.sstat &= ~PC_EMPTY;
	}
	else
		A.sstat |= PC_OVER;
}

static inline void pc_stack_push_val(uint32_t val)
{
	if (A.pc_sp < PC_STACK_DEPTH)
	{
		A.pc_stack[A.pc_sp] = val;
		A.pc_sp++;
		A.sstat &= ~PC_EMPTY;
	}
	else
		A.sstat |= PC_OVER;
}

static inline void pc_stack_pop(void)
{
	if (A.pc_sp > 0)
	{
		A.pc_sp--;
		if (A.pc_sp == 0)
			A.sstat |= PC_EMPTY;
	}
	A.pc = A.pc_stack[A.pc_sp];
}

static inline uint32_t pc_stack_pop_val(void)
{
	if (A.pc_sp > 0)
	{
		A.pc_sp--;
		if (A.pc_sp == 0)
			A.sstat |= PC_EMPTY;
	}
	return A.pc_stack[A.pc_sp];
}


/*===========================================================================
    CNTR stack handlers
===========================================================================*/

static inline void cntr_stack_push(void)
{
	if (A.cntr_sp < CNTR_STACK_DEPTH)
	{
		A.cntr_stack[A.cntr_sp] = A.cntr;
		A.cntr_sp++;
		A.sstat &= ~COUNT_EMPTY;
	}
	else
		A.sstat |= COUNT_OVER;
}

static inline void cntr_stack_pop(void)
{
	if (A.cntr_sp > 0)
	{
		A.cntr_sp--;
		if (A.cntr_sp == 0)
			A.sstat |= COUNT_EMPTY;
	}
	A.cntr = A.cntr_stack[A.cntr_sp];
}


/*===========================================================================
    LOOP stack handlers
===========================================================================*/

static inline void loop_stack_push(uint32_t value)
{
	if (A.loop_sp < LOOP_STACK_DEPTH)
	{
		A.loop_stack[A.loop_sp] = value;
		A.loop_sp++;
		A.loop = value >> 4;
		A.loop_condition = value & 15;
		A.sstat &= ~LOOP_EMPTY;
	}
	else
		A.sstat |= LOOP_OVER;
}

static inline void loop_stack_pop(void)
{
	if (A.loop_sp > 0)
	{
		A.loop_sp--;
		if (A.loop_sp == 0)
		{
			A.loop = 0xffff;
			A.loop_condition = 0;
			A.sstat |= LOOP_EMPTY;
		}
		else
		{
			A.loop = A.loop_stack[A.loop_sp - 1] >> 4;
			A.loop_condition = A.loop_stack[A.loop_sp - 1] & 15;
		}
	}
}


/*===========================================================================
    STAT stack handlers
===========================================================================*/

static inline void stat_stack_push(void)
{
	if (A.stat_sp < STAT_STACK_DEPTH)
	{
		A.stat_stack[A.stat_sp][0] = A.mstat;
		A.stat_stack[A.stat_sp][1] = A.imask;
		A.stat_stack[A.stat_sp][2] = A.astat;
		A.stat_sp++;
		A.sstat &= ~STATUS_EMPTY;
	}
	else
		A.sstat |= STATUS_OVER;
}

static inline void stat_stack_pop(void)
{
	if (A.stat_sp > 0)
	{
		A.stat_sp--;
		if (A.stat_sp == 0)
			A.sstat |= STATUS_EMPTY;
	}
	A.mstat = A.stat_stack[A.stat_sp][0];
	update_mstat();
	A.imask = A.stat_stack[A.stat_sp][1];
	A.astat = A.stat_stack[A.stat_sp][2];
	check_irqs();
}



/*===========================================================================
    condition code checking
===========================================================================*/

// gcc doesn't want to inline this, so we use a macro
#define condition(c) (((c) != 14) ? (A.condition_table[((c) << 8) | A.astat]) : slow_condition())


static int ARC_HOT("adsp") slow_condition(void)
{
	if ((int32_t)--A.cntr > 0)
		return 1;
	else
	{
		cntr_stack_pop();
		return 0;
	}
}



/*===========================================================================
    register writing
===========================================================================*/

static inline void update_i(int which)
{
	A.base[which] = A.i[which] & A.lmask[which];
}

static inline void update_l(int which)
{
	A.lmask[which] = length_mask(A.l[which] & 0x3fff);
	A.base[which] = A.i[which] & A.lmask[which];
}


static void ARC_HOT("adsp") write_reg0_any(int regnum, int32_t val)
{
	switch (regnum)
	{
		case 0x00:  A.core.ax0.s = val;                 break;
		case 0x01:  A.core.ax1.s = val;                 break;
		case 0x02:  A.core.mx0.s = val;                 break;
		case 0x03:  A.core.mx1.s = val;                 break;
		case 0x04:  A.core.ay0.s = val;                 break;
		case 0x05:  A.core.ay1.s = val;                 break;
		case 0x06:  A.core.my0.s = val;                 break;
		case 0x07:  A.core.my1.s = val;                 break;
		case 0x08:  A.core.si.s = val;                  break;
		case 0x09:  A.core.se.s = (int8_t)val;          break;
		case 0x0a:  A.core.ar.s = val;                  break;
		case 0x0b:  A.core.mr.mrx.mr0.s = val;          break;
		case 0x0c:  A.core.mr.mrx.mr1.s = val; A.core.mr.mrx.mr2.s = (int16_t)val >> 15;  break;
		case 0x0d:  A.core.mr.mrx.mr2.s = (int8_t)val;  break;
		case 0x0e:  A.core.sr.srx.sr0.s = val;          break;
		case 0x0f:  A.core.sr.srx.sr1.s = val;          break;
	}
}

/* most are a word stored; SE, MR1 and MR2 are extended */
static inline __attribute__((always_inline)) void write_reg0(int regnum, int32_t val)
{
	if (0x3200 >> regnum & 1) write_reg0_any(regnum, val);
	else *A.read0_ptr[regnum] = (int16_t)val;
}

static void ARC_HOT("adsp") write_reg1(int regnum, int32_t val)
{
	int index = regnum & 3;
	switch (regnum >> 2)
	{
		case 0:
			A.i[index] = val & 0x3fff;
			update_i(index);
			break;

		case 1:
			A.m[index] = sext(val, 14);
			break;

		case 2:
			A.l[index] = val & 0x3fff;
			update_l(index);
			break;

		case 3:
			break;
	}
}

static void ARC_HOT("adsp") write_reg2(int regnum, int32_t val)
{
	int index = 4 + (regnum & 3);
	switch (regnum >> 2)
	{
		case 0:
			A.i[index] = val & 0x3fff;
			update_i(index);
			break;

		case 1:
			A.m[index] = sext(val, 14);
			break;

		case 2:
			A.l[index] = val & 0x3fff;
			update_l(index);
			break;

		case 3:
			break;
	}
}

static void write_reg3(int regnum, int32_t val)
{
	switch (regnum)
	{
		case 0x00:  A.astat = val & 0x00ff;                         break;
		case 0x01:  A.mstat = val & 0x7f; update_mstat();   break;
		case 0x03:  A.imask = val & 0x3f; check_irqs();     break;
		case 0x04:  A.icntl = val & 0x001f; check_irqs();           break;
		case 0x05:  cntr_stack_push(); A.cntr = val & 0x3fff;       break;
		case 0x06:  A.core.sb.s = sext(val, 5);               break;
		case 0x07:  A.px = val;                                     break;
		case 0x09:  adsp_sport_tx(0, val);    break;
		case 0x0b:  adsp_sport_tx(1, val);    break;
		case 0x0c:
			A.ifc = val;
			{
				// clear timer
				if (BIT(val, 1)) A.irq_latch[ADSP2101_IRQ0] = 0;
				if (BIT(val, 2)) A.irq_latch[ADSP2101_IRQ1] = 0;
				if (BIT(val, 3)) A.irq_latch[ADSP2101_SPORT0_RX] = 0;
				if (BIT(val, 4)) A.irq_latch[ADSP2101_SPORT0_TX] = 0;
				if (BIT(val, 5)) A.irq_latch[ADSP2101_IRQ2] = 0;
				// set timer
				if (BIT(val, 7)) A.irq_latch[ADSP2101_IRQ0] = 1;
				if (BIT(val, 8)) A.irq_latch[ADSP2101_IRQ1] = 1;
				if (BIT(val, 9)) A.irq_latch[ADSP2101_SPORT0_RX] = 1;
				if (BIT(val, 10)) A.irq_latch[ADSP2101_SPORT0_TX] = 1;
				if (BIT(val, 11)) A.irq_latch[ADSP2101_IRQ2] = 1;
			}
			check_irqs();
			break;
		case 0x0d:  A.cntr = val & 0x3fff;              break;
		case 0x0f:  pc_stack_push_val(val & 0x3fff);    break;
		default: break;
	}
}




/*===========================================================================
    register reading
===========================================================================*/

static inline __attribute__((always_inline)) int32_t read_reg0(int regnum)
{
	return *A.read0_ptr[regnum];
}

static inline int32_t read_reg1(int regnum)
{
	int32_t ret = *A.read1_ptr[regnum];

	return ret;
}

static inline int32_t read_reg2(int regnum)
{
	return *A.read2_ptr[regnum];
}

static int32_t ARC_HOT("adsp") read_reg3(int regnum)
{
	switch (regnum)
	{
		case 0x00:  return A.astat;
		case 0x01:  return A.mstat;
		case 0x02:  return A.sstat;
		case 0x03:  return A.imask;
		case 0x04:  return A.icntl;
		case 0x05:  return A.cntr;
		case 0x06:  return A.core.sb.s;
		case 0x07:  return A.px;
		case 0x08:  return 0;
		case 0x0a:  return 0;
		case 0x0f:  return pc_stack_pop_val();
		default: return 0;
	}
}



/*===========================================================================
    Modulus addressing logic
===========================================================================*/

static inline void modify_address(uint32_t ireg, uint32_t mreg)
{
	uint32_t base = A.base[ireg];
	uint32_t i = A.i[ireg];
	uint32_t l = A.l[ireg];

	i = (i + A.m[mreg]) & 0x3fff;
	if (i < base) i += l;
	else if (i >= base + l) i -= l;
	A.i[ireg] = i;
}



/*===========================================================================
    Data memory accessors
===========================================================================*/

static void ARC_HOT("adsp") data_write_dag1(uint32_t op, int32_t val)
{
	uint32_t ireg = BIT(op, 2, 2);
	uint32_t mreg = BIT(op, 0, 2);
	uint32_t base = A.base[ireg];
	uint32_t i = A.i[ireg];
	uint32_t l = A.l[ireg];

	if ( A.mstat & MSTAT_REVERSE )
	{
		uint32_t ir = reverse14(i);
		data_write(ir, val);
	}
	else
		data_write(i, val);

	i = (i + A.m[mreg]) & 0x3fff;
	if (i < base) i += l;
	else if (i >= base + l) i -= l;

	A.i[ireg] = i;
}


static uint32_t ARC_HOT("adsp") data_read_dag1(uint32_t op)
{
	uint32_t ireg = BIT(op, 2, 2);
	uint32_t mreg = BIT(op, 0, 2);
	uint32_t base = A.base[ireg];
	uint32_t i = A.i[ireg];
	uint32_t l = A.l[ireg];
	uint32_t res;

	if (A.mstat & MSTAT_REVERSE)
	{
		uint32_t ir = reverse14(i);
		res = data_read(ir);
	}
	else
		res = data_read(i);

	i = (i + A.m[mreg]) & 0x3fff;
	if (i < base) i += l;
	else if (i >= base + l) i -= l;
	A.i[ireg] = i;

	return res;
}

static void ARC_HOT("adsp") data_write_dag2(uint32_t op, int32_t val)
{
	uint32_t ireg = 4 + BIT(op, 2, 2);
	uint32_t mreg = 4 + BIT(op, 0, 2);
	uint32_t base = A.base[ireg];
	uint32_t i = A.i[ireg];
	uint32_t l = A.l[ireg];

	data_write(i, val);

	i = (i + A.m[mreg]) & 0x3fff;
	if (i < base) i += l;
	else if (i >= base + l) i -= l;
	A.i[ireg] = i;
}


static uint32_t ARC_HOT("adsp") data_read_dag2(uint32_t op)
{
	uint32_t ireg = 4 + BIT(op, 2, 2);
	uint32_t mreg = 4 + BIT(op, 0, 2);
	uint32_t base = A.base[ireg];
	uint32_t i = A.i[ireg];
	uint32_t l = A.l[ireg];

	uint32_t res = data_read(i);

	i = (i + A.m[mreg]) & 0x3fff;
	if (i < base) i += l;
	else if (i >= base + l) i -= l;
	A.i[ireg] = i;

	return res;
}

/*===========================================================================
    Program memory accessors
===========================================================================*/

static void ARC_HOT("adsp") pgm_write_dag2(uint32_t op, int32_t val)
{
	uint32_t ireg = 4 + BIT(op, 2, 2);
	uint32_t mreg = 4 + BIT(op, 0, 2);
	uint32_t base = A.base[ireg];
	uint32_t i = A.i[ireg];
	uint32_t l = A.l[ireg];

	program_write(i, (val << 8) | A.px);

	i = (i + A.m[mreg]) & 0x3fff;
	if (i < base) i += l;
	else if (i >= base + l) i -= l;
	A.i[ireg] = i;
}


static uint32_t ARC_HOT("adsp") pgm_read_dag2(uint32_t op)
{
	uint32_t ireg = 4 + BIT(op, 2, 2);
	uint32_t mreg = 4 + BIT(op, 0, 2);
	uint32_t base = A.base[ireg];
	uint32_t i = A.i[ireg];
	uint32_t l = A.l[ireg];
	uint32_t res;

	res = program_read(i);
	A.px = res;
	res >>= 8;

	i = (i + A.m[mreg]) & 0x3fff;
	if (i < base) i += l;
	else if (i >= base + l) i -= l;
	A.i[ireg] = i;

	return res;
}



/*===========================================================================
    register reading
===========================================================================*/

#define ALU_GETXREG_UNSIGNED(x) (*(uint16_t *)A.alu_xregs[x])
#define ALU_GETYREG_UNSIGNED(y) (*(uint16_t *)A.alu_yregs[y])

#define MAC_GETXREG_UNSIGNED(x) (*(uint16_t *)A.mac_xregs[x])
#define MAC_GETXREG_SIGNED(x)   (*( int16_t *)A.mac_xregs[x])
#define MAC_GETYREG_UNSIGNED(y) (*(uint16_t *)A.mac_yregs[y])
#define MAC_GETYREG_SIGNED(y)   (*( int16_t *)A.mac_yregs[y])

#define SHIFT_GETXREG_UNSIGNED(x) (*(uint16_t *)A.shift_xregs[x])
#define SHIFT_GETXREG_SIGNED(x)   (*( int16_t *)A.shift_xregs[x])



/*===========================================================================
    ALU operations (result in AR)
===========================================================================*/

static void ARC_HOT("adsp") alu_op_ar(uint32_t op)
{
	int32_t xop = BIT(op, 8, 3);
	int32_t yop = BIT(op, 11, 2);
	int32_t res;

	switch (BIT(op, 13, 4))  //JB
	{
		case 0x00:
			// Y                Clear when y = 0
			res = ALU_GETYREG_UNSIGNED(yop);
			CALC_NZ(res);
			break;
		case 0x01:
			// Y + 1            PASS 1 when y = 0
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop + 1;
			CALC_NZ(res);
			if (yop == 0x7fff) SET_V;
			else if (yop == 0xffff) SET_C;
			break;
		case 0x02:
			// X + Y + C
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			yop += GET_C >> 3;
			res = xop + yop;
			CALC_NZVC(xop, yop, res);
			break;
		case 0x03:
			// X + Y            X when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop + yop;
			CALC_NZVC(xop, yop, res);
			break;
		case 0x04:
			// NOT Y
			res = ALU_GETYREG_UNSIGNED(yop) ^ 0xffff;
			CALC_NZ(res);
			break;
		case 0x05:
			// -Y
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = -yop;
			CALC_NZ(res);
			if (yop == 0x8000) SET_V;
			if (yop == 0x0000) SET_C;
			break;
		case 0x06:
			// X - Y + C - 1    X + C - 1 when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop - yop + (GET_C >> 3) - 1;
			CALC_NZVC_SUB(xop, yop, res);
			break;
		case 0x07:
			// X - Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop - yop;
			CALC_NZVC_SUB(xop, yop, res);
			break;
		case 0x08:
			// Y - 1            PASS -1 when y = 0
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop - 1;
			CALC_NZ(res);
			if (yop == 0x8000) SET_V;
			else if (yop == 0x0000) SET_C;
			break;
		case 0x09:
			// Y - X            -X when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop - xop;
			CALC_NZVC_SUB(yop, xop, res);
			break;
		case 0x0a:
			// Y - X + C - 1    -X + C - 1 when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop - xop + (GET_C >> 3) - 1;
			CALC_NZVC_SUB(yop, xop, res);
			break;
		case 0x0b:
			// NOT X
			res = ALU_GETXREG_UNSIGNED(xop) ^ 0xffff;
			CALC_NZ(res);
			break;
		case 0x0c:
			// X AND Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop & yop;
			CALC_NZ(res);
			break;
		case 0x0d:
			// X OR Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop | yop;
			CALC_NZ(res);
			break;
		case 0x0e:
			// X XOR Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop ^ yop;
			CALC_NZ(res);
			break;
		case 0x0f:
			// ABS X
			xop = ALU_GETXREG_UNSIGNED(xop);
			res = (xop & 0x8000) ? -xop : xop;
			CLR_FLAGS;
			CLR_S;
			if (xop == 0) SET_Z;
			if (xop == 0x8000) SET_N, SET_V;
			if (xop & 0x8000) SET_S;
			break;
		default:
			res = 0;    // just to keep the compiler happy
			break;
	}

	// saturate
	if ((A.mstat & MSTAT_SATURATE) && GET_V) res = GET_C ? -32768 : 32767;

	// set the final value
	A.core.ar.u = res;
}



/*===========================================================================
    ALU operations (result in AR, constant yop)
===========================================================================*/




/*===========================================================================
    ALU operations (result in AF)
===========================================================================*/

static void ARC_HOT("adsp") alu_op_af(uint32_t op)
{
	int32_t xop = BIT(op, 8, 3);
	int32_t yop = BIT(op, 11, 2);
	int32_t res;

	switch (BIT(op, 13, 4))  //JB
	{
		case 0x00:
			// Y                Clear when y = 0
			res = ALU_GETYREG_UNSIGNED(yop);
			CALC_NZ(res);
			break;
		case 0x01:
			// Y + 1            PASS 1 when y = 0
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop + 1;
			CALC_NZ(res);
			if (yop == 0x7fff) SET_V;
			else if (yop == 0xffff) SET_C;
			break;
		case 0x02:
			// X + Y + C
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			yop += GET_C >> 3;
			res = xop + yop;
			CALC_NZVC(xop, yop, res);
			break;
		case 0x03:
			// X + Y            X when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop + yop;
			CALC_NZVC(xop, yop, res);
			break;
		case 0x04:
			// NOT Y
			res = ALU_GETYREG_UNSIGNED(yop) ^ 0xffff;
			CALC_NZ(res);
			break;
		case 0x05:
			// -Y
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = -yop;
			CALC_NZ(res);
			if (yop == 0x8000) SET_V;
			if (yop == 0x0000) SET_C;
			break;
		case 0x06:
			// X - Y + C - 1    X + C - 1 when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop - yop + (GET_C >> 3) - 1;
			CALC_NZVC_SUB(xop, yop, res);
			break;
		case 0x07:
			// X - Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop - yop;
			CALC_NZVC_SUB(xop, yop, res);
			break;
		case 0x08:
			// Y - 1            PASS -1 when y = 0
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop - 1;
			CALC_NZ(res);
			if (yop == 0x8000) SET_V;
			else if (yop == 0x0000) SET_C;
			break;
		case 0x09:
			// Y - X            -X when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop - xop;
			CALC_NZVC_SUB(yop, xop, res);
			break;
		case 0x0a:
			// Y - X + C - 1    -X + C - 1 when y = 0
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = yop - xop + (GET_C >> 3) - 1;
			CALC_NZVC_SUB(yop, xop, res);
			break;
		case 0x0b:
			// NOT X
			res = ALU_GETXREG_UNSIGNED(xop) ^ 0xffff;
			CALC_NZ(res);
			break;
		case 0x0c:
			// X AND Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop & yop;
			CALC_NZ(res);
			break;
		case 0x0d:
			// X OR Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop | yop;
			CALC_NZ(res);
			break;
		case 0x0e:
			// X XOR Y
			xop = ALU_GETXREG_UNSIGNED(xop);
			yop = ALU_GETYREG_UNSIGNED(yop);
			res = xop ^ yop;
			CALC_NZ(res);
			break;
		case 0x0f:
			// ABS X
			xop = ALU_GETXREG_UNSIGNED(xop);
			res = (xop & 0x8000) ? -xop : xop;
			CLR_FLAGS;
			CLR_S;
			if (xop == 0) SET_Z;
			if (xop == 0x8000) SET_N, SET_V;
			if (xop & 0x8000) SET_S;
			break;
		default:
			res = 0;    // just to keep the compiler happy
			break;
	}

	// set the final value
	A.core.af.u = res;
}



/*===========================================================================
    ALU operations (result in AF, constant yop)
===========================================================================*/




/*===========================================================================
    ALU operations (no result)
===========================================================================*/




/*===========================================================================
    MAC operations (result in MR)
===========================================================================*/

static void ARC_HOT("adsp") mac_op_mr(uint32_t op)
{
	int8_t shift = (A.mstat & MSTAT_INTEGER) ? 0 : 1;
	int32_t xop = BIT(op, 8, 3);
	int32_t yop = BIT(op, 11, 2);
	int32_t temp;
	int64_t res;

	switch (BIT(op, 13, 4))  //JB
	{
		case 0x00:
			// no-op
			return;
		case 0x01:
			// X * Y (RND)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
#if 0
			if ((res & 0xffff) == 0x8000) res &= ~((uint64_t)0x10000);
			else res += (res & 0x8000) << 1;
#else
			temp &= 0xffff;
			res += 0x8000;
			if ( temp == 0x8000 )
				res &= ~((uint64_t)0x10000);
#endif
			break;
		case 0x02:
			// MR + X * Y (RND)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
#if 0
			if ((res & 0xffff) == 0x8000) res &= ~((uint64_t)0x10000);
			else res += (res & 0x8000) << 1;
#else
			temp &= 0xffff;
			res += 0x8000;
			if ( temp == 0x8000 )
				res &= ~((uint64_t)0x10000);
#endif
			break;
		case 0x03:
			// MR - X * Y (RND)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
#if 0
			if ((res & 0xffff) == 0x8000) res &= ~((uint64_t)0x10000);
			else res += (res & 0x8000) << 1;
#else
			temp &= 0xffff;
			res += 0x8000;
			if ( temp == 0x8000 )
				res &= ~((uint64_t)0x10000);
#endif
			break;
		case 0x04:
			// X * Y (SS)       Clear when y = 0
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x05:
			// X * Y (SU)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x06:
			// X * Y (US)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x07:
			// X * Y (UU)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x08:
			// MR + X * Y (SS)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x09:
			// MR + X * Y (SU)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x0a:
			// MR + X * Y (US)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x0b:
			// MR + X * Y (UU)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x0c:
			// MR - X * Y (SS)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		case 0x0d:
			// MR - X * Y (SU)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		case 0x0e:
			// MR - X * Y (US)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		case 0x0f:
			// MR - X * Y (UU)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		default:
			res = 0;    // just to keep the compiler happy
			break;
	}

	// set the final value
	temp = BIT(res, 31, 9);
	CLR_MV;
	if (temp != 0x000 && temp != 0x1ff) SET_MV;
	A.core.mr.mr = res;
}



/*===========================================================================
    MAC operations (result in MR, yop == xop)
===========================================================================*/




/*===========================================================================
    MAC operations (result in MF)
===========================================================================*/

static void ARC_HOT("adsp") mac_op_mf(uint32_t op)
{
	int8_t shift = (A.mstat & MSTAT_INTEGER) ? 0 : 1;
	int32_t xop = BIT(op, 8, 3);
	int32_t yop = BIT(op, 11, 2);
	int32_t temp;
	int64_t res;

	switch (BIT(op, 13, 4))  //JB
	{
		case 0x00:
			// no-op
			return;
		case 0x01:
			// X * Y (RND)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
#if 0
			if ((res & 0xffff) == 0x8000) res &= ~((uint64_t)0x10000);
			else res += (res & 0x8000) << 1;
#else
			temp &= 0xffff;
			res += 0x8000;
			if ( temp == 0x8000 )
				res &= ~((uint64_t)0x10000);
#endif
			break;
		case 0x02:
			// MR + X * Y (RND)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
#if 0
			if ((res & 0xffff) == 0x8000) res &= ~((uint64_t)0x10000);
			else res += (res & 0x8000) << 1;
#else
			temp &= 0xffff;
			res += 0x8000;
			if ( temp == 0x8000 )
				res &= ~((uint64_t)0x10000);
#endif
			break;
		case 0x03:
			// MR - X * Y (RND)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
#if 0
			if ((res & 0xffff) == 0x8000) res &= ~((uint64_t)0x10000);
			else res += (res & 0x8000) << 1;
#else
			temp &= 0xffff;
			res += 0x8000;
			if ( temp == 0x8000 )
				res &= ~((uint64_t)0x10000);
#endif
			break;
		case 0x04:
			// X * Y (SS)       Clear when y = 0
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x05:
			// X * Y (SU)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x06:
			// X * Y (US)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x07:
			// X * Y (UU)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = (int64_t)temp;
			break;
		case 0x08:
			// MR + X * Y (SS)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x09:
			// MR + X * Y (SU)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x0a:
			// MR + X * Y (US)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x0b:
			// MR + X * Y (UU)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr + (int64_t)temp;
			break;
		case 0x0c:
			// MR - X * Y (SS)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		case 0x0d:
			// MR - X * Y (SU)
			xop = MAC_GETXREG_SIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		case 0x0e:
			// MR - X * Y (US)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_SIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		case 0x0f:
			// MR - X * Y (UU)
			xop = MAC_GETXREG_UNSIGNED(xop);
			yop = MAC_GETYREG_UNSIGNED(yop);
			temp = (xop * yop) << shift;
			res = A.core.mr.mr - (int64_t)temp;
			break;
		default:
			res = 0;    // just to keep the compiler happy
			break;
	}

	// set the final value
	A.core.mf.u = (uint32_t)res >> 16;
}



/*===========================================================================
    MAC operations (result in MF, yop == xop)
===========================================================================*/




/*===========================================================================
    SHIFT operations (result in SR/SE/SB)
===========================================================================*/

static void ARC_HOT("adsp") shift_op(uint32_t op)
{
	int8_t sc = A.core.se.s;
	int32_t xop = BIT(op, 8, 3);
	uint32_t res;

	switch (BIT(op, 11, 4))  //JB
	{
		case 0x00:
			// LSHIFT (HI)
			xop = SHIFT_GETXREG_UNSIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? ((uint32_t)xop >> -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x01:
			// LSHIFT (HI, OR)
			xop = SHIFT_GETXREG_UNSIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? ((uint32_t)xop >> -sc) : 0;
			A.core.sr.sr |= res;
			break;
		case 0x02:
			// LSHIFT (LO)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x03:
			// LSHIFT (LO, OR)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : 0;
			A.core.sr.sr |= res;
			break;
		case 0x04:
			// ASHIFT (HI)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr = res;
			break;
		case 0x05:
			// ASHIFT (HI, OR)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr |= res;
			break;
		case 0x06:
			// ASHIFT (LO)
			xop = SHIFT_GETXREG_SIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr = res;
			break;
		case 0x07:
			// ASHIFT (LO, OR)
			xop = SHIFT_GETXREG_SIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr |= res;
			break;
		case 0x08:
			// NORM (HI)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0)
			{
				xop = ((uint32_t)xop >> 1) | ((A.astat & CFLAG) << 28);
				res = xop >> (sc - 1);
			}
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x09:
			// NORM (HI, OR)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0)
			{
				xop = ((uint32_t)xop >> 1) | ((A.astat & CFLAG) << 28);
				res = xop >> (sc - 1);
			}
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr |= res;
			break;
		case 0x0a:
			// NORM (LO)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop >> sc) : 0;
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x0b:
			// NORM (LO, OR)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop >> sc) : 0;
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr |= res;
			break;
		case 0x0c:
			// EXP (HI)
			xop = SHIFT_GETXREG_SIGNED(xop);
			if (xop < 0)
			{
				SET_SS;
				res = clz32(~(uint32_t)xop) - 16 - 1;
			}
			else
			{
				CLR_SS;
				res = clz32((uint32_t)(xop)) - 16 - 1;
			}
			A.core.se.s = -res;
			break;
		case 0x0d:
			// EXP (HIX)
			xop = SHIFT_GETXREG_SIGNED(xop);
			if (GET_V)
			{
				A.core.se.s = 1;
				if (xop < 0) CLR_SS;
				else SET_SS;
			}
			else
			{
				if (xop < 0)
				{
					SET_SS;
					res = clz32(~(uint32_t)xop) - 16 - 1;
				}
				else
				{
					CLR_SS;
					res = clz32((uint32_t)(xop)) - 16 - 1;
				}
				A.core.se.s = -res;
			}
			break;
		case 0x0e:
			// EXP (LO)
			if (A.core.se.s == -15)
			{
				xop = SHIFT_GETXREG_SIGNED(xop);
				res = clz32((uint32_t)((GET_SS ? ~xop : xop) & 0xffff)) - 1;
				A.core.se.s = -res;
			}
			break;
		case 0x0f:
			// EXPADJ
			xop = SHIFT_GETXREG_SIGNED(xop);
			res = clz32((uint32_t)((xop < 0) ? ~xop : xop)) - 16 - 1;
			if (res < -A.core.sb.s)
				A.core.sb.s = -res;
			break;
	}
}



/*===========================================================================
    Immediate SHIFT operations (result in SR/SE/SB)
===========================================================================*/

static void ARC_HOT("adsp") shift_op_imm(uint32_t op)
{
	int8_t sc = (int8_t)op;
	int32_t xop = BIT(op, 8, 3);
	uint32_t res;

	switch (BIT(op, 11, 4))  //JB
	{
		case 0x00:
			// LSHIFT (HI)
			xop = SHIFT_GETXREG_UNSIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? ((uint32_t)xop >> -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x01:
			// LSHIFT (HI, OR)
			xop = SHIFT_GETXREG_UNSIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? ((uint32_t)xop >> -sc) : 0;
			A.core.sr.sr |= res;
			break;
		case 0x02:
			// LSHIFT (LO)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x03:
			// LSHIFT (LO, OR)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : 0;
			A.core.sr.sr |= res;
			break;
		case 0x04:
			// ASHIFT (HI)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr = res;
			break;
		case 0x05:
			// ASHIFT (HI, OR)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr |= res;
			break;
		case 0x06:
			// ASHIFT (LO)
			xop = SHIFT_GETXREG_SIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr = res;
			break;
		case 0x07:
			// ASHIFT (LO, OR)
			xop = SHIFT_GETXREG_SIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop << sc) : 0;
			else res = (sc > -32) ? (xop >> -sc) : (xop >> 31);
			A.core.sr.sr |= res;
			break;
		case 0x08:
			// NORM (HI)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0)
			{
				xop = ((uint32_t)xop >> 1) | ((A.astat & CFLAG) << 28);
				res = xop >> (sc - 1);
			}
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x09:
			// NORM (HI, OR)
			xop = SHIFT_GETXREG_SIGNED(xop) << 16;
			if (sc > 0)
			{
				xop = ((uint32_t)xop >> 1) | ((A.astat & CFLAG) << 28);
				res = xop >> (sc - 1);
			}
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr |= res;
			break;
		case 0x0a:
			// NORM (LO)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop >> sc) : 0;
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr = res;
			break;
		case 0x0b:
			// NORM (LO, OR)
			xop = SHIFT_GETXREG_UNSIGNED(xop);
			if (sc > 0) res = (sc < 32) ? (xop >> sc) : 0;
			else res = (sc > -32) ? (xop << -sc) : 0;
			A.core.sr.sr |= res;
			break;
	}
}

static bool generate_irq(int which, int indx)
{
	// skip if masked
	if (!(A.imask & (0x20 >> indx)))
		return false;

	// clear the latch
	A.irq_latch[which] = 0;

	// push the PC and the status
	pc_stack_push();
	stat_stack_push();

	// vector to location & stop idling
	A.pc = 0x04 + indx * 4;
	A.idle = 0;

	// mask other interrupts based on the nesting bit
	if (A.icntl & 0x10) A.imask &= ~(0x3f >> indx);
	else A.imask &= ~0x3f;

	return true;
}

static void ARC_HOT("adsp") check_irqs(void)
{
	uint8_t check;

	// check IRQ2
	check = (A.icntl & 4) ? A.irq_latch[ADSP2101_IRQ2] : A.irq_state[ADSP2101_IRQ2];
	if (check && generate_irq(ADSP2101_IRQ2, 0))
		return;

	// check SPORT0 transmit
	check = A.irq_latch[ADSP2101_SPORT0_TX];
	if (check && generate_irq(ADSP2101_SPORT0_TX, 1))
		return;

	// check SPORT0 receive
	check = A.irq_latch[ADSP2101_SPORT0_RX];
	if (check && generate_irq(ADSP2101_SPORT0_RX, 2))
		return;

	// check IRQ1/SPORT1 transmit
	check = (A.icntl & 2) ? A.irq_latch[ADSP2101_IRQ1] : A.irq_state[ADSP2101_IRQ1];
	if (check && generate_irq(ADSP2101_IRQ1, 3))
		return;

	// check IRQ0/SPORT1 receive
	check = (A.icntl & 1) ? A.irq_latch[ADSP2101_IRQ0] : A.irq_state[ADSP2101_IRQ0];
	if (check && generate_irq(ADSP2101_IRQ0, 4))
		return;

	// check timer
	check = A.irq_latch[ADSP2101_TIMER];
	if (check && generate_irq(ADSP2101_TIMER, 5))
		return;
}

#include "adsp2105_loops.inc"

#ifdef ADSP_CHECK
/* on the computer: each native loop against the interpreter, everything they leave compared */
#include <stdio.h>
#include "dcs.h"
static bool checking;
static void loop_checked(uint32_t k)
{
	static uint8_t was[2][0x20000];
	machine_block_t b[16];
	const int n = dcs_blocks(b), ic = A.icount;
	if (checking) return;
	uint8_t *p = was[0];
	for (int i = 0; i < n; i++) memcpy(p, b[i].p, b[i].n), p += b[i].n;
	const uint32_t from = A.pc;
	loop_run(k);
	const int used = ic - A.icount;
	if (!used) return;
	p = was[1];
	for (int i = 0; i < n; i++) memcpy(p, b[i].p, b[i].n), p += b[i].n;
	p = was[0];
	for (int i = 0; i < n; i++) memcpy(b[i].p, p, b[i].n), p += b[i].n;
	checking = true;
	A.icount = used;
	const uint32_t mask = A.imask;
	A.imask = 0;
	adsp_run();
	A.imask = (uint16_t)mask;
	A.icount += ic - used;
	checking = false;
	p = was[1];
	static int told;
	for (int i = 0; i < n; p += b[i++].n)
		for (uint32_t o = 0; o < b[i].n; o++)
			if (((uint8_t *)b[i].p)[o] != p[o] && !(i == 2 && o % 4 == 3) && told < 40)   /* (the marks) */
				told++, printf("loop %d at %04x, %d instructions: block %d + %u: %02x, not %02x\n", k < 0x40 ? loops[k - 1].id : (int)k, from, used, i, o, p[o], ((uint8_t *)b[i].p)[o]);
}
#define loop_run loop_checked
#endif

static void create_tables(void)
{
	// initialize the condition table
	for (int i = 0; i < 0x100; i++)
	{
		int az = ((i & ZFLAG) != 0);
		int an = ((i & NFLAG) != 0);
		int av = ((i & VFLAG) != 0);
		int ac = ((i & CFLAG) != 0);
		int mv = ((i & MVFLAG) != 0);
		int as = ((i & SFLAG) != 0);

		A.condition_table[i | 0x000] = az;
		A.condition_table[i | 0x100] = !az;
		A.condition_table[i | 0x200] = !((an ^ av) | az);
		A.condition_table[i | 0x300] = (an ^ av) | az;
		A.condition_table[i | 0x400] = an ^ av;
		A.condition_table[i | 0x500] = !(an ^ av);
		A.condition_table[i | 0x600] = av;
		A.condition_table[i | 0x700] = !av;
		A.condition_table[i | 0x800] = ac;
		A.condition_table[i | 0x900] = !ac;
		A.condition_table[i | 0xa00] = as;
		A.condition_table[i | 0xb00] = !as;
		A.condition_table[i | 0xc00] = mv;
		A.condition_table[i | 0xd00] = !mv;
		A.condition_table[i | 0xf00] = 1;
	}
}

/* function 0: none, only the move beside it */
#define MAC_MR(op) do { if (op & 0x1e000) mac_op_mr(op); } while (0)
#define MAC_MF(op) do { if (op & 0x1e000) mac_op_mf(op); } while (0)

void ARC_HOT("adsp") adsp_run(void)
{
	check_irqs();
	if (A.idle)
	{
		A.icount = 0;
		return;
	}

	uint32_t waiting = ~0u;
	do
	{
		const uint32_t ppc = A.pc;
		bool top = false;       /* a loop's first word is next, or where a jump goes */
#ifdef ADSP_PROFILE
		adsp_profile(A.pc);
#endif

		// instruction fetch
		uint32_t op = opcode_read(ppc);

		// advance to the next instruction
		if (ppc != A.loop)
			A.pc = ppc + 1;

		// handle looping
		else
		{
			// condition not met, keep looping
			if (condition(A.loop_condition))
				A.pc = pc_stack_top(), top = true;

			// condition met; pop the PC and loop stacks and fall through
			else
			{
				loop_stack_pop();
				pc_stack_pop_val();
				A.pc++;
			}
		}

		// parse the instruction
		uint32_t temp;
		switch (BIT(op, 16, 8))
		{
			case 0x00:
				// 00000000 00000000 00000000  NOP
				break;
			case 0x01:
				// 00000001 0xxxxxxx xxxxxxxx  dst = IO(x)
				// 00000001 1xxxxxxx xxxxxxxx  IO(x) = dst
				// ADSP-218x only
				break;
			case 0x02:
				// 00000010 0000xxxx xxxxxxxx  modify flag out
				// 00000010 10000000 00000000  idle
				// 00000010 10000000 0000xxxx  idle (n)
				if (BIT(op, 15))
				{
					A.idle = 1;
					A.icount = 0;
				}
				else
				{
					if (condition(BIT(op, 0, 4)))
					{
						if (BIT(op, 5)) A.flagout = 0;
						if (BIT(op, 4)) A.flagout ^= 1;
						if (1)
						{
							if (BIT(op, 7)) A.fl0 = 0;
							if (BIT(op, 6)) A.fl0 ^= 1;
							if (BIT(op, 9)) A.fl1 = 0;
							if (BIT(op, 8)) A.fl1 ^= 1;
							if (BIT(op, 11)) A.fl2 = 0;
							if (BIT(op, 10)) A.fl2 ^= 1;
						}
					}
				}
				break;
			case 0x03:
				// 00000011 xxxxxxxx xxxxxxxx  call or jump on flag in
				if (BIT(op, 1) ? A.flagin : !A.flagin)
				{
					if (BIT(op, 0))
						pc_stack_push();
					A.pc = BIT(op, 4, 12) | BIT(op, 2, 2) << 12;
				}
				break;
			case 0x04:
				// 00000100 00000000 000xxxxx  stack control
				if (BIT(op, 4)) pc_stack_pop_val();
				if (BIT(op, 3)) loop_stack_pop();
				if (BIT(op, 2)) cntr_stack_pop();
				if (BIT(op, 1))
				{
					if (BIT(op, 0)) stat_stack_pop();
					else stat_stack_push();
				}
				break;
			case 0x05:
				// 00000101 00000000 00000000  saturate MR
				if (GET_MV)
				{
					if (A.core.mr.mrx.mr2.u & 0x80)
						A.core.mr.mrx.mr2.u = 0xffff, A.core.mr.mrx.mr1.u = 0x8000, A.core.mr.mrx.mr0.u = 0x0000;
					else
						A.core.mr.mrx.mr2.u = 0x0000, A.core.mr.mrx.mr1.u = 0x7fff, A.core.mr.mrx.mr0.u = 0xffff;
				}
				break;
			case 0x06:
				// 00000110 000xxxxx 00000000  DIVS
				{
					int xop = BIT(op, 8, 3);
					int yop = BIT(op, 11, 2);

					xop = ALU_GETXREG_UNSIGNED(xop);
					yop = ALU_GETYREG_UNSIGNED(yop);

					temp = xop ^ yop;
					A.astat = (A.astat & ~QFLAG) | ((temp >> 10) & QFLAG);
					A.core.af.u = (yop << 1) | (A.core.ay0.u >> 15);
					A.core.ay0.u = (A.core.ay0.u << 1) | (temp >> 15);
				}
				break;
			case 0x07:
				// 00000111 00010xxx 00000000  DIVQ
				{
					int xop = BIT(op, 8, 3);
					int res;

					xop = ALU_GETXREG_UNSIGNED(xop);

					if (GET_Q)
						res = A.core.af.u + xop;
					else
						res = A.core.af.u - xop;

					temp = res ^ xop;
					A.astat = (A.astat & ~QFLAG) | ((temp >> 10) & QFLAG);
					A.core.af.u = (res << 1) | (A.core.ay0.u >> 15);
					A.core.ay0.u = (A.core.ay0.u << 1) | ((~temp >> 15) & 0x0001);
				}
				break;
			case 0x08:
				// 00001000 00000000 0000xxxx  reserved
				break;
			case 0x09:
				// 00001001 00000000 000xxxxx  modify address register
				temp = BIT(op, 2, 3);
				modify_address(temp, (temp & 4) | (op & 3));
				break;
			case 0x0a:
				// 00001010 00000000 000xxxxx  conditional return
				if (condition(BIT(op, 0, 4)))
				{
					pc_stack_pop();
					top = true;

					// RTI case
					if (BIT(op, 4))
						stat_stack_pop();
				}
				break;
			case 0x0b:
				// 00001011 00000000 xxxxxxxx  conditional jump (indirect address)
				if (condition(BIT(op, 0, 4)))
				{
					if (BIT(op, 4))
						pc_stack_push();
					A.pc = A.i[4 + BIT(op, 6, 2)] & 0x3fff;
				}
				break;
			case 0x0c:
				// 00001100 xxxxxxxx xxxxxxxx  mode control
				if (1)
				{
					if (BIT(op, 3)) A.mstat = BIT(op, 2) ? (A.mstat | MSTAT_GOMODE) : (A.mstat & ~MSTAT_GOMODE);
					if (BIT(op, 13)) A.mstat = BIT(op, 12) ? (A.mstat | MSTAT_INTEGER) : (A.mstat & ~MSTAT_INTEGER);
					if (BIT(op, 15)) A.mstat = BIT(op, 14) ? (A.mstat | MSTAT_TIMER) : (A.mstat & ~MSTAT_TIMER);
				}
				if (BIT(op, 5)) A.mstat = BIT(op, 4) ? (A.mstat | MSTAT_BANK) : (A.mstat & ~MSTAT_BANK);
				if (BIT(op, 7)) A.mstat = BIT(op, 6) ? (A.mstat | MSTAT_REVERSE) : (A.mstat & ~MSTAT_REVERSE);
				if (BIT(op, 9)) A.mstat = BIT(op, 8) ? (A.mstat | MSTAT_STICKYV) : (A.mstat & ~MSTAT_STICKYV);
				if (BIT(op, 11)) A.mstat = BIT(op, 10) ? (A.mstat | MSTAT_SATURATE) : (A.mstat & ~MSTAT_SATURATE);
				update_mstat();
				break;
			case 0x0d:
				// 00001101 0000xxxx xxxxxxxx  internal data move
				switch (BIT(op, 8, 4))
				{
					case 0x00:  write_reg0(BIT(op, 4, 4), read_reg0(BIT(op, 0, 4))); break;
					case 0x01:  write_reg0(BIT(op, 4, 4), read_reg1(BIT(op, 0, 4))); break;
					case 0x02:  write_reg0(BIT(op, 4, 4), read_reg2(BIT(op, 0, 4))); break;
					case 0x03:  write_reg0(BIT(op, 4, 4), read_reg3(BIT(op, 0, 4))); break;
					case 0x04:  write_reg1(BIT(op, 4, 4), read_reg0(BIT(op, 0, 4))); break;
					case 0x05:  write_reg1(BIT(op, 4, 4), read_reg1(BIT(op, 0, 4))); break;
					case 0x06:  write_reg1(BIT(op, 4, 4), read_reg2(BIT(op, 0, 4))); break;
					case 0x07:  write_reg1(BIT(op, 4, 4), read_reg3(BIT(op, 0, 4))); break;
					case 0x08:  write_reg2(BIT(op, 4, 4), read_reg0(BIT(op, 0, 4))); break;
					case 0x09:  write_reg2(BIT(op, 4, 4), read_reg1(BIT(op, 0, 4))); break;
					case 0x0a:  write_reg2(BIT(op, 4, 4), read_reg2(BIT(op, 0, 4))); break;
					case 0x0b:  write_reg2(BIT(op, 4, 4), read_reg3(BIT(op, 0, 4))); break;
					case 0x0c:  write_reg3(BIT(op, 4, 4), read_reg0(BIT(op, 0, 4))); break;
					case 0x0d:  write_reg3(BIT(op, 4, 4), read_reg1(BIT(op, 0, 4))); break;
					case 0x0e:  write_reg3(BIT(op, 4, 4), read_reg2(BIT(op, 0, 4))); break;
					case 0x0f:  write_reg3(BIT(op, 4, 4), read_reg3(BIT(op, 0, 4))); break;
				}
				break;
			case 0x0e:
				// 00001110 0xxxxxxx xxxxxxxx  conditional shift
				if (condition(BIT(op, 0, 4))) shift_op(op);
				break;
			case 0x0f:
				// 00001111 0xxxxxxx xxxxxxxx  shift immediate
				shift_op_imm(op);
				break;
			case 0x10:
				// 00010000 0xxxxxxx xxxxxxxx  shift with internal data register move
				temp = read_reg0(BIT(op, 0, 4));
				// the move reads its source before the shift, as the ALU/MAC forms do
				shift_op(op);
				write_reg0(BIT(op, 4, 4), temp);
				break;
			case 0x11:
				// 00010001 xxxxxxxx xxxxxxxx  shift with pgm memory read/write
				if (BIT(op, 15))
				{
					pgm_write_dag2(op, read_reg0(BIT(op, 4, 4)));
					shift_op(op);
				}
				else
				{
					shift_op(op);
					write_reg0(BIT(op, 4, 4), pgm_read_dag2(op));
				}
				break;
			case 0x12:
				// 00010010 xxxxxxxx xxxxxxxx  shift with data memory read/write DAG1
				if (BIT(op, 15))
				{
					data_write_dag1(op, read_reg0(BIT(op, 4, 4)));
					shift_op(op);
				}
				else
				{
					shift_op(op);
					write_reg0(BIT(op, 4, 4), data_read_dag1(op));
				}
				break;
			case 0x13:
				// 00010011 xxxxxxxx xxxxxxxx  shift with data memory read/write DAG2
				if (BIT(op, 15))
				{
					data_write_dag2(op, read_reg0(BIT(op, 4, 4)));
					shift_op(op);
				}
				else
				{
					shift_op(op);
					write_reg0(BIT(op, 4, 4), data_read_dag2(op));
				}
				break;
			case 0x14: case 0x15: case 0x16: case 0x17:
				// 000101xx xxxxxxxx xxxxxxxx  do until
				loop_stack_push(op & 0x3ffff);
				pc_stack_push();
				if ((op & 15) == 14)
				{
					if (!(op >> 24)) loop_scan(ppc);
					top = true;
				}
				break;
			case 0x18: case 0x19: case 0x1a: case 0x1b:
				// 000110xx xxxxxxxx xxxxxxxx  conditional jump (immediate addr)
				if (condition(BIT(op, 0, 4)))
				{
					A.pc = BIT(op, 4, 14);
					top = true;
					// check for a busy loop
					if (A.pc == ppc)
						A.icount = 0;
					/* DCS waits so: a register copied, compared, a jump back.
					 * Round once without a pause: nothing changes until the next
					 * one, so whole rounds are left out */
					else if (A.pc + 2 == ppc && (*ADSP_PGM(A.pc) & 0xffffff) == 0x0d02a3 && (*ADSP_PGM(A.pc + 1) & 0xffffff) == 0x26e20f)
					{
						if (waiting == A.pc && A.icount > 3)
							A.icount -= (A.icount - 1) / 3 * 3;
						waiting = A.pc;
					}
				}
				break;
			case 0x1c: case 0x1d: case 0x1e: case 0x1f:
				// 000111xx xxxxxxxx xxxxxxxx  conditional call (immediate addr)
				if (condition(BIT(op, 0, 4)))
				{
					pc_stack_push();
					A.pc = BIT(op, 4, 14);
					top = true;
				}
				break;
			case 0x20: case 0x21:
				// 0010000x xxxxxxxx xxxxxxxx  conditional MAC to MR
				if (condition(BIT(op, 0, 4)))
				{
											MAC_MR(op);
				}
				break;
			case 0x22: case 0x23:
				// 0010001x xxxxxxxx xxxxxxxx  conditional ALU to AR
				if (condition(BIT(op, 0, 4)))
				{
											alu_op_ar(op);
				}
				break;
			case 0x24: case 0x25:
				// 0010010x xxxxxxxx xxxxxxxx  conditional MAC to MF
				if (condition(BIT(op, 0, 4)))
				{
											MAC_MF(op);
				}
				break;
			case 0x26: case 0x27:
				// 0010011x xxxxxxxx xxxxxxxx  conditional ALU to AF
				if (condition(BIT(op, 0, 4)))
				{
											alu_op_af(op);
				}
				break;
			case 0x28: case 0x29:
				// 0010100x xxxxxxxx xxxxxxxx  MAC to MR with internal data register move
				temp = read_reg0(BIT(op, 0, 4));
				MAC_MR(op);
				write_reg0(BIT(op, 4, 4), temp);
				break;
			case 0x2a: case 0x2b:
				// 0010101x xxxxxxxx xxxxxxxx  ALU to AR with internal data register move
								{
					temp = read_reg0(BIT(op, 0, 4));
					alu_op_ar(op);
					write_reg0(BIT(op, 4, 4), temp);
				}
				break;
			case 0x2c: case 0x2d:
				// 0010110x xxxxxxxx xxxxxxxx  MAC to MF with internal data register move
				temp = read_reg0(BIT(op, 0, 4));
				MAC_MF(op);
				write_reg0(BIT(op, 4, 4), temp);
				break;
			case 0x2e: case 0x2f:
				// 0010111x xxxxxxxx xxxxxxxx  ALU to AF with internal data register move
				temp = read_reg0(BIT(op, 0, 4));
				alu_op_af(op);
				write_reg0(BIT(op, 4, 4), temp);
				break;
			case 0x30: case 0x31: case 0x32: case 0x33:
				// 001100xx xxxxxxxx xxxxxxxx  load non-data register immediate (group 0)
				write_reg0(BIT(op, 0, 4), sext(op >> 4, 14));
				break;
			case 0x34: case 0x35: case 0x36: case 0x37:
				// 001101xx xxxxxxxx xxxxxxxx  load non-data register immediate (group 1)
				write_reg1(BIT(op, 0, 4), sext(op >> 4, 14));
				break;
			case 0x38: case 0x39: case 0x3a: case 0x3b:
				// 001110xx xxxxxxxx xxxxxxxx  load non-data register immediate (group 2)
				write_reg2(BIT(op, 0, 4), sext(op >> 4, 14));
				break;
			case 0x3c: case 0x3d: case 0x3e: case 0x3f:
				// 001111xx xxxxxxxx xxxxxxxx  load non-data register immediate (group 3)
				write_reg3(BIT(op, 0, 4), sext(op >> 4, 14));
				break;
			case 0x40: case 0x41: case 0x42: case 0x43: case 0x44: case 0x45: case 0x46: case 0x47:
			case 0x48: case 0x49: case 0x4a: case 0x4b: case 0x4c: case 0x4d: case 0x4e: case 0x4f:
				// 0100xxxx xxxxxxxx xxxxxxxx  load data register immediate
				write_reg0(BIT(op, 0, 4), BIT(op, 4, 16));
				break;
			case 0x50: case 0x51:
				// 0101000x xxxxxxxx xxxxxxxx  MAC to MR with pgm memory read
				MAC_MR(op);
				write_reg0(BIT(op, 4, 4), pgm_read_dag2(op));
				break;
			case 0x52: case 0x53:
				// 0101001x xxxxxxxx xxxxxxxx  ALU to AR with pgm memory read
				alu_op_ar(op);
				write_reg0(BIT(op, 4, 4), pgm_read_dag2(op));
				break;
			case 0x54: case 0x55:
				// 0101010x xxxxxxxx xxxxxxxx  MAC to MF with pgm memory read
				MAC_MF(op);
				write_reg0(BIT(op, 4, 4), pgm_read_dag2(op));
				break;
			case 0x56: case 0x57:
				// 0101011x xxxxxxxx xxxxxxxx  ALU to AF with pgm memory read
				alu_op_af(op);
				write_reg0(BIT(op, 4, 4), pgm_read_dag2(op));
				break;
			case 0x58: case 0x59:
				// 0101100x xxxxxxxx xxxxxxxx  MAC to MR with pgm memory write
				pgm_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				MAC_MR(op);
				break;
			case 0x5a: case 0x5b:
				// 0101101x xxxxxxxx xxxxxxxx  ALU to AR with pgm memory write
				pgm_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				alu_op_ar(op);
				break;
			case 0x5c: case 0x5d:
				// 0101110x xxxxxxxx xxxxxxxx  ALU to MR with pgm memory write
				pgm_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				MAC_MF(op);
				break;
			case 0x5e: case 0x5f:
				// 0101111x xxxxxxxx xxxxxxxx  ALU to MF with pgm memory write
				pgm_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				alu_op_af(op);
				break;
			case 0x60: case 0x61:
				// 0110000x xxxxxxxx xxxxxxxx  MAC to MR with data memory read DAG1
				MAC_MR(op);
				write_reg0(BIT(op, 4, 4), data_read_dag1(op));
				break;
			case 0x62: case 0x63:
				// 0110001x xxxxxxxx xxxxxxxx  ALU to AR with data memory read DAG1
				alu_op_ar(op);
				write_reg0(BIT(op, 4, 4), data_read_dag1(op));
				break;
			case 0x64: case 0x65:
				// 0110010x xxxxxxxx xxxxxxxx  MAC to MF with data memory read DAG1
				MAC_MF(op);
				write_reg0(BIT(op, 4, 4), data_read_dag1(op));
				break;
			case 0x66: case 0x67:
				// 0110011x xxxxxxxx xxxxxxxx  ALU to AF with data memory read DAG1
				alu_op_af(op);
				write_reg0(BIT(op, 4, 4), data_read_dag1(op));
				break;
			case 0x68: case 0x69:
				// 0110100x xxxxxxxx xxxxxxxx  MAC to MR with data memory write DAG1
				data_write_dag1(op, read_reg0(BIT(op, 4, 4)));
				MAC_MR(op);
				break;
			case 0x6a: case 0x6b:
				// 0110101x xxxxxxxx xxxxxxxx  ALU to AR with data memory write DAG1
				data_write_dag1(op, read_reg0(BIT(op, 4, 4)));
				alu_op_ar(op);
				break;
			case 0x6c: case 0x6d:
				// 0111110x xxxxxxxx xxxxxxxx  MAC to MF with data memory write DAG1
				data_write_dag1(op, read_reg0(BIT(op, 4, 4)));
				MAC_MF(op);
				break;
			case 0x6e: case 0x6f:
				// 0111111x xxxxxxxx xxxxxxxx  ALU to AF with data memory write DAG1
				data_write_dag1(op, read_reg0(BIT(op, 4, 4)));
				alu_op_af(op);
				break;
			case 0x70: case 0x71:
				// 0111000x xxxxxxxx xxxxxxxx  MAC to MR with data memory read DAG2
				MAC_MR(op);
				write_reg0(BIT(op, 4, 4), data_read_dag2(op));
				break;
			case 0x72: case 0x73:
				// 0111001x xxxxxxxx xxxxxxxx  ALU to AR with data memory read DAG2
				alu_op_ar(op);
				write_reg0(BIT(op, 4, 4), data_read_dag2(op));
				break;
			case 0x74: case 0x75:
				// 0111010x xxxxxxxx xxxxxxxx  MAC to MF with data memory read DAG2
				MAC_MF(op);
				write_reg0(BIT(op, 4, 4), data_read_dag2(op));
				break;
			case 0x76: case 0x77:
				// 0111011x xxxxxxxx xxxxxxxx  ALU to AF with data memory read DAG2
				alu_op_af(op);
				write_reg0(BIT(op, 4, 4), data_read_dag2(op));
				break;
			case 0x78: case 0x79:
				// 0111100x xxxxxxxx xxxxxxxx  MAC to MR with data memory write DAG2
				data_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				MAC_MR(op);
				break;
			case 0x7a: case 0x7b:
				// 0111101x xxxxxxxx xxxxxxxx  ALU to AR with data memory write DAG2
				data_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				alu_op_ar(op);
				break;
			case 0x7c: case 0x7d:
				// 0111110x xxxxxxxx xxxxxxxx  MAC to MF with data memory write DAG2
				data_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				MAC_MF(op);
				break;
			case 0x7e: case 0x7f:
				// 0111111x xxxxxxxx xxxxxxxx  ALU to AF with data memory write DAG2
				data_write_dag2(op, read_reg0(BIT(op, 4, 4)));
				alu_op_af(op);
				break;
			case 0x80: case 0x81: case 0x82: case 0x83:
				// 100000xx xxxxxxxx xxxxxxxx  read data memory (immediate addr) to reg group 0
				write_reg0(BIT(op, 0, 4), data_read(BIT(op, 4, 14)));
				break;
			case 0x84: case 0x85: case 0x86: case 0x87:
				// 100001xx xxxxxxxx xxxxxxxx  read data memory (immediate addr) to reg group 1
				write_reg1(BIT(op, 0, 4), data_read(BIT(op, 4, 14)));
				break;
			case 0x88: case 0x89: case 0x8a: case 0x8b:
				// 100010xx xxxxxxxx xxxxxxxx  read data memory (immediate addr) to reg group 2
				write_reg2(BIT(op, 0, 4), data_read(BIT(op, 4, 14)));
				break;
			case 0x8c: case 0x8d: case 0x8e: case 0x8f:
				// 100011xx xxxxxxxx xxxxxxxx  read data memory (immediate addr) to reg group 3
				write_reg3(BIT(op, 0, 4), data_read(BIT(op, 4, 14)));
				break;
			case 0x90: case 0x91: case 0x92: case 0x93:
				// 1001xxxx xxxxxxxx xxxxxxxx  write data memory (immediate addr) from reg group 0
				data_write(BIT(op, 4, 14), read_reg0(BIT(op, 0, 4)));
				break;
			case 0x94: case 0x95: case 0x96: case 0x97:
				// 1001xxxx xxxxxxxx xxxxxxxx  write data memory (immediate addr) from reg group 1
				data_write(BIT(op, 4, 14), read_reg1(BIT(op, 0, 4)));
				break;
			case 0x98: case 0x99: case 0x9a: case 0x9b:
				// 1001xxxx xxxxxxxx xxxxxxxx  write data memory (immediate addr) from reg group 2
				data_write(BIT(op, 4, 14), read_reg2(BIT(op, 0, 4)));
				break;
			case 0x9c: case 0x9d: case 0x9e: case 0x9f:
				// 1001xxxx xxxxxxxx xxxxxxxx  write data memory (immediate addr) from reg group 3
				data_write(BIT(op, 4, 14), read_reg3(BIT(op, 0, 4)));
				break;
			case 0xa0: case 0xa1: case 0xa2: case 0xa3: case 0xa4: case 0xa5: case 0xa6: case 0xa7:
			case 0xa8: case 0xa9: case 0xaa: case 0xab: case 0xac: case 0xad: case 0xae: case 0xaf:
				// 1010xxxx xxxxxxxx xxxxxxxx  data memory write (immediate) DAG1
				data_write_dag1(op, BIT(op, 4, 16));
				break;
			case 0xb0: case 0xb1: case 0xb2: case 0xb3: case 0xb4: case 0xb5: case 0xb6: case 0xb7:
			case 0xb8: case 0xb9: case 0xba: case 0xbb: case 0xbc: case 0xbd: case 0xbe: case 0xbf:
				// 1011xxxx xxxxxxxx xxxxxxxx  data memory write (immediate) DAG2
				data_write_dag2(op, BIT(op, 4, 16));
				break;
			case 0xc0: case 0xc1:
				// 1100000x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX0 & pgm read to AY0
				MAC_MR(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xc2: case 0xc3:
				// 1100001x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX0 & pgm read to AY0
				alu_op_ar(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xc4: case 0xc5:
				// 1100010x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX1 & pgm read to AY0
				MAC_MR(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xc6: case 0xc7:
				// 1100011x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX1 & pgm read to AY0
				alu_op_ar(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xc8: case 0xc9:
				// 1100100x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX0 & pgm read to AY0
				MAC_MR(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xca: case 0xcb:
				// 1100101x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX0 & pgm read to AY0
				alu_op_ar(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xcc: case 0xcd:
				// 1100110x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX1 & pgm read to AY0
				MAC_MR(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xce: case 0xcf:
				// 1100111x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX1 & pgm read to AY0
				alu_op_ar(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.ay0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xd0: case 0xd1:
				// 1101000x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX0 & pgm read to AY1
				MAC_MR(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xd2: case 0xd3:
				// 1101001x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX0 & pgm read to AY1
				alu_op_ar(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xd4: case 0xd5:
				// 1101010x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX1 & pgm read to AY1
				MAC_MR(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xd6: case 0xd7:
				// 1101011x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX1 & pgm read to AY1
				alu_op_ar(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xd8: case 0xd9:
				// 1101100x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX0 & pgm read to AY1
				MAC_MR(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xda: case 0xdb:
				// 1101101x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX0 & pgm read to AY1
				alu_op_ar(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xdc: case 0xdd:
				// 1101110x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX1 & pgm read to AY1
				MAC_MR(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xde: case 0xdf:
				// 1101111x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX1 & pgm read to AY1
				alu_op_ar(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.ay1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xe0: case 0xe1:
				// 1110000x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX0 & pgm read to MY0
				MAC_MR(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xe2: case 0xe3:
				// 1110001x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX0 & pgm read to MY0
				alu_op_ar(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xe4: case 0xe5:
				// 1110010x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX1 & pgm read to MY0
				MAC_MR(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xe6: case 0xe7:
				// 1110011x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX1 & pgm read to MY0
				alu_op_ar(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xe8: case 0xe9:
				// 1110100x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX0 & pgm read to MY0
				MAC_MR(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xea: case 0xeb:
				// 1110101x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX0 & pgm read to MY0
				alu_op_ar(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xec: case 0xed:
				// 1110110x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX1 & pgm read to MY0
				MAC_MR(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xee: case 0xef:
				// 1110111x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX1 & pgm read to MY0
				alu_op_ar(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.my0.u = pgm_read_dag2(op >> 4);
				break;
			case 0xf0: case 0xf1:
				// 1111000x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX0 & pgm read to MY1
				MAC_MR(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xf2: case 0xf3:
				// 1111001x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX0 & pgm read to MY1
				alu_op_ar(op);
				A.core.ax0.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xf4: case 0xf5:
				// 1111010x xxxxxxxx xxxxxxxx  MAC to MR with data read to AX1 & pgm read to MY1
				MAC_MR(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xf6: case 0xf7:
				// 1111011x xxxxxxxx xxxxxxxx  ALU to AR with data read to AX1 & pgm read to MY1
				alu_op_ar(op);
				A.core.ax1.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xf8: case 0xf9:
				// 1111100x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX0 & pgm read to MY1
				MAC_MR(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xfa: case 0xfb:
				// 1111101x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX0 & pgm read to MY1
				alu_op_ar(op);
				A.core.mx0.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xfc: case 0xfd:
				// 1111110x xxxxxxxx xxxxxxxx  MAC to MR with data read to MX1 & pgm read to MY1
				MAC_MR(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			case 0xfe: case 0xff:
				// 1111111x xxxxxxxx xxxxxxxx  ALU to AR with data read to MX1 & pgm read to MY1
				alu_op_ar(op);
				A.core.mx1.u = data_read_dag1(op);
				A.core.my1.u = pgm_read_dag2(op >> 4);
				break;
			default: __builtin_unreachable();
		}

		A.icount--;
		if (top)
			while (A.icount > 0 && A.pc < 0x1000)
			{
				const uint32_t k = adsp_pgm[A.pc] >> 24 & 0x7f;
				const int was = A.icount;
				if (!k) break;
				loop_run(k);
				if (A.icount == was) break;
			}
	} while (A.icount > 0);
}

void adsp_init(void)
{
	create_tables();
	for (int i = 0; i < 4; i++)
	{
		A.read1_ptr[0 + i] = &A.i[i];
		A.read1_ptr[4 + i] = (uint32_t *)&A.m[i];
		A.read1_ptr[8 + i] = A.read1_ptr[12 + i] = &A.l[i];
		A.read2_ptr[0 + i] = &A.i[4 + i];
		A.read2_ptr[4 + i] = (uint32_t *)&A.m[4 + i];
		A.read2_ptr[8 + i] = A.read2_ptr[12 + i] = &A.l[4 + i];
	}
#define C A.core
	int16_t *r0[16] = {&C.ax0.s, &C.ax1.s, &C.mx0.s, &C.mx1.s, &C.ay0.s, &C.ay1.s, &C.my0.s, &C.my1.s,
		&C.si.s, &C.se.s, &C.ar.s, &C.mr.mrx.mr0.s, &C.mr.mrx.mr1.s, &C.mr.mrx.mr2.s, &C.sr.srx.sr0.s, &C.sr.srx.sr1.s};
	memcpy(A.read0_ptr, r0, sizeof r0);
	void *ax[8] = {&C.ax0, &C.ax1, &C.ar, &C.mr.mrx.mr0, &C.mr.mrx.mr1, &C.mr.mrx.mr2, &C.sr.srx.sr0, &C.sr.srx.sr1};
	void *mx[8] = {&C.mx0, &C.mx1, &C.ar, &C.mr.mrx.mr0, &C.mr.mrx.mr1, &C.mr.mrx.mr2, &C.sr.srx.sr0, &C.sr.srx.sr1};
	void *sx[8] = {&C.si, &C.si, &C.ar, &C.mr.mrx.mr0, &C.mr.mrx.mr1, &C.mr.mrx.mr2, &C.sr.srx.sr0, &C.sr.srx.sr1};
	void *ay[4] = {&C.ay0, &C.ay1, &C.af, &C.zero}, *my[4] = {&C.my0, &C.my1, &C.mf, &C.zero};
	memcpy(A.alu_xregs, ax, sizeof ax); memcpy(A.mac_xregs, mx, sizeof mx); memcpy(A.shift_xregs, sx, sizeof sx);
	memcpy(A.alu_yregs, ay, sizeof ay); memcpy(A.mac_yregs, my, sizeof my);
}

/* registers keep their values, as the chip's */
void adsp_reset(void)
{
	A.core.zero.u = A.alt.zero.u = 0;
	for (int i = 0; i < 4; i++)
	{
		write_reg1(8 + i, A.l[i]); write_reg1(i, A.i[i]);
		write_reg2(8 + i, A.l[4 + i]); write_reg2(i, A.i[4 + i]);
	}
	A.pc = 0;
	A.loop = 0xffff;
	A.loop_condition = 0;
	A.mstat = 0;
	A.sstat = 0x55;
	A.idle = 0;
	update_mstat();
	A.pc_sp = A.cntr_sp = A.stat_sp = A.loop_sp = 0;
	A.flagout = A.flagin = A.fl0 = A.fl1 = A.fl2 = 0;
	A.imask = 0;
	memset(A.irq_state, 0, sizeof A.irq_state);
	memset(A.irq_latch, 0, sizeof A.irq_latch);
}

void ARC_HOT("adsp") adsp_irq(int line, bool on)
{
	if (on && !A.irq_state[line]) A.irq_latch[line] = 1;
	A.irq_state[line] = on;
}
