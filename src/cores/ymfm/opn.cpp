/*
 * frank-arcade — the FM half of YM2203s (opn.h) on ymfm.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later (ymfm: BSD-3-Clause)
 */
#include "opn.h"

#include <new>

#include "machines/machine.h"
#include "ymfm_opn.h"

#include "ymfm_fm.ipp"

namespace {
using engine = ymfm::fm_engine_base<ymfm::opn_registers>;
struct host : ymfm::ymfm_interface {};
host h;
alignas(8) uint8_t room[OPN_CHIPS][sizeof(engine)];
engine *chip[OPN_CHIPS];
}   // namespace

void opn_reset(void) {
    for (int i = 0; i < OPN_CHIPS; i++) {
        if (!chip[i]) chip[i] = new (room[i]) engine(h);
        chip[i]->reset();
    }
}

void opn_write(int c, uint8_t reg, uint8_t v) { chip[c]->write(reg, v); }

#ifdef PICO_ON_DEVICE
__attribute__((section(".time_critical.opn"), flatten))
#endif
static int32_t one(engine *e) {
    engine::output_data o;
    e->clock(engine::ALL_CHANNELS);
    e->output(o.clear(), 0, 32767, engine::ALL_CHANNELS);
    o.roundtrip_fp();
    return o.data[0];
}

ARC_HOT("opn") int32_t opn_sample(void) {
    int32_t s = 0;
    for (int i = 0; i < OPN_CHIPS; i++) s += one(chip[i]);
    return s;
}

size_t opn_state_size(void) {
    static size_t n;
    if (!n) {
        std::vector<uint8_t> v;
        ymfm::ymfm_saved_state s(v, true);
        for (int i = 0; i < OPN_CHIPS; i++) chip[i]->save_restore(s);
        n = v.size();
    }
    return n;
}

void opn_state(uint8_t *s, bool save) {
    std::vector<uint8_t> v;
    if (!save) v.assign(s, s + opn_state_size());
    ymfm::ymfm_saved_state st(v, save);
    for (int i = 0; i < OPN_CHIPS; i++) chip[i]->save_restore(st);
    if (save) memcpy(s, v.data(), v.size());
    else for (int i = 0; i < OPN_CHIPS; i++) chip[i]->invalidate_caches();
}
