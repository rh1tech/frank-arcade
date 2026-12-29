/*
 * frank-arcade — the 68000's state as plain words (m68k_state.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "m68k_state.h"

#include "m68kcpu.h"

void m68k_state_get(uint32_t s[M68K_STATE_WORDS]) {
    for (int i = 0; i < 16; i++) s[i] = m68k_get_reg(NULL, (m68k_register_t)(M68K_REG_D0 + i));
    s[16] = m68k_get_reg(NULL, M68K_REG_PC);
    s[17] = m68k_get_reg(NULL, M68K_REG_SR);
    s[18] = m68k_get_reg(NULL, M68K_REG_USP);
    s[19] = m68k_get_reg(NULL, M68K_REG_ISP);
    s[20] = CPU_STOPPED;
    s[21] = CPU_INT_LEVEL;
    s[22] = m68ki_cpu.nmi_pending;
    s[23] = 0;
}

void m68k_state_set(const uint32_t s[M68K_STATE_WORDS]) {
    CPU_INT_LEVEL = 0;   /* no interrupt taken on the way */
    m68ki_cpu.nmi_pending = 0;
    m68k_set_reg(M68K_REG_SR, s[17] | 0x2700);
    m68k_set_reg(M68K_REG_SR, s[17]);
    m68k_set_reg(M68K_REG_USP, s[18]);
    m68k_set_reg(M68K_REG_ISP, s[19]);
    for (int i = 0; i < 16; i++) m68k_set_reg((m68k_register_t)(M68K_REG_D0 + i), s[i]);
    m68k_set_reg(M68K_REG_PC, s[16]);
    CPU_STOPPED = s[20];
    CPU_INT_LEVEL = s[21];
    m68ki_cpu.nmi_pending = s[22];
}
