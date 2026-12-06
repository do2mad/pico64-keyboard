// Pico64 Keyboard – macros on CTRL + F1..F8, recorded on the keyboard
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
#ifndef PICO64_MAKRO_H
#define PICO64_MAKRO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "matrix.h"

#define MAKRO_SLOTS 8
#define MAKRO_MAX   500          // key presses per slot

void makro_init(void);                              // reads the flash sectors

/** Keys from the app / Bluetooth / cable (c64ctl_filter, not while text or a macro is typed):
 *  CTRL + F-key is acted on, and its F-key does not reach the C64. */
void makro_injected(kb_state_t *s);
/** New state of the real C64 keyboard (c64ctl.c, from its watch of the C64's scan). */
void makro_real(const kb_state_t *s);
/** From the main loop (c64ctl_poll, every 20 ms): hold times, flash, typing, playing. */
void makro_poll(void);

/** Playback for keys.c: next state to show and for how long; false = done. */
bool makro_busy(void);
bool makro_next(kb_state_t *out, uint32_t *ms);
void makro_abort(void);

/** Console: !m list, !m<1..8> show, !m<n> <text> set, !m<n>- empty, !mr<n> record, !mp<n> play. */
bool makro_command(const char *cmd, size_t len);
void makro_dump(void);              // !? (web console): #mac <F 1..8> <text>

#endif
