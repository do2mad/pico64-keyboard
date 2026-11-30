// Pico64 Keyboard – C64 control: kernal switching (A13..A15), RESET and hard reset (EXROM)
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
#ifndef PICO64_C64CTL_H
#define PICO64_C64CTL_H

#include <stdbool.h>
#include <stddef.h>
#include "matrix.h"

/** Right after matrix_init(): if switched on, set the kernal lines at once. */
void c64ctl_init(void);
/** Called with every new keyboard state (C64 mode): CTRL + C= + 1..8 / R / H are acted on and
 *  removed from the state, so they do not reach the C64. */
void c64ctl_filter(kb_state_t *s);
/** Console: !k status, !k1 / !k0 on / off (stored), !kn<1..8> kernal, !kr reset, !kh hard reset,
 *  !kt<ms> reset length. */
bool c64ctl_command(const char *cmd, size_t len);

#endif
