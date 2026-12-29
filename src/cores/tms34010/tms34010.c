// license:BSD-3-Clause
// copyright-holders:Alex Pasadyn,Zsolt Vasvari
/*
 * TMS34010, from MAME (see tms34010.h). The opcodes are in 34010ops.inc, the
 * graphics ones in 34010gfx.inc, both MAME's with the C++ taken out; what is
 * ours is here: memory, fields, registers, the run loop.
 * Changes for frank-arcade: (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 */
#ifdef WOLF_GAME
#include WOLF_GAME
#endif
#include "tms34010.h"

#include "machines/machine.h"

#include <stddef.h>
#include <string.h>

#pragma GCC diagnostic ignored "-Wunused-parameter"

tms34010_t tms;
#define T tms

typedef tms_xy_t XY;
typedef void (*opcode_func)(uint32_t op);
typedef void (*pixblt_op_func)(int, int);
typedef void (*pixblt_b_op_func)(int);
typedef uint32_t (*pixel_op_func)(uint32_t, uint32_t, uint32_t);
typedef uint32_t (*pixel_read_func)(uint32_t);
typedef void (*pixel_write_func)(uint32_t, uint32_t);
typedef uint32_t (*raster_op_func)(uint32_t, uint32_t);
typedef void (*word_write_func)(uint32_t, uint16_t);
typedef uint16_t (*word_read_func)(uint32_t);

#define IOREG(r) (T.io[r])

/* status register */
#define STBIT_N         (1u << 31)
#define STBIT_C         (1u << 30)
#define STBIT_Z         (1u << 29)
#define STBIT_V         (1u << 28)
#define STBIT_P         (1u << 25)
#define STBIT_IE        (1u << 21)
#define STBIT_FE1       (1u << 11)
#define STBITS_F1       (0x1fu << 6)
#define STBIT_FE0       (1u << 5)
#define STBITS_F0       (0x1fu << 0)

#define N_FLAG()       (T.st & STBIT_N)
#define Z_FLAG()       (T.st & STBIT_Z)
#define C_FLAG()       (T.st & STBIT_C)
#define V_FLAG()       (T.st & STBIT_V)
#define P_FLAG()       (T.st & STBIT_P)
#define IE_FLAG()      (T.st & STBIT_IE)
#define FE0_FLAG()     (T.st & STBIT_FE0)
#define FE1_FLAG()     (T.st & STBIT_FE1)

/* registers */
#define AREG(i)       (T.regs[i].reg)
#define AREG_XY(i)    (T.regs[i].xy)
#define AREG_X(i)     (T.regs[i].xy.x)
#define AREG_Y(i)     (T.regs[i].xy.y)
#define BREG(i)       (T.regs[30 - (i)].reg)
#define BREG_XY(i)    (T.regs[30 - (i)].xy)
#define BREG_X(i)     (T.regs[30 - (i)].xy.x)
#define BREG_Y(i)     (T.regs[30 - (i)].xy.y)
#define SP()          AREG(15)
#define FW(i)         ((T.st >> (i ? 6 : 0)) & 0x1f)
#define FWEX(i)       ((T.st >> (i ? 6 : 0)) & 0x3f)

/* opcode fields */
#define SRCREG(O)       (((O) >> 5) & 0x0f)
#define DSTREG(O)       ((O) & 0x0f)
#define SKIP_WORD()     (T.pc += (2 << 3))
#define SKIP_LONG()     (T.pc += (4 << 3))
#define PARAM_K(O)      (((O) >> 5) & 0x1f)
#define PARAM_N(O)      ((O) & 0x1f)
#define PARAM_REL8(O)   ((int8_t)(O))

/* implied operands */
#define SADDR()        BREG(0)
#define SADDR_X()      BREG_X(0)
#define SADDR_Y()      BREG_Y(0)
#define SADDR_XY()     BREG_XY(0)
#define SPTCH()        BREG(1)
#define DADDR()        BREG(2)
#define DADDR_X()      BREG_X(2)
#define DADDR_Y()      BREG_Y(2)
#define DADDR_XY()     BREG_XY(2)
#define DPTCH()        BREG(3)
#define OFFSET()       BREG(4)
#define WSTART_X()     BREG_X(5)
#define WSTART_Y()     BREG_Y(5)
#define WSTART_XY()    BREG_XY(5)
#define WEND_X()       BREG_X(6)
#define WEND_Y()       BREG_Y(6)
#define WEND_XY()      BREG_XY(6)
#define DYDX_X()       BREG_X(7)
#define DYDX_Y()       BREG_Y(7)
#define DYDX_XY()      BREG_XY(7)
#define COLOR0()       BREG(8)
#define COLOR1()       BREG(9)
#define COUNT()        BREG(10)
#define INC1_X()       BREG_X(11)
#define INC1_Y()       BREG_Y(11)
#define INC2_X()       BREG_X(12)
#define INC2_Y()       BREG_Y(12)
#define PATTRN()       BREG(13)
#define TEMP()         BREG(14)

#define WINDOW_CHECKING()  ((IOREG(REG_CONTROL) >> 6) & 0x03)

#define INT_X1 0x0002
#define INT_X2 0x0004
#define INT_HI 0x0200
#define INT_DI 0x0400
#define TMS34010_WV 0x0800

static void check_interrupt(void);
static void jumped_back(void);
static void short_loop(uint32_t op, int32_t *count);

/* ---- memory ---- */

#define RAM_OFF(a) (((a) - TMS_RAM_BASE) >> 3)
#define IS_RAM(a) ((a) - TMS_RAM_BASE < TMS_RAM_BITS)
#define IS_ROM(a) ((a) >= TMS_ROM_BASE)
#define ROM_OFF(a) (((a) & 0x7fffff) >> 3)

/* UMK3's list of palette changes: each write of its pointers costs 100 cycles,
 * as in MAME, which has no instruction cache to miss (the machine sets it) */
uint32_t tms_slow_words;   /* 64 bits from here */

static inline uint32_t ld16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static inline uint32_t ld32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static inline void st16(uint8_t *p, uint32_t v) { uint16_t w = (uint16_t)v; memcpy(p, &w, 2); }
static inline void st32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

static uint32_t io_read(uint32_t r);
static void io_write(uint32_t r, uint32_t data);

/* The RAM is in slow memory, but for the 1 KB pages the game is at all the time
 * (tms_keep). An access of up to 5 bytes over a page's end goes by way of a copy. */
#define PG_BITS 10
#define PG_BYTES (1u << PG_BITS)
#define PG_COUNT (TMS_RAM_BITS / 8 / PG_BYTES)
static uint8_t *page_at[PG_COUNT];   /* less the page's own offset */
static uint8_t kept[TMS_KEEP][PG_BYTES] __attribute__((aligned(4)));
static uint16_t kept_no[TMS_KEEP];
static uint8_t rom_top[TMS_ROM_TOP + 8] __attribute__((aligned(4)));   /* the program's pages from TMS_ROM_AT on */
#define RAM_P(o) (page_at[(o) >> PG_BITS] + (o))
#define CROSSES(o) (((o) & (PG_BYTES - 1)) > PG_BYTES - 5)

static uint32_t ARC_HOT("tms") cross_rd(uint32_t o, uint32_t *top) {
    uint8_t b[8];
    for (uint32_t i = 0; i < 5; i++) b[i] = o + i < TMS_RAM_BITS / 8 ? *RAM_P(o + i) : 0;
    if (top) *top = b[4];
    return ld32(b);
}
static void ARC_HOT("tms") cross_wr(uint32_t o, uint32_t v, uint32_t n) {
    for (uint32_t i = 0; i < n; i++, v >>= 8) if (o + i < TMS_RAM_BITS / 8) *RAM_P(o + i) = (uint8_t)v;
}

/* these pages (their numbers) in SRAM from here on */
void tms_keep(const uint16_t *no, int n) {
    for (uint32_t i = 0; i < PG_COUNT; i++) page_at[i] = T.ram;
    for (int i = 0; i < TMS_KEEP; i++) {
        kept_no[i] = i < n ? no[i] : 0xffff;
        if (i < n) page_at[no[i]] = kept[i] - no[i] * PG_BYTES;
    }
    memcpy(rom_top, T.rom + TMS_ROM_AT, sizeof rom_top);
    tms_ram_in();
}
void tms_ram_in(void) {
    for (int i = 0; i < TMS_KEEP; i++) if (kept_no[i] != 0xffff) memcpy(kept[i], T.ram + kept_no[i] * PG_BYTES, PG_BYTES);
}
void tms_ram_out(void) {
    for (int i = 0; i < TMS_KEEP; i++) if (kept_no[i] != 0xffff) memcpy(T.ram + kept_no[i] * PG_BYTES, kept[i], PG_BYTES);
}

/* since a loop's last round: memory changed, or something read that is no memory */
static uint32_t touched;
static int owed;                /* cycles of a waiting CPU not run yet (tms_run) */

static inline void put16(uint8_t *p, uint32_t v) { if (ld16(p) != (v & 0xffff)) touched = 1, st16(p, v); }
static inline void put32(uint8_t *p, uint32_t v) { if (ld32(p) != v) touched = 1, st32(p, v); }

static uint32_t ARC_HOT("tms") rd_slow(uint32_t a) {
    if (IS_RAM(a)) return ld16(RAM_P(RAM_OFF(a)));
    if (IS_ROM(a)) return ld16(T.rom + ROM_OFF(a));
    touched = 1;
    if (a - 0xc0000000u < 0x200) return io_read((a >> 4) & 31);
    return tms_bus_read(a);
}

static void ARC_HOT("tms") wr_slow(uint32_t a, uint32_t v) {
    touched = 1;
    if (IS_RAM(a)) {
        st16(RAM_P(RAM_OFF(a)), v);
        if (a - tms_slow_words < 0x40) T.icount -= 100;
    } else if (a - 0xc0000000u < 0x200) io_write((a >> 4) & 31, v & 0xffff);
    else tms_bus_write(a, v & 0xffff);
}

/* word addresses (a multiple of 16) */
static inline uint32_t TMS34010_RDMEM_WORD(uint32_t a) {
    if (IS_RAM(a)) return ld16(RAM_P(RAM_OFF(a)));
    return rd_slow(a);
}
static inline uint32_t TMS34010_RDMEM_DWORD(uint32_t a) {
    if (IS_RAM(a)) {
        const uint32_t o = RAM_OFF(a);
        return CROSSES(o) ? cross_rd(o, NULL) : ld32(RAM_P(o));
    }
    uint32_t lo = rd_slow(a);
    return lo | rd_slow(a + 16) << 16;
}
#define SLOW(a) ((a) - tms_slow_words + 32 < 0x60)
static inline void TMS34010_WRMEM_WORD(uint32_t a, uint32_t v) {
    if (IS_RAM(a) && !SLOW(a)) put16(RAM_P(RAM_OFF(a)), v);
    else wr_slow(a, v);
}
static inline void TMS34010_WRMEM_DWORD(uint32_t a, uint32_t v) {
    if (IS_RAM(a) && !SLOW(a)) {
        const uint32_t o = RAM_OFF(a);
        if (CROSSES(o)) touched = 1, cross_wr(o, v, 4);
        else put32(RAM_P(o), v);
    } else { wr_slow(a, v); wr_slow(a + 16, v >> 16); }
}

#ifdef TMS_PROFILE
void trace_ram(uint32_t a, int write);
#define TRACE_RAM(a, w) do { if (IS_RAM(a)) trace_ram(a, w); } while (0)
#else
#define TRACE_RAM(a, w) ((void)0)
#endif

/* the program: in the ROM, or in RAM */
static inline uint32_t fetch(uint32_t pc) {
    if (IS_ROM(pc)) {
        const uint32_t o = ROM_OFF(pc);
        return ld16((o - TMS_ROM_AT < TMS_ROM_TOP ? rom_top - TMS_ROM_AT : T.rom) + o);
    }
    return rd_slow(pc);
}
static inline uint32_t ROPCODE(void) { uint32_t pc = T.pc; T.pc += 16; return fetch(pc); }
static inline int32_t PARAM_WORD(void) { uint32_t pc = T.pc; T.pc += 16; return (int16_t)fetch(pc); }
static inline int32_t PARAM_WORD_NO_INC(void) { return (int16_t)fetch(T.pc); }
static inline int32_t PARAM_LONG_NO_INC(void) {
    if (IS_ROM(T.pc)) {
        const uint32_t o = ROM_OFF(T.pc);
        return (int32_t)ld32((o - TMS_ROM_AT < TMS_ROM_TOP ? rom_top - TMS_ROM_AT : T.rom) + o);
    }
    return (int32_t)(fetch(T.pc) | fetch(T.pc + 16) << 16);
}
static inline int32_t PARAM_LONG(void) { int32_t v = PARAM_LONG_NO_INC(); T.pc += 32; return v; }

/* ---- fields: 1-32 bits at any bit ---- */

static uint32_t ARC_HOT("tms") rfield_bus(uint32_t a, uint32_t n) {
    uint32_t sh = a & 15, v;
    a &= ~15u;
    if (sh + n <= 16) v = TMS34010_RDMEM_WORD(a) >> sh;
    else {
        v = TMS34010_RDMEM_DWORD(a) >> sh;
        if (sh + n > 32) v |= n == 32 ? TMS34010_RDMEM_DWORD(a + 32) << (32 - sh) : TMS34010_RDMEM_WORD(a + 32) << (32 - sh);
    }
    return v;
}
/* `n` bits right-justified, whatever is above them */
static inline uint32_t rfield_raw(uint32_t a, uint32_t n) {
    const uint8_t *p;
    TRACE_RAM(a, 0);
    if (IS_RAM(a)) {
        const uint32_t o = RAM_OFF(a);
        if (CROSSES(o)) {
            uint32_t top, low = cross_rd(o, &top), s = a & 7;
            low >>= s;
            return s ? low | top << (32 - s) : low;
        }
        p = RAM_P(o);
    } else if (IS_ROM(a)) p = T.rom + ROM_OFF(a);
    else return rfield_bus(a, n);
    uint32_t sh = a & 7, v = ld32(p) >> sh;
    if (sh + n > 32) v |= (uint32_t)p[4] << (32 - sh);
    return v;
}
static inline uint32_t rfield(uint32_t a, uint32_t fw) {   /* fw: size (0 = 32), bit 5: sign */
    uint32_t n = ((fw - 1) & 31) + 1, v = rfield_raw(a, n) << (32 - n);
    return fw & 32 ? (uint32_t)((int32_t)v >> (32 - n)) : v >> (32 - n);
}

static void ARC_HOT("tms") wfield_bus(uint32_t a, uint32_t v, uint32_t n) {
    uint32_t sh = a & 15, mask = 0xffffffffu >> (32 - n);
    v &= mask;
    a &= ~15u;
    if (sh + n <= 16) {
        if (n == 16) { TMS34010_WRMEM_WORD(a, v); return; }
        TMS34010_WRMEM_WORD(a, v << sh | (TMS34010_RDMEM_WORD(a) & ~(mask << sh)));
        return;
    }
    if (n == 32 && !sh) { TMS34010_WRMEM_DWORD(a, v); return; }
    TMS34010_WRMEM_DWORD(a, v << sh | (TMS34010_RDMEM_DWORD(a) & ~(mask << sh)));
    if (sh + n > 32) {
        sh = 32 - sh;
        if (n == 32) TMS34010_WRMEM_DWORD(a + 32, v >> sh | (TMS34010_RDMEM_DWORD(a + 32) & ~(mask >> sh)));
        else TMS34010_WRMEM_WORD(a + 32, v >> sh | (TMS34010_RDMEM_WORD(a + 32) & ~(mask >> sh)));
    }
}
static void ARC_HOT("tms") wfield(uint32_t a, uint32_t v, uint32_t fw) {
    uint32_t n = ((fw - 1) & 31) + 1;
    TRACE_RAM(a, 1);
    if (!IS_RAM(a) || SLOW(a)) { wfield_bus(a, v, n); return; }
    const uint32_t o = RAM_OFF(a);
    uint32_t sh = a & 7;
    if (CROSSES(o)) {
        touched = 1;
        const uint32_t m = 0xffffffffu >> (32 - n);
        uint32_t top, low = cross_rd(o, &top);
        v &= m;
        cross_wr(o, (low & ~(m << sh)) | v << sh, 4);
        if (sh + n > 32) cross_wr(o + 4, (top & ~(m >> (32 - sh))) | v >> (32 - sh), 1);
        return;
    }
    uint8_t *p = RAM_P(o);
    if (!sh) {
        if (n == 32) { put32(p, v); return; }
        if (n == 16) { put16(p, v); return; }
        if (n == 8) { if (*p != (uint8_t)v) touched = 1, *p = (uint8_t)v; return; }
    }
    uint32_t mask = 0xffffffffu >> (32 - n);
    v &= mask;
    put32(p, (ld32(p) & ~(mask << sh)) | v << sh);
    if (sh + n > 32) touched = 1, p[4] = (uint8_t)((p[4] & ~(mask >> (32 - sh))) | v >> (32 - sh));
}

#define WFIELD0(a, b) wfield(a, b, FW(0))
#define WFIELD1(a, b) wfield(a, b, FW(1))
#define RFIELD0(a) rfield(a, FWEX(0))
#define RFIELD1(a) rfield(a, FWEX(1))
#define WPIXEL(a, b) T.pixel_write(a, b)
#define RPIXEL(a) T.pixel_read(a)
#define RBYTE(a) rfield(a, 8)
#define WBYTE(a, v) wfield(a, v, 8)
#define RLONG(a) rfield(a, 0)
#define WLONG(a, v) wfield(a, v, 0)

/* return addresses pushed since a loop's place (jumped_back): what was there then.
 * (A waiting loop calls, so it does change those words, and back.) */
static struct { uint32_t o, was; } pushed[4];
static uint32_t n_pushed;

static void ARC_HOT("tms") push_other(uint32_t o, uint32_t was) {
    for (uint32_t i = 0; i < n_pushed; i++) if (pushed[i].o == o) return;
    if (n_pushed == 4) touched = 1;
    else pushed[n_pushed].o = o, pushed[n_pushed++].was = was;
}
static inline void PUSH(uint32_t data) {
    const uint32_t a = (uint32_t)(SP() -= 0x20), o = RAM_OFF(a);
    if (!IS_RAM(a) || SLOW(a) || a & 7 || CROSSES(o)) {
        WLONG(a, data);
        return;
    }
    uint8_t *const p = RAM_P(o);
    const uint32_t was = ld32(p);
    if (was == data) return;
    if (!touched) push_other(o, was);
    st32(p, data);
}
static inline int32_t POP(void) { int32_t r = (int32_t)RLONG(SP()); SP() += 0x20; return r; }

static inline void SET_ST(uint32_t st) { T.st = st; check_interrupt(); }
static inline void RESET_ST(void) { SET_ST(0x00000010); }

/* ---- pixels, with the planes PMASK protects ---- */

#define plane_mask() (IOREG(REG_PMASK))

static uint16_t pixel_read_word(uint32_t a) { return (uint16_t)(TMS34010_RDMEM_WORD(a) & ~plane_mask()); }
static void pixel_write_word2(uint32_t a, uint32_t data) {
    uint32_t m = plane_mask();
    if (m) data = (data & ~m) | (TMS34010_RDMEM_WORD(a) & m);
    TMS34010_WRMEM_WORD(a, data);
}
static void pixel_write_word3(uint32_t a, uint32_t data, uint32_t original) {
    uint32_t m = plane_mask();
    TMS34010_WRMEM_WORD(a, (data & ~m) | (original & m));
}
#define PW_PICK(a, b, c, f, ...) f
#define pixel_write_word(...) PW_PICK(__VA_ARGS__, pixel_write_word3, pixel_write_word2, 0)(__VA_ARGS__)

static uint16_t tms_shiftreg0;   /* the row registers' first word: nothing here reads it for real */
static void memory_w(uint32_t a, uint16_t data) { pixel_write_word(a, data); }
static uint16_t memory_r(uint32_t a) { return pixel_read_word(a); }
static void shiftreg_w(uint32_t a, uint16_t data) { tms_from_shiftreg(a); }
static uint16_t shiftreg_r(uint32_t a) { tms_to_shiftreg(a); return tms_shiftreg0; }
static uint16_t dummy_shiftreg_r(uint32_t a) { return tms_shiftreg0; }
static void write_pixel_shiftreg(uint32_t a, uint32_t data) { tms_from_shiftreg(a); }
static uint32_t read_pixel_shiftreg(uint32_t a) { tms_to_shiftreg(a); return tms_shiftreg0; }

#include "34010pix.inc"

#define mul_32x32(a, b) ((int64_t)(int32_t)(a) * (int32_t)(b))
#define mulu_32x32(a, b) ((uint64_t)(uint32_t)(a) * (uint32_t)(b))

#define GFX_PROTO(s) \
    static void pixblt_##s(int, int); static void pixblt_r_##s(int, int); \
    static void pixblt_b_##s(int); static void fill_##s(int);
#define GFX_PROTOS(n) GFX_PROTO(n##_op0) GFX_PROTO(n##_op0_trans) GFX_PROTO(n##_opx) GFX_PROTO(n##_opx_trans)
GFX_PROTOS(1) GFX_PROTOS(2) GFX_PROTOS(4) GFX_PROTOS(8) GFX_PROTOS(16)

#include "34010hot.inc"
#include "34010tbl.inc"
#include "34010ops.inc"
#include "34010gfx.inc"

/* ---- the registers ---- */

static const pixel_write_func s_pixel_write_ops[4][6] = {
    { write_pixel_1, write_pixel_2, write_pixel_4, write_pixel_8, write_pixel_16, write_pixel_32 },
    { write_pixel_r_1, write_pixel_r_2, write_pixel_r_4, write_pixel_r_8, write_pixel_r_16, write_pixel_r_32 },
    { write_pixel_t_1, write_pixel_t_2, write_pixel_t_4, write_pixel_t_8, write_pixel_t_16, write_pixel_t_32 },
    { write_pixel_r_t_1, write_pixel_r_t_2, write_pixel_r_t_4, write_pixel_r_t_8, write_pixel_r_t_16, write_pixel_r_t_32 },
};
static const pixel_read_func s_pixel_read_ops[6] = {
    read_pixel_1, read_pixel_2, read_pixel_4, read_pixel_8, read_pixel_16, read_pixel_32 };
static const raster_op_func s_raster_ops[32] = {
    NULL, raster_op_1, raster_op_2, raster_op_3, raster_op_4, raster_op_5, raster_op_6, raster_op_7,
    raster_op_8, raster_op_9, raster_op_10, raster_op_11, raster_op_12, raster_op_13, raster_op_14, raster_op_15,
    raster_op_16, raster_op_17, raster_op_18, raster_op_19, raster_op_20, raster_op_21,
};

static void set_pixel_function(void) {
    T.raster_op = s_raster_ops[(IOREG(REG_CONTROL) >> 10) & 0x1f];
    if (IOREG(REG_DPYCTL) & 0x0800) {
        T.pixel_write = write_pixel_shiftreg;
        T.pixel_read = read_pixel_shiftreg;
        return;
    }
    int i2;
    switch (IOREG(REG_PSIZE)) {
    default: i2 = 0; break;
    case 0x02: i2 = 1; break;
    case 0x04: i2 = 2; break;
    case 0x08: i2 = 3; break;
    case 0x10: i2 = 4; break;
    case 0x20: i2 = 5; break;
    }
    int i1 = (IOREG(REG_CONTROL) & 0x20 ? 2 : 0) + (T.raster_op ? 1 : 0);
    T.pixel_write = s_pixel_write_ops[i1][i2];
    T.pixel_read = s_pixel_read_ops[i2];
}

static uint32_t io_read(uint32_t r) { return IOREG(r); }

static void io_write(uint32_t r, uint32_t data) {
    uint32_t old = IOREG(r);
    IOREG(r) = (uint16_t)data;
    switch (r) {
    case REG_CONTROL: case REG_DPYCTL:
        set_pixel_function();
        break;
    case REG_PSIZE:
        set_pixel_function();
        T.pixelshift = data == 2 ? 1 : data == 4 ? 2 : data == 8 ? 3 : data == 16 ? 4 : 0;
        break;
    case REG_HSTCTLL: {
        uint32_t n = (old & 0xff8f) | (data & 0x0070);
        n |= data & 0x0080;
        n &= data | ~0x0008u;
        IOREG(r) = (uint16_t)n;
        if ((old & 8) && !(n & 8)) IOREG(REG_INTPEND) &= ~INT_HI;
        break;
    }
    case REG_CONVSP: T.convsp = 1u << (~data & 0x1f); break;
    case REG_CONVDP: T.convdp = 1u << (~data & 0x1f); break;
    case REG_INTENB: check_interrupt(); break;
    case REG_INTPEND:   /* only WV and DI can be cleared here */
        IOREG(r) = (uint16_t)old;
        if (!(data & TMS34010_WV)) IOREG(r) &= ~TMS34010_WV;
        if (!(data & INT_DI)) IOREG(r) &= ~INT_DI;
        break;
    }
}

static void ARC_HOT("tms") check_interrupt(void) {
    if (!T.executing) return;
    uint32_t irq = IOREG(REG_INTPEND) & IOREG(REG_INTENB), vector;
    if (!IE_FLAG() || !irq) return;
    if (irq & INT_HI) vector = 0xfffffec0;
    else if (irq & INT_DI) vector = 0xfffffea0;
    else if (irq & TMS34010_WV) vector = 0xfffffe80;
    else if (irq & INT_X1) vector = 0xffffffc0;
    else if (irq & INT_X2) vector = 0xffffffa0;
    else return;
    PUSH(T.pc);
    PUSH(T.st);
    T.st = 0x10;
    T.pc = RLONG(vector);
    COUNT_CYCLES(16);
}

void ARC_HOT("tms") tms_irq(int line, bool on) {
    uint32_t b = line ? INT_X2 : INT_X1;
    if (on) IOREG(REG_INTPEND) |= b;
    else IOREG(REG_INTPEND) &= ~b;
}

void tms_reset(void) {
    memset(&T, 0, TMS_STATE_BYTES);
    set_pixel_function();
    tms_ram_in();
    touched = 1, owed = 0;
    T.pc = RLONG(0xffffffe0) & ~15u;
    T.st = 0x10;
}

void tms_restored(void) {
    set_pixel_function();
    tms_ram_in();
    touched = 1, owed = 0;
}

/* ---- the screen ---- */

void tms_scanline(int line) {
    IOREG(REG_VCOUNT) = (uint16_t)line;
    if ((IOREG(REG_DPYCTL) & 0x8000) && line == IOREG(REG_DPYINT)) IOREG(REG_INTPEND) |= INT_DI;
    if (line == IOREG(REG_VSBLNK)) IOREG(REG_DPYADR) = IOREG(REG_DPYSTRT);
}

/* the line's place in video RAM, then on to the next one's */
void tms_display(tms_display_t *d) {
    uint32_t a = IOREG(REG_DPYADR), line = IOREG(REG_VCOUNT);
    uint32_t v = IOREG(REG_DPYCTL) & 0x0400 ? a : a ^ 0xfffc;
    d->enabled = (IOREG(REG_DPYCTL) & 0x8000) != 0;
    d->row = (uint16_t)(v >> 4);
    d->col = (uint16_t)(((v & 0x7c) << 4) | (IOREG(REG_DPYTAP) & 0x3fff));
    d->heblnk = IOREG(REG_HEBLNK);
    d->hsblnk = IOREG(REG_HSBLNK);
    d->veblnk = IOREG(REG_VEBLNK);
    d->vsblnk = IOREG(REG_VSBLNK);
    d->vtotal = IOREG(REG_VTOTAL);
    if (line >= d->veblnk && line < d->vsblnk) {
        if (!(a & 3)) a = ((a & 0xfffc) - (IOREG(REG_DPYCTL) & 0x03fc)) | (IOREG(REG_DPYSTRT) & 3);
        else a = (a & 0xfffc) | ((a - 1) & 3);
        IOREG(REG_DPYADR) = (uint16_t)a;
    }
}

/* ---- run ---- */

#ifdef TMS_PROFILE
uint32_t tms_op_count[4096];
uint64_t tms_ops;
void tms_profile_pc(uint32_t pc);
#endif

/* Waiting. A program that comes round to a place with the registers as they
 * were, no memory changed and nothing read but memory goes round the same way
 * until an interrupt: whole rounds are left out of a slice; and while no
 * interrupt comes the slices are only added up, and run as one (`owed`). */
static struct {
    uint32_t pc, st, at;        /* the place, and when */
    int32_t regs[31];
    uint32_t n, limit;          /* jumps since; when to take a newer place (Brent's search for a cycle) */
    uint32_t round;             /* cycles a round takes; 0: not known to wait */
    bool have;
} wait;
static uint32_t clk;            /* the CPU's own time is clk - T.icount */

static void ARC_HOT("tms") jumped_back(void) {
    if (touched) {
        touched = 0;
        wait.have = false, wait.round = 0, wait.limit = 2;
        return;
    }
    if (wait.have) {
        if (T.pc == wait.pc && T.st == wait.st) {
            int i = 0;
            while (i < 31 && T.regs[i].reg == wait.regs[i]) i++;
            for (uint32_t k = 0; k < n_pushed; k++) if (ld32(RAM_P(pushed[k].o)) != pushed[k].was) i = 0;
            if (i == 31) {
                const uint32_t now = clk - (uint32_t)T.icount;
                if (!wait.round) wait.round = now - wait.at;
                if (T.icount > (int)wait.round) T.icount -= (T.icount - 1) / (int)wait.round * (int)wait.round;
                return;
            }
        }
        if (wait.round || ++wait.n < wait.limit) return;
        if (wait.limit < 1024) wait.limit *= 2;
    }
    memcpy(wait.regs, T.regs, sizeof wait.regs);
    wait.pc = T.pc, wait.st = T.st;
    wait.at = clk - (uint32_t)T.icount;
    wait.n = 0;
    n_pushed = 0;
    wait.have = true;
}

/* Or to a MOVE Rs,@port, a delay that writes the same to an output all the while.
 * DSJS that jumped to itself (a delay) or to the one instruction before it, when
 * that is MOVE Rs,*Rd+ into the video RAM (a fill): all the rounds there are cycles for,
 * less the last. A round: 2 cycles, or 1 + 2 */
static void short_loop(uint32_t op, int32_t *count) {
    const uint32_t left = (uint32_t)*count - 1, k = op >> 5 & 31, each = k == 1 ? 2 : k == 2 ? 3 : 5;
    if (k >= 3) {
        if (k == 3 || !IS_ROM(T.pc) || (fetch(T.pc) & 0xfff0) != 0x0580 || &AREG(fetch(T.pc) & 15) == count) return;
        if ((fetch(T.pc + 16) | fetch(T.pc + 32) << 16) >> 19 != 0x01800000u >> 19) return;
        touched = 1;
    }
    if (T.icount <= 8 || !left) return;
    uint32_t n = (uint32_t)(T.icount - 1) / each;
    if (n > left) n = left;
    if (k == 2) {
        const uint32_t mv = fetch(T.pc);
        if ((mv & 0xfe00) != 0x9200 || (mv ^ op) & 0x10 || !IS_ROM(T.pc)) return;
        int32_t *const s = op & 0x10 ? &BREG(mv >> 5 & 15) : &AREG(mv >> 5 & 15), *const d = op & 0x10 ? &BREG(mv & 15) : &AREG(mv & 15);
        const uint32_t to = (uint32_t)*d, bits = (uint32_t)fw_inc[FW(1)];
        if (s == d || s == count || d == count || (bits != 16 && bits != 32) || to & 15) return;
        if (!tms_bus_fill(to, (uint32_t)*s, n, bits)) return;
        *d += (int32_t)(n * bits);
        touched = 1;
    }
    *count -= (int32_t)n;
    T.icount -= (int)(n * each);
}

static void ARC_HOT("tms") run(void) {
    T.executing = 1;
    do {
#ifdef TMS_PROFILE
        const uint32_t from = T.pc;
#endif
        const uint32_t op = ROPCODE();
#ifdef TMS_PROFILE
        tms_op_count[op >> 4]++;
        tms_ops++;
        tms_profile_pc(from);
#endif
        s_group[op >> 12][s_opcode[op >> 4]](op);
    } while (T.icount > 0);
    T.executing = 0;
}

/* the slices put off; how many cycles over them the last instruction went */
int tms_catch_up(void) {
    if (!owed) return 0;
    T.icount = owed;
    owed = 0;
    clk += (uint32_t)T.icount;
    const uint16_t pending = IOREG(REG_INTPEND);   /* what has come since came after them */
    IOREG(REG_INTPEND) &= (uint16_t)~IOREG(REG_INTENB);
    run();
    IOREG(REG_INTPEND) |= pending;
    const int over = -T.icount;
    clk += (uint32_t)over;
    T.icount = 0;
    return over;
}

/* (T.icount is 0 before, and what is left of the slice, 0 or less, after) */
int ARC_HOT("tms") tms_run(int cycles) {
    if (wait.round) {
        if (touched) wait.round = 0;
        else if (!(IOREG(REG_INTPEND) & IOREG(REG_INTENB) & (INT_HI | INT_DI | TMS34010_WV | INT_X1 | INT_X2))) {
            owed += cycles;
            return cycles;
        }
    }
    const int over = tms_catch_up();
    T.icount = cycles - over;
    if (T.icount > 0) {
        clk += (uint32_t)T.icount;
        T.executing = 1;
        check_interrupt();
        run();
        clk -= (uint32_t)T.icount;
    }
    return cycles - T.icount;
}
