// Pico64 Keyboard – C64 control: kernal switching (A13..A15), RESET and hard reset (EXROM)
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
#ifndef PICO64_C64CTL_H
#define PICO64_C64CTL_H

#include <stdbool.h>
#include <stddef.h>
#include "matrix.h"

/** Right after matrix_init(): if switched on, set the kernal lines at once. */
void c64ctl_init(void);
/** Called with every new keyboard state (C64 mode): RESTORE + 1..8 / RESTORE held are acted on;
 *  the digit does not reach the C64 while RESTORE is held. */
void c64ctl_filter(kb_state_t *s);
/** C64 mode, after core 1 runs: start watching the real keyboard scan (PIO). */
void c64ctl_start(void);
/** From the main loop (console timer): carry out keys seen on the real C64 keyboard. */
void c64ctl_poll(void);
/** Console: !k status, !kk1 / !kk0 real C64 keyboard on / off, !k1 / !k0 on / off (stored), !kn<1..8> kernal, !kr reset, !kh hard reset, !km7 / !km8 C64C (7 kernals) / normal,
 *  !kmu C64U buttons (GP18 freeze, GP19 menu, GP20 reset), !ku menu, !kf freeze, !kp power off, !kt<ms> reset length. */
bool c64ctl_command(const char *cmd, size_t len);
/** Jumper GP22 - GND seen at power-on (C64U): always C64 mode, never the USB keyboard. */
bool c64ctl_c64u_jumper(void);
void c64ctl_dump(void);             // !? (web console)

#endif
