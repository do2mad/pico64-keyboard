// Pico64 Keyboard – text feed: types text in BT-64 macro syntax
// Copyright (c) 2026 Martin Oswald (1mhz.de) - SPDX-License-Identifier: MIT
#ifndef PICO64_TEXTFEED_H
#define PICO64_TEXTFEED_H

#include <stddef.h>
#include <stdbool.h>
#include "matrix.h"

#define TEXTFEED_MAX 1024

bool textfeed_start(const char *text, size_t len);  // false if busy or too long
bool textfeed_busy(void);
void textfeed_abort(void);
// Next keyboard state to show (press / release steps). Returns false when done.
bool textfeed_next(kb_state_t *out);
/** Macros (makro.c): the key presses of a text (same syntax), one state each. Not while typing. */
size_t textfeed_parse(const char *text, size_t n, kb_state_t *out, size_t max);
/** Macros: the text for one key (matrix code PA*8+PB) with / without SHIFT, false = none. */
bool textfeed_key_text(uint8_t code, bool shift, char *out, size_t n);

#endif
