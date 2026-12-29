/*
 * frank-arcade — the 68000's state as plain words, for save states.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <stdint.h>
#define M68K_STATE_WORDS 24
void m68k_state_get(uint32_t s[M68K_STATE_WORDS]);
void m68k_state_set(const uint32_t s[M68K_STATE_WORDS]);
