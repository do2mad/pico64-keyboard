// Pico64 Keyboard – C64 keyboard matrix and joystick emulation (core 1)
// Copyright (c) 2026 Martin Oswald (1mhz.de) - SPDX-License-Identifier: MIT
#ifndef PICO64_MATRIX_H
#define PICO64_MATRIX_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Pin assignment (only GP0..GP22 are 5 V tolerant and free on the Pico 2 W;
// GP26..GP28 are ADC pins and NOT 5 V tolerant - never connect C64 lines there)
#define PIN_PA_BASE   0    // GP0..GP7  <-> C64 CIA1 PA0..PA7 (columns; read, and pulled low for joystick 2)
#define PIN_PB_BASE   8    // GP8..GP15  -> C64 CIA1 PB0..PB7 (rows, open drain: low or released)
#define PIN_RESTORE   16   // GP16       -> C64 RESTORE (open drain)

// Complete keyboard state: cols[n] = PB rows pressed in PA column n
typedef struct {
    uint8_t cols[8];
    bool    restore;
} kb_state_t;

// C64 matrix positions (PA column, PB row) of the modifier keys
#define KB_LSHIFT_COL 1
#define KB_LSHIFT_ROW 7
#define KB_RSHIFT_COL 6
#define KB_RSHIFT_ROW 4
#define KB_CMDR_COL   7
#define KB_CMDR_ROW   5
#define KB_CTRL_COL   7
#define KB_CTRL_ROW   2

// Joystick bits - identical to the CIA bit positions:
// port 1 = PB0..PB4, port 2 = PA0..PA4
#define JOY_UP    0x01
#define JOY_DOWN  0x02
#define JOY_LEFT  0x04
#define JOY_RIGHT 0x08
#define JOY_FIRE  0x10

void matrix_init(void);                     // set up pins (all released)
void matrix_start_c64(void);                // C64 mode: start core 1 (matrix emulation)

// USB keyboard mode (Pico not in a running C64, powered by USB)
bool matrix_detect_c64(uint32_t ms, void (*idle)(void));   // true = a C64 scans the keyboard
void matrix_start_usb(void);                // core 1 scans the real C64 keyboard
bool matrix_usb_mode(void);
bool matrix_c64_seen(void);                 // USB mode: a C64 started scanning
void matrix_scan_get(kb_state_t *out);      // USB mode: debounced real keyboard
const kb_state_t *matrix_virtual(void);     // USB mode: keys from app / Bluetooth
void matrix_apply(const kb_state_t *s);     // publish a new keyboard state
uint8_t matrix_own_rows(uint8_t pa);        // PB rows the Pico pulls for this PA value (keys, joystick 1)
/** Around a flash write (core 1 is paused for ~50 ms and its lines stay as they are): before,
 *  all key lines are released (an empty table), after, the keys come back. */
void matrix_flash_begin(void);
void matrix_flash_end(void);
void matrix_release_all(void);
void matrix_set_joystick(uint8_t port1, uint8_t port2);   // JOY_* bits, 0 = released

// "Both directions" (also reverse scans: PB driven, PA read), on by default, stored
bool matrix_bidir(void);
uint32_t matrix_blank_us(void);            // blank time in us (!rt)
/** Console: "!r" status, "!r0"/"!r1" off/on (restarts), "!rt<us>" blank time. */
bool matrix_bidir_command(const char *cmd, size_t len);

static inline void kb_press(kb_state_t *s, uint8_t col, uint8_t row) {
    s->cols[col & 7] |= (uint8_t)(1u << (row & 7));
}

/** Press the key with matrix code PA*8+PB (0..63). */
static inline void kb_press_code(kb_state_t *s, uint8_t code) {
    if (code < 64) kb_press(s, code >> 3, code & 7);
}

#endif
