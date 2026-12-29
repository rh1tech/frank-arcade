// license:BSD-3-Clause
// copyright-holders:Aaron Giles
/* ADSP-2105, from MAME's adsp2100 (see adsp2105.c) */
#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "machines/machine.h"

// 16-bit registers that can be loaded signed or unsigned
typedef union {
    uint16_t  u;
    int16_t   s;
} adsp_reg16;

// the SHIFT result register is 32 bits
typedef union {
    struct { adsp_reg16 sr0, sr1; } srx;
    uint32_t sr;
} adsp_shift;

// the MAC result register is 40 bits
typedef union {
    struct { adsp_reg16 mr0, mr1, mr2, mrzero; } mrx;
    struct { uint32_t mr0, mr1; } mry;
    uint64_t mr;
} adsp_mac;

// core registers which are replicated
typedef struct {
    // ALU registers
    adsp_reg16  ax0, ax1;
    adsp_reg16  ay0, ay1;
    adsp_reg16  ar;
    adsp_reg16  af;

    // MAC registers
    adsp_reg16  mx0, mx1;
    adsp_reg16  my0, my1;
    adsp_mac    mr;
    adsp_reg16  mf;

    // SHIFT registers
    adsp_reg16  si;
    adsp_reg16  se;
    adsp_reg16  sb;
    adsp_shift  sr;

    // dummy registers
    adsp_reg16  zero;
} adsp_core_t;

enum { PC_STACK_DEPTH = 16, CNTR_STACK_DEPTH = 4, STAT_STACK_DEPTH = 4, LOOP_STACK_DEPTH = 4 };

typedef struct {
    uint32_t pc, loop, loop_condition, cntr;
    uint32_t astat, sstat, mstat, mstat_prev, astat_clear, idle;
    adsp_core_t core;
    uint32_t i[8];
    int32_t m[8];
    uint32_t l[8], lmask[8], base[8];
    uint8_t px;
    uint32_t loop_stack[LOOP_STACK_DEPTH], cntr_stack[CNTR_STACK_DEPTH], pc_stack[PC_STACK_DEPTH];
    uint16_t stat_stack[STAT_STACK_DEPTH][3];
    int32_t pc_sp, cntr_sp, stat_sp, loop_sp;
    uint8_t flagout, flagin, fl0, fl1, fl2, icntl;
    uint16_t imask, ifc;
    uint8_t irq_state[6], irq_latch[6];
    int icount;
    adsp_core_t alt;
    /* not state */
    int16_t *read0_ptr[16];
    uint32_t *read1_ptr[16], *read2_ptr[16];
    void *alu_xregs[8], *alu_yregs[4], *mac_xregs[8], *mac_yregs[4], *shift_xregs[8];
    uint8_t condition_table[0x1000];
} adsp2105_t;

extern adsp2105_t adsp;
#define ADSP_STATE_BYTES offsetof(adsp2105_t, read0_ptr)

/* dcs.c's: the program memory (24 bits a word) and the data memory */
extern uint32_t adsp_pgm[0x1000], adsp_pgm_high[0x1000];   /* the upper half: hardly used */
extern uint16_t adsp_dm[0x800];                             /* the chip's own data memory */
extern uint16_t *const adsp_iram;    /* 3800-39ff */
#define ADSP_PGM(a) ((a) < 0x1000 ? &adsp_pgm[a] : &adsp_pgm_high[(a) - 0x1000])
void adsp_word_write(uint32_t a, uint32_t v);
void adsp_unmark(void);       /* the program memory is new */
uint32_t adsp_data_read(uint32_t a);
void adsp_data_write(uint32_t a, uint32_t v);
void adsp_sport_tx(int port, uint32_t v);
void adsp_timer_enable(bool on);

enum { ADSP_IRQ1 = 1, ADSP_IRQ2 = 2, ADSP_TIMER = 5 };

void adsp_init(void);
void adsp_reset(void);
void adsp_irq(int line, bool on);
void adsp_run(void);          /* adsp.icount cycles; idle: none */
#ifdef ADSP_PROFILE
void adsp_profile(uint32_t pc);
#endif
