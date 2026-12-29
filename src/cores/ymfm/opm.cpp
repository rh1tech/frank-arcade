/*
 * frank-arcade — the YM2151 (opm.h) on ymfm.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later (ymfm: BSD-3-Clause)
 */
#include "opm.h"

#include <new>

#include "machines/machine.h"
#include "ymfm_opm.h"
#ifdef OPM_FAST
#include "ymfm_fm.ipp"
#include "opm_fast.h"
#endif

#define HOT ARC_HOT("opm")

/* ---- the bus side: ymfm_fm.ipp's engine_mode_write, update_timer and
 * engine_timer_expired without the sound (the timers are its 64-clock ones) ---- */

static void timer(opm_bus_t *b, int t, uint32_t now, bool enable) {
    if (!enable) {
        b->running[t] = 0;
    } else if (!b->running[t]) {
        uint32_t period = t == 0 ? 1024u - b->ta : 16u * (256u - b->tb) - ((now >> 6) & 15);
        b->due[t] = now + period * 64;
        b->running[t] = 1;
    }
}

static void run(opm_bus_t *b, uint32_t now) {
    for (int t = 0; t < 2; t++)
        while (b->running[t] && (int32_t)(now - b->due[t]) >= 0) {
            if (b->mode & (4 << t)) b->status |= (uint8_t)(1 << t);
            b->due[t] += (t == 0 ? 1024u - b->ta : 16u * (256u - b->tb)) * 64;
        }
    if (b->busy && (int32_t)(now - b->busy_end) >= 0) b->busy = 0;
}

void opm_bus_reset(opm_bus_t *b) { memset(b, 0, sizeof *b); }

void opm_bus_data(opm_bus_t *b, uint32_t now, uint8_t v) {
    run(b, now);
    switch (b->address) {
    case 0x10: b->ta = (uint16_t)((b->ta & 3) | v << 2); break;
    case 0x11: b->ta = (uint16_t)((b->ta & 0x3fc) | (v & 3)); break;
    case 0x12: b->tb = v; break;
    case 0x14:
        b->mode = v;
        if (v & 0x20) b->status &= (uint8_t)~2;
        if (v & 0x10) b->status &= (uint8_t)~1;
        timer(b, 1, now, v & 2);
        timer(b, 0, now, v & 1);
        break;
    default: break;
    }
    b->busy = 1;
    b->busy_end = now + 64;
}

uint8_t opm_bus_status(opm_bus_t *b, uint32_t now) {
    run(b, now);
    return (uint8_t)(b->status | (b->busy ? 0x80 : 0));
}

bool opm_bus_irq(opm_bus_t *b, uint32_t now) {
    run(b, now);
    return b->status & 3;
}

uint32_t opm_bus_next(const opm_bus_t *b, uint32_t now, uint32_t most) {
    for (int t = 0; t < 2; t++)
        if (b->running[t] && b->mode & (4 << t) && !(b->status >> t & 1)) {
            const int32_t d = (int32_t)(b->due[t] - now);
            if (d < (int32_t)most) most = d > 1 ? (uint32_t)d : 1u;
        }
    return most;
}

/* ---- the sound ---- */

namespace {
/* the timers matter to the sound only for CSM: ymfm's own, by the samples made */
struct host : ymfm::ymfm_interface {
    int32_t left[2] = {-1, -1};
    void ymfm_set_timer(uint32_t t, int32_t clocks) override { left[t] = clocks; }
    void tick() {
        for (int t = 0; t < 2; t++)
            if (left[t] >= 0 && (left[t] -= 64) <= 0) m_engine->engine_timer_expired((uint32_t)t);
    }
};
host h;
alignas(8) uint8_t room[sizeof(ymfm::ym2151)];
ymfm::ym2151 *chip;
#ifdef OPM_FAST
ymfm::opm_fast fast;
#endif
}   // namespace

void opm_reset(void) {
    if (!chip) chip = new (room) ymfm::ym2151(h);
    h.left[0] = h.left[1] = -1;
    chip->reset();
}

void opm_write(uint8_t reg, uint8_t v) {
#ifdef OPM_FAST
    fast.write(*chip, reg, v);
#else
    chip->write_address(reg);
    chip->write_data(v);
#endif
}

HOT void opm_generate(int32_t *lr, int n) {
#ifdef OPM_FAST
    for (; n--; lr += 2) {
        fast.generate(*chip, lr);
#else
    ymfm::ym2151::output_data o;
    for (; n--; lr += 2) {
        chip->generate(&o);
        lr[0] = o.data[0], lr[1] = o.data[1];
#endif
        h.tick();
    }
}

size_t opm_state_size(void) {
    static size_t n;
    if (!n) {
        std::vector<uint8_t> v;
        ymfm::ymfm_saved_state s(v, true);
        chip->save_restore(s);
        n = v.size() + sizeof h.left;
    }
    return n;
}

void opm_state(uint8_t *s, bool save) {
    std::vector<uint8_t> v;
    if (save) {
        ymfm::ymfm_saved_state st(v, true);
        chip->save_restore(st);
        memcpy(s, v.data(), v.size());
        memcpy(s + v.size(), h.left, sizeof h.left);
    } else {
        v.assign(s, s + opm_state_size() - sizeof h.left);
        ymfm::ymfm_saved_state st(v, false);
        chip->save_restore(st);
        memcpy(h.left, s + v.size(), sizeof h.left);
        chip->invalidate_caches();
    }
}
