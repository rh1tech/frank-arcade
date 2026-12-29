/*
 * frank-arcade — the flash after the firmware, for a machine's store
 * (machine_store_t), written with the picture on.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdbool.h>

/* core 1 out of the way (its line interrupts go on) while core 0 writes */
void flash_store_begin(bool first);   /* first: from its start */
void flash_store_end(void);
/* it is all there: sign it; is it still, as signed? */
bool flash_store_stamp(void);
bool flash_store_whole(void);
