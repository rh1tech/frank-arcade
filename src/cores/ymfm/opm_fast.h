/*
 * frank-arcade — the YM2151's samples made fast (OPM_FAST), out of ymfm's own
 * state and to the bit what ym2151::generate() makes: a write prepares its
 * channel only, an envelope is looked at when it is due, an operator's step
 * with vibrato is worked out when the LFO's value changes, and a silent
 * channel or operator costs nothing.
 *
 * After ymfm (Aaron Giles; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

namespace ymfm {

struct opm_fast {
    using op_t = fm_operator<opm_registers>;
    using eng_t = ym2151::fm_engine;
    static constexpr uint32_t QUIET = 0x380, NOTHING = 0x340;   /* (an attenuation of 13 bits or more: 0) */
    static constexpr int32_t NO_PM = 0x7fffffff;

    struct oper { op_t *p; uint32_t step; int32_t pm; uint16_t level, due; bool dynamic, am; };
    struct chan { oper op[4]; uint16_t ways; uint8_t fb, am_shift; bool any, noise; int32_t left, right; };
    chan ch[8];
    uint32_t touched;              /* channels written to */
    bool recheck;                  /* which are silent: any write has it looked at */

    static inline __attribute__((always_inline)) void level(oper &o) {
        const uint32_t a = o.p->m_env_attenuation;
        o.level = (uint16_t)(a > QUIET ? 0xffff : a + o.p->m_cache.total_level);
    }

    void write(ym2151 &c, uint8_t reg, uint8_t v) {
        eng_t &e = c.m_fm;
        const uint32_t was = e.m_modified_channels;
        c.write_address(reg);
        c.write_data(v);
        if (was || !e.m_modified_channels) return;
        e.m_modified_channels = 0, e.m_prepare_count = 0, recheck = true;
        touched |= reg >= 0x20 ? 1u << (reg & 7) : reg == 8 ? 1u << (v & 7) : reg == 0x19 || reg == 0x1a ? 0xffu : 0u;
    }

    void prepare(eng_t &e) {
        if (!recheck || e.m_modified_channels) touched = 0xff;
        opm_registers &r = e.m_regs;
        e.m_active_channels = 0;
        for (uint32_t c = 0; c < 8; c++) {
            chan &h = ch[c];
            auto &k = *e.m_channel[c];
            bool on = false;
            for (int i = 0; i < 4; i++) {
                oper &o = h.op[i];
                op_t *const p = o.p = k.m_op[i];
                if (touched >> c & 1) {
                    p->prepare();
                    p->m_ssg_inverted = 0;
                    o.dynamic = p->m_cache.phase_step == opdata_cache::PHASE_STEP_DYNAMIC;
                    o.step = p->m_cache.phase_step, o.pm = NO_PM, o.due = 0;
                    o.am = r.op_lfo_am_enable(p->m_opoffs);
                    level(o);
                }
                on |= p->m_env_state != EG_RELEASE || p->m_env_attenuation < QUIET;
            }
            if (on) e.m_active_channels |= 1u << c;
            if (!(touched >> c & 1)) continue;
            /* op 2's input, 3's, 4's: an index into out[]; the first three heard */
            static const uint16_t ways[8] = {1 | 2 << 1 | 3 << 4, 0 | 5 << 1 | 3 << 4, 0 | 2 << 1 | 6 << 4, 1 | 0 << 1 | 7 << 4,
                                             1 | 0 << 1 | 3 << 4 | 2 << 7, 1 | 1 << 1 | 1 << 4 | 6 << 7, 1 | 6 << 7, 7 << 7};
            h.ways = ways[r.ch_algorithm(c)];
            const uint32_t fb = r.ch_feedback(c);
            h.fb = (uint8_t)(fb ? 10 - fb : 31);
            h.am_shift = (uint8_t)r.ch_lfo_am_sens(c);
            h.any = r.ch_output_any(c);
            h.left = -(int32_t)r.ch_output_0(c), h.right = -(int32_t)r.ch_output_1(c);
        }
        e.m_modified_channels = 0, e.m_prepare_count = 0;
        touched = 0, recheck = false;
    }

    static inline __attribute__((always_inline)) int32_t volume(const oper &o, const uint16_t *wave, int32_t mod, uint32_t am) {
        const uint32_t a = o.level + (o.am ? am : 0);
        if (a >= NOTHING) return 0;
        const uint32_t s = wave[((o.p->m_phase >> 10) + (uint32_t)mod) & 0x3ff];
        const int32_t v = (int32_t)attenuation_to_volume((s & 0x7fff) + (a << 2));
        return s & 0x8000 ? -v : v;
    }

    static inline __attribute__((always_inline)) int32_t clip(int32_t v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }

#ifdef PICO_ON_DEVICE
    __attribute__((section(".time_critical.opm_fast"), flatten))
#endif
    void generate(ym2151 &c, int32_t *lr) {
        eng_t &e = c.m_fm;
        opm_registers &r = e.m_regs;
        e.m_total_clocks++;
        if (e.m_modified_channels || recheck || e.m_prepare_count++ >= 4096) prepare(e);
        uint32_t env = e.m_env_counter + 1;
        if ((env & 3) == 3) env++;
        e.m_env_counter = env;
        const bool tick = !(env & 3);
        env >>= 2;
        const int32_t pm = r.clock_noise_and_lfo();
        const uint32_t lfo_am = r.m_lfo_am, active = e.m_active_channels;
        const uint16_t *const wave = &r.m_waveform[0][0];
        int32_t left = 0, right = 0;
        for (uint32_t i = 0; i < 8; i++) {
            chan &h = ch[i];
            auto &k = *e.m_channel[i];
            const int32_t fb0 = k.m_feedback[0] = k.m_feedback[1], fb1 = k.m_feedback[1] = k.m_feedback_in;
            if (tick)
                for (oper &o : h.op) {
                    if (env & o.due) continue;
                    op_t *const p = o.p;
                    const uint32_t state = p->m_env_state, att = p->m_env_attenuation;
                    p->clock_envelope(env);
                    if (state != (uint32_t)p->m_env_state || att != p->m_env_attenuation) {
                        o.due = 0;
                        level(o);
                    } else {
                        const uint32_t sh = p->m_cache.eg_rate[state] >> 2;
                        o.due = (uint16_t)(sh < 11 ? (1u << (11 - sh)) - 1 : 0);
                    }
                }
            if (!(active >> i & 1)) continue;
            for (oper &o : h.op) {
                if (o.dynamic && o.pm != pm) o.pm = pm, o.step = r.compute_phase_step(i, o.p->m_opoffs, o.p->m_cache, pm);
                o.p->m_phase += o.step;
            }
            const uint32_t am = h.am_shift ? lfo_am << (h.am_shift - 1) : 0;
            int32_t out[8];
            out[0] = 0;
            out[1] = volume(h.op[0], wave, h.fb == 31 ? 0 : (fb0 + fb1) >> h.fb, am);
            k.m_feedback_in = (int16_t)out[1];
            if (!h.any) continue;
            const uint32_t w = h.ways;
            out[2] = volume(h.op[1], wave, out[w & 1] >> 1, am);
            out[5] = out[1] + out[2];
            out[3] = volume(h.op[2], wave, out[w >> 1 & 7] >> 1, am);
            out[6] = out[1] + out[3], out[7] = out[2] + out[3];
            int32_t v = i == 7 && r.noise_enable() ? h.op[3].p->compute_noise_volume(am) : volume(h.op[3], wave, out[w >> 4 & 7] >> 1, am);
            if (w & 1 << 7) v = clip(v + out[1]);
            if (w & 1 << 8) v = clip(v + out[2]);
            if (w & 1 << 9) v = clip(v + out[3]);
            left += v & h.left, right += v & h.right;
        }
        lr[0] = roundtrip_fp(left), lr[1] = roundtrip_fp(right);
    }
};

}   // namespace ymfm
