/*
 * frank-arcade — the machine's sound: made on core 1 between the video's
 * interrupts (machine.audio), out at 44.1 kHz through frank_audio (sound.c).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/* the output of the settings (AOUT_*) */
void sound_apply_output(void);
bool sound_output_available(int aout);
void sound_apply_volume(void);

/* core 1's: a piece of the work */
void sound_idle(void);
bool sound_early(void);        /* core 0, before its frame is due: some of the sound, if that is its work (machine.sound_core0, sound_both) */
/* a frame of the machine has run: its sound queued for core 1 */
void sound_frame(void);
/* core 1 has made all that was queued and leaves the machine's sound alone
 * until the next sound_frame() */
void sound_drain(void);

typedef struct {
    uint32_t pushed, waited, lost, idle_us, played;
} sound_stat_t;
void sound_stat(sound_stat_t *s);   /* since the last call */
