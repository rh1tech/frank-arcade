/*
 * frank-arcade — the 6809 (m6809.h).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "m6809.h"

#include "machines/machine.h"

#define HOT ARC_HOT("m6809")

m6809_t m6809;
#define C m6809

enum { F_C = 1, F_V = 2, F_Z = 4, F_N = 8, F_I = 16, F_H = 32, F_F = 64, F_E = 128 };
#define D_() ((uint32_t)C.a << 8 | C.b)
#define SET_D(v) (C.a = (uint8_t)((v) >> 8), C.b = (uint8_t)(v))

/* the cycles of each, less an indexed address's own */
static ARC_HOT_CONST uint8_t cyc[256] = {
    6, 2, 2, 6, 6, 2, 6, 6, 6, 6, 6, 2, 6, 6, 3, 6,  0, 0, 2, 4, 2, 2, 5, 9, 2, 2, 3, 2, 3, 2, 8, 6,
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,  4, 4, 4, 4, 5, 5, 5, 5, 2, 5, 3, 6, 20, 11, 2, 19,
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    6, 2, 2, 6, 6, 2, 6, 6, 6, 6, 6, 2, 6, 6, 3, 6,  7, 2, 2, 7, 7, 2, 7, 7, 7, 7, 7, 2, 7, 7, 4, 7,
    2, 2, 2, 4, 2, 2, 2, 2, 2, 2, 2, 2, 4, 7, 3, 2,  4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 6, 7, 5, 5,
    4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 6, 7, 5, 5,  5, 5, 5, 7, 5, 5, 5, 5, 5, 5, 5, 5, 7, 8, 6, 6,
    2, 2, 2, 4, 2, 2, 2, 2, 2, 2, 2, 2, 3, 2, 3, 2,  4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,
    4, 4, 4, 6, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5,  5, 5, 5, 7, 5, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6,
};

/* the program's page at hand */
static const uint8_t *page;
static uint32_t page_no;

static inline uint32_t rd(uint32_t a) { return m6809_read((uint16_t)a); }
static inline void wr(uint32_t a, uint32_t v) { m6809_write((uint16_t)a, (uint8_t)v); }
static inline uint32_t rd2(uint32_t a) { const uint32_t h = rd(a); return h << 8 | rd(a + 1); }
static inline void wr2(uint32_t a, uint32_t v) { wr(a, v >> 8), wr(a + 1, v); }

static inline uint32_t next(void) {
    const uint32_t pc = C.pc++;
    if (pc >> 8 != page_no) page_no = pc >> 8, page = m6809_code((uint16_t)pc);
    return page ? page[pc & 255] : rd(pc);
}
static inline uint32_t next2(void) { const uint32_t h = next(); return h << 8 | next(); }

static inline void push_s(uint32_t v) { wr(--C.s, v); }
static inline void push_s2(uint32_t v) { push_s(v), push_s(v >> 8); }

/* ---- flags ---- */
#define NZ8(r) (((r) & 0x80) >> 4 | (((r) & 0xff) == 0) << 2)
#define NZ16(r) (((r) & 0x8000) >> 12 | (((r) & 0xffff) == 0) << 2)
static inline void flags(uint32_t mask, uint32_t f) { C.cc = (uint8_t)((C.cc & ~mask) | f); }
static inline uint32_t logic(uint32_t r) { flags(F_N | F_Z | F_V, NZ8(r)); return r & 0xff; }
static inline uint32_t logic16(uint32_t r) { flags(F_N | F_Z | F_V, NZ16(r)); return r & 0xffff; }
static inline uint32_t add8(uint32_t x, uint32_t y, uint32_t c) {
    const uint32_t r = x + y + c;
    flags(F_H | F_N | F_Z | F_V | F_C, NZ8(r) | ((x ^ y ^ r) & 16) << 1 | ((x ^ r) & (y ^ r) & 0x80) >> 6 | (r >> 8 & 1));
    return r & 0xff;
}
static inline uint32_t sub8(uint32_t x, uint32_t y, uint32_t c) {
    const uint32_t r = x - y - c;
    flags(F_N | F_Z | F_V | F_C, NZ8(r) | ((x ^ y) & (x ^ r) & 0x80) >> 6 | (r >> 8 & 1));
    return r & 0xff;
}
static inline uint32_t add16(uint32_t x, uint32_t y) {
    const uint32_t r = x + y;
    flags(F_N | F_Z | F_V | F_C, NZ16(r) | ((x ^ r) & (y ^ r) & 0x8000) >> 14 | (r >> 16 & 1));
    return r & 0xffff;
}
static inline uint32_t sub16(uint32_t x, uint32_t y) {
    const uint32_t r = x - y;
    flags(F_N | F_Z | F_V | F_C, NZ16(r) | ((x ^ y) & (x ^ r) & 0x8000) >> 14 | (r >> 16 & 1));
    return r & 0xffff;
}

/* the instructions of one operand; false: it is not written back */
static inline bool HOT unary(uint32_t op, uint32_t *v) {
    const uint32_t x = *v;
    uint32_t r;
    switch (op & 15) {
    case 0: case 1: r = 0u - x; flags(F_N | F_Z | F_V | F_C, NZ8(r) | (x == 0x80) << 1 | (x != 0)); break;
    case 3: r = ~x; flags(F_N | F_Z | F_V | F_C, NZ8(r) | F_C); break;
    case 4: case 5: r = x >> 1; flags(F_N | F_Z | F_C, NZ8(r) | (x & 1)); break;
    case 6: r = x >> 1 | (C.cc & 1u) << 7; flags(F_N | F_Z | F_C, NZ8(r) | (x & 1)); break;
    case 7: r = x >> 1 | (x & 0x80); flags(F_N | F_Z | F_C, NZ8(r) | (x & 1)); break;
    case 8: r = x << 1; flags(F_N | F_Z | F_V | F_C, NZ8(r) | ((x ^ r) & 0x80) >> 6 | x >> 7); break;
    case 9: r = x << 1 | (C.cc & 1u); flags(F_N | F_Z | F_V | F_C, NZ8(r) | ((x ^ r) & 0x80) >> 6 | x >> 7); break;
    case 10: case 11: r = x - 1; flags(F_N | F_Z | F_V, NZ8(r) | (x == 0x80) << 1); break;
    case 12: r = x + 1; flags(F_N | F_Z | F_V, NZ8(r) | (x == 0x7f) << 1); break;
    case 13: flags(F_N | F_Z | F_V, NZ8(x)); return false;
    case 15: r = 0; flags(F_N | F_Z | F_V | F_C, F_Z); break;
    default: return false;
    }
    *v = r & 0xff;
    return true;
}

static inline bool cond(uint32_t n) {
    const uint32_t f = C.cc;
    bool r;
    switch (n >> 1 & 7) {
    case 0: r = true; break;
    case 1: r = !(f & (F_C | F_Z)); break;
    case 2: r = !(f & F_C); break;
    case 3: r = !(f & F_Z); break;
    case 4: r = !(f & F_V); break;
    case 5: r = !(f & F_N); break;
    case 6: r = !((f >> 3 ^ f >> 1) & 1); break;
    default: r = !((f >> 3 ^ f >> 1) & 1) && !(f & F_Z); break;
    }
    return r ^ (n & 1);
}

static uint32_t HOT indexed(void) {
    const uint32_t p = next();
    uint16_t *const r = (p & 0x60) == 0 ? &C.x : (p & 0x60) == 0x20 ? &C.y : (p & 0x60) == 0x40 ? &C.u : &C.s;
    uint32_t a;
    if (!(p & 0x80)) {
        C.icount--;
        return (uint32_t)(*r + ((int32_t)(p << 27) >> 27)) & 0xffff;
    }
    switch (p & 15) {
    case 0: a = *r; *r = (uint16_t)(*r + 1); C.icount -= 2; break;
    case 1: a = *r; *r = (uint16_t)(*r + 2); C.icount -= 3; break;
    case 2: a = *r = (uint16_t)(*r - 1); C.icount -= 2; break;
    case 3: a = *r = (uint16_t)(*r - 2); C.icount -= 3; break;
    case 4: a = *r; break;
    case 5: a = *r + (uint32_t)(int8_t)C.b; C.icount--; break;
    case 6: a = *r + (uint32_t)(int8_t)C.a; C.icount--; break;
    case 8: a = *r + (uint32_t)(int8_t)next(); C.icount--; break;
    case 9: a = *r + next2(); C.icount -= 4; break;
    case 11: a = *r + D_(); C.icount -= 4; break;
    case 12: a = (uint32_t)(int8_t)next(); a += C.pc; C.icount--; break;
    case 13: a = next2(); a += C.pc; C.icount -= 5; break;
    case 15: a = next2(); C.icount -= 2; break;
    default: a = *r; break;
    }
    a &= 0xffff;
    if (p & 0x10) a = rd2(a), C.icount -= 3;
    return a;
}

/* a register by its number in TFR and EXG */
static uint32_t reg_get(uint32_t n) {
    switch (n) {
    case 0: return D_();
    case 1: return C.x;
    case 2: return C.y;
    case 3: return C.u;
    case 4: return C.s;
    case 5: return C.pc;
    case 8: return 0xff00u | C.a;
    case 9: return 0xff00u | C.b;
    case 10: return 0xff00u | C.cc;
    case 11: return 0xff00u | C.dp;
    default: return 0xffff;
    }
}
static void reg_set(uint32_t n, uint32_t v) {
    switch (n) {
    case 0: SET_D(v); break;
    case 1: C.x = (uint16_t)v; break;
    case 2: C.y = (uint16_t)v; break;
    case 3: C.u = (uint16_t)v; break;
    case 4: C.s = (uint16_t)v, C.nmi_armed = 1; break;
    case 5: C.pc = (uint16_t)v; break;
    case 8: C.a = (uint8_t)v; break;
    case 9: C.b = (uint8_t)v; break;
    case 10: C.cc = (uint8_t)v; break;
    case 11: C.dp = (uint8_t)v; break;
    }
}

/* PSHS, PSHU: `sp` the stack, `other` the one that goes on it */
static void HOT push(uint16_t *sp, uint32_t other, uint32_t m) {
    uint32_t s = *sp;
#define P1(v) (wr(--s, v), C.icount--)
#define P2(v) do { const uint32_t v_ = (v); P1(v_); P1(v_ >> 8); } while (0)
    if (m & 0x80) P2(C.pc);
    if (m & 0x40) P2(other);
    if (m & 0x20) P2(C.y);
    if (m & 0x10) P2(C.x);
    if (m & 8) P1(C.dp);
    if (m & 4) P1(C.b);
    if (m & 2) P1(C.a);
    if (m & 1) P1(C.cc);
    *sp = (uint16_t)s;
}
static void HOT pull(uint16_t *sp, uint16_t *other, uint32_t m) {
    uint32_t s = *sp;
#define G1() (C.icount--, rd(s++))
#define G2(to) do { const uint32_t h_ = G1(); (to) = (uint16_t)(h_ << 8 | G1()); } while (0)
    if (m & 1) C.cc = (uint8_t)G1();
    if (m & 2) C.a = (uint8_t)G1();
    if (m & 4) C.b = (uint8_t)G1();
    if (m & 8) C.dp = (uint8_t)G1();
    if (m & 0x10) G2(C.x);
    if (m & 0x20) G2(C.y);
    if (m & 0x40) G2(*other);
    if (m & 0x80) G2(C.pc);
    *sp = (uint16_t)s;
}

static void HOT push_all(void) {
    push_s2(C.pc), push_s2(C.u), push_s2(C.y), push_s2(C.x);
    push_s(C.dp), push_s(C.b), push_s(C.a), push_s(C.cc);
}

static void HOT interrupts(void) {
    uint32_t vector, mask;
    if (C.nmi && C.nmi_armed) C.nmi = 0, vector = 0xfffc, mask = F_I | F_F;
    else if (C.firq && !(C.cc & F_F)) vector = 0xfff6, mask = F_I | F_F;
    else if (C.irq && !(C.cc & F_I)) vector = 0xfff8, mask = F_I;
    else {
        if ((C.irq | C.firq) && C.waiting == 1) C.waiting = 0;   /* SYNC goes on past a masked one */
        return;
    }
    if (C.waiting == 2) C.icount -= 7;                           /* CWAI has put it all away */
    else if (vector == 0xfff6) C.cc &= (uint8_t)~F_E, push_s2(C.pc), push_s(C.cc), C.icount -= 10;
    else C.cc |= F_E, push_all(), C.icount -= 19;
    C.waiting = 0;
    C.cc |= (uint8_t)mask;
    C.pc = (uint16_t)rd2(vector);
}

/* those after 0x10 and 0x11 */
static void HOT paged(uint32_t pg) {
    uint32_t op = next();
    while (op == 0x10 || op == 0x11) op = next();
    if (pg == 0x10 && op >= 0x20 && op < 0x30) {
        const uint32_t to = next2();
        C.icount -= 5;
        if (op != 0x21 && cond(op)) C.pc = (uint16_t)(C.pc + to), C.icount--;
        return;
    }
    if (op == 0x3f) {
        C.cc |= F_E;
        push_all();
        C.pc = (uint16_t)rd2(pg == 0x10 ? 0xfff4 : 0xfff2);
        C.icount -= 20;
        return;
    }
    uint32_t a = 0, v;
    const bool imm = (op & 0x30) == 0;
    switch (op & 0x30) {
    case 0: C.icount -= 4; break;
    case 0x10: a = (uint32_t)C.dp << 8 | next(); C.icount -= 6; break;
    case 0x20: a = indexed(); C.icount -= 6; break;
    default: a = next2(); C.icount -= 7; break;
    }
#define IN16() (imm ? next2() : rd2(a))
    switch (op & 0xcf) {
    case 0x83: C.icount--; v = IN16(); sub16(pg == 0x10 ? D_() : C.u, v); break;
    case 0x8c: C.icount--; v = IN16(); sub16(pg == 0x10 ? C.y : C.s, v); break;
    case 0x8e: C.y = (uint16_t)logic16(IN16()); break;
    case 0x8f: wr2(a, logic16(C.y)); break;
    case 0xce: C.s = (uint16_t)logic16(IN16()), C.nmi_armed = 1; break;
    case 0xcf: wr2(a, logic16(C.s)); break;
    default: break;
    }
}

void HOT m6809_run(int cycles) {
    C.icount = cycles;
    page_no = ~0u;
    while (C.icount > 0) {
        if (C.irq | C.firq | C.nmi) interrupts();
        if (C.waiting) {
            C.icount = 0;
            break;
        }
        const uint32_t op = next();
        C.icount -= cyc[op];
        uint32_t a = 0, v;

        if (op >= 0x80) {
            /* the accumulators' and the 16-bit ones: four ways to the operand */
            uint8_t *const r = op & 0x40 ? &C.b : &C.a;
            const uint32_t k = op & 15;
            const bool imm = (op & 0x30) == 0;
            switch (op & 0x30) {
            case 0: break;
            case 0x10: a = (uint32_t)C.dp << 8 | next(); break;
            case 0x20: a = indexed(); break;
            default: a = next2(); break;
            }
            switch (k) {
#define IN8() (imm ? next() : rd(a))
            case 0: *r = (uint8_t)sub8(*r, IN8(), 0); break;
            case 1: sub8(*r, IN8(), 0); break;
            case 2: *r = (uint8_t)sub8(*r, IN8(), C.cc & 1u); break;
            case 3: v = IN16(); v = op & 0x40 ? add16(D_(), v) : sub16(D_(), v); SET_D(v); break;
            case 4: *r = (uint8_t)logic(*r & IN8()); break;
            case 5: logic(*r & IN8()); break;
            case 6: *r = (uint8_t)logic(IN8()); break;
            case 7: if (!imm) wr(a, logic(*r)); break;
            case 8: *r = (uint8_t)logic(*r ^ IN8()); break;
            case 9: *r = (uint8_t)add8(*r, IN8(), C.cc & 1u); break;
            case 10: *r = (uint8_t)logic(*r | IN8()); break;
            case 11: *r = (uint8_t)add8(*r, IN8(), 0); break;
            case 12: v = IN16(); if (op & 0x40) { SET_D(v); logic16(v); } else sub16(C.x, v); break;
            case 13:
                if (op & 0x40) { if (!imm) wr2(a, logic16(D_())); }
                else {
                    if (imm) a = (uint32_t)(int8_t)next(), a += C.pc;     /* BSR */
                    push_s2(C.pc);
                    C.pc = (uint16_t)a;
                }
                break;
            case 14: v = logic16(IN16()); if (op & 0x40) C.u = (uint16_t)v; else C.x = (uint16_t)v; break;
            case 15: if (!imm) wr2(a, logic16(op & 0x40 ? C.u : C.x)); break;
            }
            continue;
        }

        switch (op >> 4) {
        case 0: a = (uint32_t)C.dp << 8 | next(); goto memory;
        case 6: a = indexed(); goto memory;
        case 7: a = next2();
        memory:
            if ((op & 15) == 14) {
                C.pc = (uint16_t)a;
                break;
            }
            v = rd(a);
            if (unary(op, &v)) wr(a, v);
            break;
        case 4: v = C.a; if (unary(op, &v)) C.a = (uint8_t)v; break;
        case 5: v = C.b; if (unary(op, &v)) C.b = (uint8_t)v; break;
        case 2: v = next(); if (cond(op)) C.pc = (uint16_t)(C.pc + (uint32_t)(int8_t)v); break;
        default:
            switch (op) {
            case 0x10: case 0x11: paged(op); break;
            case 0x12: break;
            case 0x13: C.waiting = 1; break;
            case 0x16: v = next2(); C.pc = (uint16_t)(C.pc + v); break;
            case 0x17: v = next2(); push_s2(C.pc); C.pc = (uint16_t)(C.pc + v); break;
            case 0x19: {
                uint32_t add = 0;
                const uint32_t lo = C.a & 15u, hi = C.a & 0xf0u;
                if (lo > 9 || C.cc & F_H) add |= 6;
                if (hi > 0x90 || C.cc & F_C || (hi > 0x80 && lo > 9)) add |= 0x60;
                v = C.a + add;
                flags(F_N | F_Z | F_V, NZ8(v));
                C.cc |= (uint8_t)(v >> 8 & 1);
                C.a = (uint8_t)v;
                break;
            }
            case 0x1a: C.cc |= (uint8_t)next(); break;
            case 0x1c: C.cc &= (uint8_t)next(); break;
            case 0x1d: C.a = C.b & 0x80 ? 0xff : 0; flags(F_N | F_Z, NZ16(D_())); break;
            case 0x1e: { v = next(); const uint32_t x = reg_get(v >> 4), y = reg_get(v & 15); reg_set(v >> 4, y); reg_set(v & 15, x); break; }
            case 0x1f: v = next(); reg_set(v & 15, reg_get(v >> 4)); break;
            case 0x30: C.x = (uint16_t)indexed(); flags(F_Z, (C.x == 0) << 2); break;
            case 0x31: C.y = (uint16_t)indexed(); flags(F_Z, (C.y == 0) << 2); break;
            case 0x32: C.s = (uint16_t)indexed(); C.nmi_armed = 1; break;
            case 0x33: C.u = (uint16_t)indexed(); break;
            case 0x34: v = next(); push(&C.s, C.u, v); break;
            case 0x35: v = next(); pull(&C.s, &C.u, v); break;
            case 0x36: v = next(); push(&C.u, C.s, v); break;
            case 0x37: v = next(); pull(&C.u, &C.s, v); break;
            case 0x39: C.pc = (uint16_t)rd2(C.s); C.s = (uint16_t)(C.s + 2); break;
            case 0x3a: C.x = (uint16_t)(C.x + C.b); break;
            case 0x3b:
                pull(&C.s, &C.u, 1);
                C.icount++;                                /* (counted in its 6) */
                if (C.cc & F_E) C.icount -= 9, v = 0xfe; else v = 0x80;
                { const int n = C.icount; pull(&C.s, &C.u, v); C.icount = n; }
                break;
            case 0x3c: C.cc &= (uint8_t)next(); C.cc |= F_E; push_all(); C.waiting = 2; break;
            case 0x3d: v = (uint32_t)C.a * C.b; SET_D(v); flags(F_Z | F_C, (v == 0) << 2 | (v >> 7 & 1)); break;
            case 0x3f: C.cc |= F_E; push_all(); C.cc |= F_I | F_F; C.pc = (uint16_t)rd2(0xfffa); break;
            default: break;
            }
        }
    }
}

void m6809_reset(void) {
    C = (m6809_t){.cc = F_I | F_F};
    C.pc = (uint16_t)rd2(0xfffe);
}
