/*
 * frank-arcade — Motorola's 6809: every documented instruction, its cycles
 * and its interrupts, from the processor's data sheet.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t pc, x, y, u, s;
    uint8_t a, b, dp, cc;
    uint8_t irq, firq, nmi;      /* the lines, 1: asserted; nmi: an edge to take */
    uint8_t waiting;             /* SYNC 1, CWAI 2 */
    uint8_t nmi_armed;           /* S has been loaded */
    int icount;                  /* cycles left of the run; the bus functions may take it down */
} m6809_t;
extern m6809_t m6809;

void m6809_reset(void);
void m6809_run(int cycles);      /* until icount is 0 or below */

/* the machine's */
uint8_t m6809_read(uint16_t a);
void m6809_write(uint16_t a, uint8_t v);
/* where the program is read: the 256 bytes of `a`, or NULL to go by m6809_read */
const uint8_t *m6809_code(uint16_t a);
