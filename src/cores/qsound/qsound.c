/* SPDX-License-Identifier: BSD-3-Clause (qsound.h) */
#include "qsound.h"

#include <math.h>
#include <string.h>
#ifdef __ARM_FEATURE_DSP
#include <arm_acle.h>
#endif

#include "machines/machine.h"

#define HOT ARC_HOT("qsound")
#define INLINE static inline __attribute__((always_inline))

enum { PAN = 0x110, WET = 98, SIDE = 196, ADPCM = 0x9dc, FILTERS = 0xd53, TAPS = 95 };
enum { S_BOOT, S_INIT1 = 0x288, S_INIT2 = 0x61a, S_REFRESH1 = 0x039, S_REFRESH2 = 0x04f, S_NORMAL1 = 0x314, S_NORMAL2 = 0x6b2 };

INLINE int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static const uint8_t *q_rom;       /* the samples */
static uint32_t q_mask;
static const uint16_t *q_dsp;      /* the DSP's ROM */
static bool plain;                 /* no: tables of our own */

INLINE uint16_t dsp(unsigned a) { return q_dsp[a & 0xfff]; }

void qsound_init(qsound_t *q, const uint8_t *rom, uint32_t size, uint16_t *words, bool have) {
    if (!have) {
        static const uint8_t grow[8] = {57, 57, 57, 57, 77, 102, 128, 153};
        memset(words, 0, QSOUND_DSP_WORDS * 2);
        for (int i = 0; i <= 0x20; i++) {      /* (what goes out is less the product) */
            words[PAN + i] = (uint16_t)-(int)(0x4000 * sqrtf((float)(0x20 - i) / 32));
            words[PAN + SIDE + i] = (uint16_t)-(int)(0x4000 * sqrtf((float)i / 32));
        }
        for (int i = 0; i < 8; i++) words[ADPCM + 8 + i] = grow[i], words[ADPCM + 7 - i] = grow[i];
    }
    q_rom = rom, q_mask = size - 1, q_dsp = words, plain = !have;
    qsound_reset(q);
}

void qsound_reset(qsound_t *q) {
    const uint8_t mute = q->mute;
    memset(q, 0, sizeof *q);
    q->mute = mute;
}

void qsound_write(qsound_t *q, uint8_t r, uint16_t v) {
    if (r < 0x80) {
        qs_voice_t *c = &q->v[r >> 3];
        switch (r & 7) {
        case 0: q->v[((r >> 3) + 1) & 15].bank = v; break;     /* (the next one's) */
        case 1: c->addr = (int16_t)v; break;
        case 2: c->rate = v; break;
        case 3: c->phase = v; break;
        case 4: c->loop_len = (int16_t)v; break;
        case 5: c->end = (int16_t)v; break;
        case 6: c->volume = (int16_t)v; break;
        default: break;
        }
    } else if (r < 0x93) {
        q->pan[r - 0x80] = v;
    } else if (r == 0x93) {
        q->echo_back = (int16_t)v;
    } else if (r >= 0xba && r < 0xca) {
        q->v[r - 0xba].echo = (int16_t)v;
    } else if (r >= 0xca && r < 0xd6) {
        qs_adpcm_t *c = &q->a[(r - 0xca) >> 2];
        switch ((r - 0xca) & 3) {
        case 0: c->start = v; break;
        case 1: c->end = v; break;
        case 2: c->bank = v; break;
        case 3: c->volume = (int16_t)v; break;
        }
    } else if (r >= 0xd6 && r < 0xd9) {
        q->a[r - 0xd6].flag = v;
    } else {
        switch (r) {
        case 0xd9: q->echo_end = v; break;
        case 0xda: case 0xdc: q->fir[(r - 0xda) >> 1].table = v; break;
        case 0xdb: case 0xdd: q->alt[(r - 0xdb) >> 1].table = v; break;
        case 0xde: case 0xe0: q->wet[(r - 0xde) >> 1].delay = (int16_t)v; break;
        case 0xdf: case 0xe1: q->dry[(r - 0xdf) >> 1].delay = (int16_t)v; break;
        case 0xe2: q->delay_update = v; break;
        case 0xe3: q->next = v; break;
        case 0xe4: case 0xe6: q->wet[(r - 0xe4) >> 1].volume = (int16_t)v; break;
        case 0xe5: case 0xe7: q->dry[(r - 0xe5) >> 1].volume = (int16_t)v; break;
        default: break;
        }
    }
}

static void start(qsound_t *q) {
    const bool second = q->state == S_INIT2;
    if (q->count >= 2) {
        q->count = 0;
        q->state = q->next;
        return;
    }
    if (q->count == 1) {
        q->count = 2;
        return;
    }
    const uint16_t state = q->state;
    qsound_reset(q);
    q->state = state;
    for (int i = 0; i < 19; i++) q->pan[i] = PAN + 0x10;
    for (int i = 0; i < 16; i++) q->v[i].bank = 0x8000;
    for (int i = 0; i < 3; i++) q->a[i].bank = 0x8000;
    if (!second) {
        q->dry[0].delay = 46, q->dry[1].delay = 48;
        q->fir[0].table = FILTERS + TAPS, q->fir[1].table = FILTERS + TAPS * 2;
        q->echo_end = 0x554 + 6;
        q->next = S_REFRESH1;
    } else {
        q->wet[0].delay = 1;
        q->fir[0].table = q->alt[0].table = 0xf73, q->fir[1].table = q->alt[1].table = 0xfa4;
        q->echo_end = 0x53c + 6;
        q->next = S_REFRESH2;
    }
    for (int i = 0; i < 2; i++) q->wet[i].volume = q->dry[i].volume = 0x3fff;
    q->delay_update = 1;
    q->count = 1;
}

static void taps(qs_fir_t *f, int n) {
    f->pos = 0, f->taps = (int16_t)n;
    for (int i = 0; i < n; i++) f->tap[i] = (int16_t)dsp(f->table + (unsigned)i);
}

#ifdef QSOUND_PACKED
static const qs_kb_t *k_kb;
static const uint8_t *k_packed, *k_rest;
static uint32_t k_split;
static struct { uint32_t block; int8_t s[64]; } k_now[19];    /* the block each voice is in */

void qsound_packed(const qs_kb_t *kb, const uint8_t *packed, uint32_t split, const uint8_t *rest) {
    k_kb = kb, k_packed = packed, k_rest = rest - split, k_split = split;
    for (int i = 0; i < 19; i++) k_now[i].block = ~0u;
}

#ifdef QSOUND_RICE
typedef struct { uint8_t *to; uint32_t acc; unsigned in; } bits_t;
static void bits(bits_t *b, uint32_t v, unsigned n) {      /* (24 at most) */
    b->acc |= v << b->in;
    for (b->in += n; b->in >= 8; b->in -= 8, b->acc >>= 8) *b->to++ = (uint8_t)b->acc;
}
#define RICE_MOST 15u              /* a code's high part */

uint32_t qsound_pack(const int8_t *s, int before, qs_kb_t *kb, uint8_t *to) {
    (void)before;
    uint8_t *const from = to;
    for (int b = 0; b < 16; b++, s += 64) {
        int8_t v[3][64];
        unsigned best = ~0u, how = 0;
        for (int i = 0; i < 64; i++) {
            v[0][i] = s[i];
            v[1][i] = (int8_t)(i ? s[i] - s[i - 1] : 0);
            v[2][i] = (int8_t)(i ? v[1][i] - v[1][i - 1] : 0);
        }
        for (unsigned o = 0; o < 3; o++) {
            unsigned all = 0, most = 0, sum = 0;
            for (int i = 0; i < 64; i++) {
                const int x = v[o][i];
                const unsigned z = (unsigned)(x < 0 ? -2 * x - 1 : 2 * x);
                all |= (unsigned)(x < 0 ? ~x : x), sum += z;
                if (z > most) most = z;
            }
            const unsigned kind = o == 2 ? 0x30 : o << 4, more = o ? 8 : 0;
            const unsigned n = !most ? 0 : all ? 33u - (unsigned)__builtin_clz(all) : 1;
            if (n * 64 + more < best) best = n * 64 + more, how = kind | n;
            if (!most) continue;
            unsigned k = 0;
            while (k < 6 && sum >> (k + 1) >= 64) k++;
            for (unsigned last = k + 1, r = k ? k - 1 : 0; r <= last && r < 8; r++) {
                if (most >> r > RICE_MOST) continue;
                unsigned t = more + 64 * (r + 1);
                for (int i = 0; i < 64; i++) t += (unsigned)(v[o][i] < 0 ? -2 * v[o][i] - 1 : 2 * v[o][i]) >> r;
                if (t < best) best = t, how = kind | 0x40 | r;
            }
        }
        bits_t w = {to, 0, 0};
        const int8_t *const x = v[how & 0x20 ? 2 : how >> 4 & 1];
        const unsigned n = how & 15;
        if (how & 0x10) bits(&w, (uint8_t)s[0], 8);
        for (int i = 0; i < 64; i++) {
            if (how & 0x40) {
                const unsigned z = (unsigned)(x[i] < 0 ? -2 * x[i] - 1 : 2 * x[i]);
                bits(&w, 1u << (z >> n), (z >> n) + 1);
                bits(&w, z & ((1u << n) - 1), n);
            } else if (n) bits(&w, (uint8_t)x[i] & ((1u << n) - 1), n);
        }
        if (w.in) bits(&w, 0, 8 - w.in);
        kb->how[b] = (uint8_t)how, kb->len[b] = (uint8_t)(w.to - to);
        to = w.to;
    }
    return (uint32_t)(to - from);
}

HOT static void unpack(int voice, uint32_t block) {
    const qs_kb_t *const kb = &k_kb[block >> 4];
    const unsigned b = block & 15, how = kb->how[b], n = how & 15;
    uint32_t at = kb->at;
    const uint8_t *p = (at >= k_split ? k_rest : k_packed) + at;
    for (unsigned i = 0; i < b; i++) p += kb->len[i];
    int8_t *const s = k_now[voice].s;
    k_now[voice].block = block;
    int was = how & 0x10 ? (int8_t)*p++ : 0, step = 0;
    if (!(how & 0x4f)) {
        memset(s, was, 64);
        return;
    }
    uint32_t acc = 0;
    unsigned in = 0;
#define NEXT(v) do { \
        while (in <= 24) acc |= (uint32_t)*p++ << in, in += 8; \
        if (how & 0x40) { \
            const unsigned q = (unsigned)__builtin_ctz(acc); \
            acc >>= q + 1; \
            const unsigned z = q << n | (acc & ((1u << n) - 1)); \
            acc >>= n, in -= q + 1 + n; \
            v = (int)(z >> 1) ^ -(int)(z & 1); \
        } else v = (int32_t)(acc << (32 - n)) >> (32 - n), acc >>= n, in -= n; \
    } while (0)
    int v;
    if (how & 0x20) for (int i = 0; i < 64; i++) { NEXT(v); step += v; s[i] = (int8_t)(was += step); }
    else if (how & 0x10) for (int i = 0; i < 64; i++) { NEXT(v); s[i] = (int8_t)(was += v); }
    else for (int i = 0; i < 64; i++) { NEXT(v); s[i] = (int8_t)v; }
#undef NEXT
}
#else
uint32_t qsound_pack(const int8_t *s, int before, qs_kb_t *kb, uint8_t *to) {
    uint8_t *const from = to;
    for (int b = 0; b < 16; b++, s += 64) {
        int8_t step[64];
        unsigned as_is = 0, steps = 0;        /* the bits that are not the sign's */
        kb->before[b] = (int8_t)before;
        for (int i = 0; i < 64; i++) {
            step[i] = (int8_t)(s[i] - before);
            before = s[i];
            as_is |= (unsigned)(s[i] < 0 ? ~s[i] : s[i]) | (s[i] ? 0x100u : 0), steps |= (unsigned)(step[i] < 0 ? ~step[i] : step[i]) | (step[i] ? 0x100u : 0);
        }
        const unsigned n0 = as_is ? as_is & 0xff ? 33u - (unsigned)__builtin_clz(as_is & 0xff) : 1 : 0;
        const unsigned n1 = steps ? steps & 0xff ? 33u - (unsigned)__builtin_clz(steps & 0xff) : 1 : 0;
        const bool d = n1 < n0;
        const unsigned n = d ? n1 : n0;
        kb->how[b] = (uint8_t)(n | (d ? 0x10 : 0));
        const int8_t *v = d ? step : s;
        uint32_t acc = 0;
        unsigned in = 0;
        for (int i = 0; n && i < 64; i++) {
            acc |= ((uint32_t)(uint8_t)v[i] & ((1u << n) - 1)) << in;
            for (in += n; in >= 8; in -= 8, acc >>= 8) *to++ = (uint8_t)acc;
        }
    }
    return (uint32_t)(to - from);
}

HOT static void unpack(int voice, uint32_t block) {
    const qs_kb_t *const kb = &k_kb[block >> 4];
    const unsigned b = block & 15, how = kb->how[b], n = how & 15;
    uint32_t at = kb->at;
    for (unsigned i = 0; i < b; i++) at += (kb->how[i] & 15u) * 8;
    const uint8_t *p = (at >= k_split ? k_rest : k_packed) + at;
    int8_t *const s = k_now[voice].s;
    k_now[voice].block = block;
    if (!n) {
        memset(s, how & 0x10 ? kb->before[b] : 0, 64);
        return;
    }
    uint32_t acc = 0;
    unsigned in = 0;
    int was = kb->before[b];
    const unsigned up = 32 - n;
    for (int i = 0; i < 64; i++) {
        while (in < n) acc |= (uint32_t)*p++ << in, in += 8;
        const int v = (int32_t)(acc << up) >> up;
        acc >>= n, in -= n;
        s[i] = (int8_t)(was = how & 0x10 ? was + v : v);
    }
}
#endif

INLINE int sample(int voice, unsigned bank, unsigned a) {
    const uint32_t at = ((bank & 0x7fff) << 16 | (a & 0xffff)) & q_mask;
    if (k_now[voice].block != at >> 6) unpack(voice, at >> 6);
    return k_now[voice].s[at & 63] * 256;
}
#else
INLINE int sample(int voice, unsigned bank, unsigned a) {
    (void)voice;
    return (int8_t)q_rom[((bank & 0x7fff) << 16 | (a & 0xffff)) & q_mask] * 256;
}
#endif

INLINE int adpcm(int k, qs_adpcm_t *c, int was, bool second) {
    int n;
    if (!second) {
        if (c->at == c->end) c->now = 0;
        if (c->flag) was = 0, c->flag = 0, c->step = 10, c->now = c->volume, c->at = c->start;
        n = sample(16 + k, c->bank, c->at) >> 12;
    } else {
        n = (int8_t)(sample(16 + k, c->bank, c->at++) >> 4) >> 4;
    }
    int d = ((1 + 2 * (n < 0 ? -n : n)) * c->step) >> 1;
    d = clamp((n <= 0 ? -d : d) + was, -32768, 32767);
    c->step = (int16_t)clamp((int16_t)(dsp((unsigned)(ADPCM + 8 + n)) * c->step >> 6), 1, 2000);
    return (int16_t)((d * c->now) >> 16);
}

/* the products' sum, two at a time where the CPU can (the sum wraps, as the shift below would have it) */
INLINE uint32_t mac(const int16_t *t, const int16_t *l, int n) {
    uint32_t sum = 0;
#ifdef __ARM_FEATURE_DSP
    typedef struct __attribute__((packed)) { int32_t v; } two_t;      /* (at an odd halfword, too) */
#define TWO(i) sum = (uint32_t)__smlad(((const two_t *)(const void *)(t + (i)))->v, ((const two_t *)(const void *)(l + (i)))->v, (int32_t)sum)
    for (; n >= 8; n -= 8, t += 8, l += 8) TWO(0), TWO(2), TWO(4), TWO(6);
#undef TWO
#endif
    for (; n > 0; n--) sum += (uint32_t)(*t++ * *l++);
    return sum;
}

HOT static int fir(qs_fir_t *f, int in) {
    const int n = f->taps - 1, p = f->pos;
    uint32_t sum = mac(f->tap, f->line + p, n - p);
    sum += mac(f->tap + (n - p), f->line, p);
    sum += (uint32_t)(f->tap[n] * in);
    f->line[p] = (int16_t)in;
    f->pos = (int16_t)(p + 1 >= n ? 0 : p + 1);
    return (int32_t)-(sum << 2);
}

INLINE int delay(qs_delay_t *d, int in) {
    d->line[d->wr++] = (int16_t)(in >> 16);
    if (d->wr >= 51) d->wr = 0;
    const int out = d->line[d->rd++] * d->volume;
    if (d->rd >= 51) d->rd = 0;
    return out;
}
static void delay_new(qs_delay_t *d) {
    const int r = (int16_t)(d->wr - d->delay) % 51;
    d->rd = (int16_t)(r < 0 ? r + 51 : r);
}

HOT static void normal(qsound_t *q, int16_t *lr) {
    q->echo_len = (int16_t)clamp(q->echo_end - (q->state == S_NORMAL2 ? 0x53c : 0x554), 0, 1024);
    uint32_t to_echo = 0;
    for (int i = 0; i < 16; i++) {
        qs_voice_t *c = &q->v[i];
        const int out = c->volume ? (int16_t)((c->volume * sample(i, c->bank, (uint16_t)c->addr)) >> 14) : 0;
        q->out[i] = (int16_t)out;
        to_echo += (uint32_t)(out * c->echo) << 2;
        int32_t p = c->rate + (int32_t)((uint32_t)(int32_t)c->addr << 12 | c->phase >> 4);
        if (p >> 12 >= c->end) p -= c->loop_len * 4096;
        p = clamp(p, -0x8000000, 0x7ffffff);
        c->addr = (int16_t)(p >> 12), c->phase = (uint16_t)(p << 4);
    }
    const int k = q->count % 3;
    q->out[16 + k] = (int16_t)adpcm(k, &q->a[k], q->out[16 + k], q->count / 3);

    /* the echo */
    int old = q->echo[q->echo_pos];
    const int last = q->echo_last;
    q->echo_last = (int16_t)old;
    old = (old + last) >> 1;
    q->echo[q->echo_pos++] = (int16_t)((int32_t)(to_echo + ((uint32_t)(old * q->echo_back) << 2)) >> 16);
    if (q->echo_pos >= q->echo_len) q->echo_pos = 0;
    const int echo = (int16_t)old;

    /* each voice's four gains, kept from the DSP's ROM for the place it is at */
    static struct { uint32_t pan; int16_t dry[2], wet[2]; } gain[19];
    int32_t sum_dry[2] = {echo * 16384, plain ? echo * 16384 : 0}, sum_wet[2] = {0, plain ? 0 : echo * 16384};
    for (int i = 0; i < 19; i++) {
        const int s = q->out[i];
        if (!s || q->mute >> (i > 15) & 1) continue;
        if (gain[i].pan != (q->pan[i] | 0x10000u)) {
            const unsigned at = q->pan[i];
            gain[i].pan = at | 0x10000u;
            for (unsigned ch = 0; ch < 2; ch++) gain[i].dry[ch] = (int16_t)dsp(at + ch * SIDE), gain[i].wet[ch] = (int16_t)dsp(at + ch * SIDE + WET);
        }
        sum_dry[0] -= s * gain[i].dry[0], sum_dry[1] -= s * gain[i].dry[1];
        if (!plain) sum_wet[0] -= s * gain[i].wet[0], sum_wet[1] -= s * gain[i].wet[1];
    }
    for (int ch = 0; ch < 2; ch++) {
        int32_t wet = sum_wet[ch], dry = sum_dry[ch];
        dry = clamp(dry, -0x1fffffff, 0x1fffffff) * 4;
        wet = clamp(wet, -0x1fffffff, 0x1fffffff) * 4;
        if (!plain) {
            wet = fir(&q->fir[ch], wet >> 16);
            if (q->state == S_NORMAL2) dry = fir(&q->alt[ch], dry >> 16);
        }
        const int out = (int32_t)((uint32_t)(delay(&q->wet[ch], wet) + delay(&q->dry[ch], dry)) + 0x2000u) >> 14;
        lr[ch] = (int16_t)clamp(out, -0x7fff, 0x7fff);
        if (q->delay_update) delay_new(&q->wet[ch]), delay_new(&q->dry[ch]);
    }
    q->delay_update = 0;
    if (++q->count > 5) q->count = 0, q->state = q->next;
}

HOT void qsound_sample(qsound_t *q, int16_t *lr) {
    switch (q->state) {
    case S_NORMAL1: case S_NORMAL2: normal(q, lr); return;
    case S_REFRESH1:
        for (int i = 0; i < 2; i++) taps(&q->fir[i], 95);
        q->state = q->next = S_NORMAL1;
        break;
    case S_REFRESH2:
        for (int i = 0; i < 2; i++) taps(&q->fir[i], 45), taps(&q->alt[i], 44);
        q->state = q->next = S_NORMAL2;
        break;
    default: start(q); break;
    }
    lr[0] = lr[1] = 0;
}

void qsound_loaded(qsound_t *q) { q->mute = 0; }
