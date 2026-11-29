// Pico64 Keyboard – settings in a flash sector of their own
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
#ifndef PICO64_SETTINGS_H
#define PICO64_SETTINGS_H

#include <stdint.h>
#include <stdbool.h>

#define SETTINGS_UNSET 0xFFu

typedef struct {
    uint8_t bidir;          // 1 = both directions (default), 0 = normal only
    uint8_t usb_out;        // USB keyboard output (usb_mode.c), SETTINGS_UNSET = default
} settings_t;

/** Settings from flash (defaults if never saved). */
settings_t settings_get(void);
/** Write to flash. Returns 0 if ok (pauses core 1 for ~50 ms while erasing). */
int settings_save(const settings_t *s);

#endif
