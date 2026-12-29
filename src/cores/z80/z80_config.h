/*
 * frank-arcade: z80-core's options (Z80_CONFIG_H; the assembler reads it too)
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef ARC_Z80_CONFIG_H
#define ARC_Z80_CONFIG_H

/* 2 KB pages: a machine fills the tables; a hole (NULL) takes a call */
#define Z80_PAGE_SHIFT  11
#define Z80_PAGE_HOLES  1
#define Z80_PAGE_TABLE  arc_z80_rpage
#define Z80_READ_TABLE  arc_z80_rpage
#define Z80_WRITE_TABLE arc_z80_wpage
#ifdef ARC_Z80_SPLIT                    /* the opcodes decrypted another way than the rest */
#define Z80_OPCODE_TABLE arc_z80_opage
#endif
#define Z80_LIVE        1
#define Z80_SMALL       1               /* 10 KB less SRAM */
#define Z80_READ        arc_z80_cb_read
#define Z80_FETCH       arc_z80_cb_read
#define Z80_OPERAND     arc_z80_cb_read
#define Z80_WRITE       arc_z80_cb_write
#define Z80_IN          arc_z80_cb_in
#define Z80_OUT         arc_z80_cb_out
#define Z80_IFF         arc_z80_cb_iff
#ifdef PICO_ON_DEVICE
#define Z80_FAST        __attribute__((section(".time_critical.z80c")))
#endif

#endif
