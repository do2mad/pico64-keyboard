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
    uint8_t ctl_on;         // kernal switch / reset (c64ctl.c): 1 = on, else off (default)
    uint8_t kernal;         // 0..7 = kernal 1..8, else 0
    uint16_t reset_ms;      // reset pulse in ms, out of range = 250
    uint8_t ctl_real;       // 0 = keys only from app / Bluetooth / cable, else also the real C64 keyboard (default)
    uint8_t blank_us;       // both directions: blank time 1..BLANK_US_MAX us, else default (0.15.1)
    uint8_t kmode7;         // 1 = C64C 28-pin switch (7 kernals, bank 0 = BASIC, push-pull), 2 = C64U buttons (0.15.2), else 8 kernals (0.15.1)
} settings_t;

/** Settings from flash (defaults if never saved). */
settings_t settings_get(void);
/** Write to flash. Returns 0 if ok (pauses core 1 for ~50 ms while erasing). */
int settings_save(const settings_t *s);

#endif
