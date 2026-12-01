// Pico64 Keyboard – C64 control: kernal switching (A13..A15) and RESET
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
//
// Off by default (console !k1 switches it on, stored). While off, the pins are plain inputs and
// have no influence at all. Free pins of the Pico64 PCB V2 (wires to the Pico's pins):
//   GP18 (pin 24)  RESET of the C64      pulse low, length !kt<ms> (default 250 ms)
//   GP19 (pin 25)  A13 of a kernal switch
//   GP20 (pin 26)  A14
//   GP21 (pin 27)  A15
//   GP22 (pin 29)  EXROM (expansion port pin 9) for the hard reset: EXROM low, RESET pulse, EXROM
//                  released EXROM_EXTRA_MS after RESET. The kernal then does not see a "CBM80" in RAM
//                  at $8004 (programs that survive a reset) and starts BASIC. Like the "EXROM reset"
//                  of Sven Petersen's keyboard firmware (EXROM 300 ms longer low than RESET).
// All open drain like the C64 itself: pulled low or released (never driven to 5 V), GP18..22 are
// 5 V tolerant. The kernal switch needs its own pull-ups on A13..A15 (most have them).
// Kernal n (1..8) = EPROM bank n-1: A13..A15 = bits of n-1, a 0 bit pulls its line low - kernal 1 =
// all three lines low (the first 8 KB of the EPROM), kernal 8 = all released (high by the pull-ups).
// (0.15.0-test1/2 had it the other way round - Martin's EPROM: kernal 1 at the start.)
//
// Keys (only those the Pico64 types itself: app, Bluetooth keyboard, CBM2 Keyboard, C64 Keyboard
// Pico): CTRL + C= + 1..8 = kernal 1..8 (lines set, then RESET), CTRL + C= + R = RESET only,
// CTRL + C= + H = hard reset (with EXROM). While CTRL and C= are held, 1..8, R and H do not reach
// the C64. The chosen kernal is stored and set right
// at power-on, before the C64's own power-on reset ends.
//
// RESTORE combinations (since 0.15.0-test6, keys that do nothing on their own - no colour change):
//   RESTORE + F1..F8 = kernal 1..8 (F2/F4/F6/F8 = SHIFT + F1/F3/F5/F7)
//   RESTORE held >= 1.5 s, then released = RESET;  held >= 3 s = hard reset (EXROM)
// (like Sven Petersen's keyboard firmware). The real RESTORE is read on GP16 while the Pico does not
// pull it itself. For keys from the app etc. the F key does not reach the C64 while RESTORE is held.
//
// The same keys on the REAL C64 keyboard (since 0.15.0-test5, switch off with !kk0): a PIO state
// machine (c64ctl.pio) watches the C64's own keyboard scan - each time the C64 selects exactly one
// column, the rows that are low and not pulled by the Pico are real keys of that column. A timer
// (every 2 ms) collects them; a column counts for 150 ms after it was last seen. A row that is low
// in three or more columns at once is a joystick (port 1) or noise and is ignored. Works where the
// program scans the keyboard column by column (BASIC, most programs), not in a crashed C64. The
// real keys still reach the C64 (CTRL + 1 = black text etc.) - the reset follows anyway.

#include "c64ctl.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "settings.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "c64ctl.pio.h"

#define PIN_RESET   18
#define PIN_A13     19
#define PIN_EXROM   22
#define EXROM_EXTRA_MS 300
#define RESET_MS_DEF 250
#define SWITCH_DELAY_MS 20     // kernal lines switch this long after RESET went low
#define RESET_MS_MIN 20
#define RESET_MS_MAX 3000

// C64 matrix (PA column, PB row)
#define K_COL_CTRL 7
#define K_ROW_CTRL 2
#define K_COL_CMDR 7
#define K_ROW_CMDR 5
static const uint8_t digit_pos[8][2] = {   // 1..8: { column, row }
    {7, 0}, {7, 3}, {1, 0}, {1, 3}, {2, 0}, {2, 3}, {3, 0}, {3, 3},
};
#define K_COL_R 2
#define K_ROW_R 1
#define K_COL_H 3
#define K_ROW_H 5
static const uint8_t fkey_pos[4][2] = { {0, 4}, {0, 5}, {0, 6}, {0, 3} };   // F1, F3, F5, F7
#define K_COL_LSHIFT 1
#define K_ROW_LSHIFT 7
#define K_COL_RSHIFT 6
#define K_ROW_RSHIFT 4
#define RESTORE_RESET_US 1500000
#define RESTORE_HARD_US  3000000

// RESTORE combinations: returns 0..7 kernal (RESTORE + F key, newly pressed), 8 reset, 9 hard reset
// (RESTORE released after a long press), -1 nothing. st keeps the state per source.
typedef struct { bool restore; uint64_t since; uint8_t fprev; bool used; } rst_state_t;
static int restore_combo(rst_state_t *st, const kb_state_t *k, bool restore, uint64_t now) {
    int action = -1;
    if (restore && !st->restore) { st->since = now; st->used = false; st->fprev = 0; }
    if (restore) {
        bool shift = (k->cols[K_COL_LSHIFT] & (1u << K_ROW_LSHIFT)) || (k->cols[K_COL_RSHIFT] & (1u << K_ROW_RSHIFT));
        uint8_t f = 0;
        for (int i = 0; i < 4; i++) if (k->cols[fkey_pos[i][0]] & (1u << fkey_pos[i][1])) f |= (uint8_t)(1u << i);
        uint8_t fresh = f & ~st->fprev;
        st->fprev = f;
        for (int i = 0; i < 4; i++)
            if (fresh & (1u << i)) { action = i * 2 + (shift ? 1 : 0); st->used = true; break; }
    } else if (st->restore && !st->used) {
        uint64_t d = now - st->since;
        if (d >= RESTORE_HARD_US) action = 9;
        else if (d >= RESTORE_RESET_US) action = 8;
    }
    st->restore = restore;
    return action;
}
static rst_state_t rst_inj, rst_real;

static bool on, real_on;
static uint8_t kernal;                 // 0..7
static uint16_t reset_ms = RESET_MS_DEF;
static bool resetting;
static uint8_t prev_held;             // bit 0..7 = digit 1..8 held before
static bool prev_r, prev_h;

static bool held(const kb_state_t *s, int col, int row) { return s->cols[col] & (1u << row); }
static void release(kb_state_t *s);

static void lines_off(void) {
    for (uint p = PIN_RESET; p <= PIN_EXROM; p++) gpio_set_dir(p, GPIO_IN);
}

static void set_kernal_lines(void) {
    for (int b = 0; b < 3; b++)
        gpio_set_dir(PIN_A13 + b, (kernal >> b) & 1 ? GPIO_IN : GPIO_OUT);   // 0 bit = low
}

static int64_t exrom_end(alarm_id_t id, void *data) {
    (void)id; (void)data;
    gpio_set_dir(PIN_EXROM, GPIO_IN);
    resetting = false;
    return 0;
}

static int64_t reset_end(alarm_id_t id, void *data) {
    (void)id;
    gpio_set_dir(PIN_RESET, GPIO_IN);
    if (data) {                           // hard reset: EXROM stays low a little longer
        if (add_alarm_in_ms(EXROM_EXTRA_MS, exrom_end, NULL, true) < 0) exrom_end(0, NULL);
        return 0;
    }
    resetting = false;
    return 0;
}

static void reset_pulse(bool hard) {
    if (resetting) return;
    resetting = true;
    if (hard) gpio_set_dir(PIN_EXROM, GPIO_OUT);     // EXROM low first
    gpio_set_dir(PIN_RESET, GPIO_OUT);
    uint32_t ms = reset_ms < SWITCH_DELAY_MS + 20 ? SWITCH_DELAY_MS + 20 : reset_ms;   // room for the kernal switch
    if (add_alarm_in_ms(ms, reset_end, hard ? (void *)1 : NULL, true) < 0) reset_end(0, hard ? (void *)1 : NULL);
    printf("C64 %s (%u ms%s)\n", hard ? "hard reset" : "reset", reset_ms, hard ? ", EXROM +300 ms" : "");
}

// Kernal switch: RESET low first, the kernal lines change only while the CPU is held in reset
// (0.15.0-test3 switched first: for a few us the CPU ran code of the half-switched kernal and
// could scribble into RAM - SpeedDOS / Dolphin DOS then always came up in their monitor until
// power off / on).
static uint8_t pending_kernal;

static int64_t switch_lines(alarm_id_t id, void *data) {
    (void)id; (void)data;
    kernal = pending_kernal;
    set_kernal_lines();
    return 0;
}

static void load(void) {
    settings_t s = settings_get();
    on = s.ctl_on == 1;
    kernal = s.kernal < 8 ? s.kernal : 0;
    reset_ms = (s.reset_ms >= RESET_MS_MIN && s.reset_ms <= RESET_MS_MAX) ? s.reset_ms : RESET_MS_DEF;
    real_on = s.ctl_real != 0;          // 0xFF (never stored) = on
}

static bool save(void) {
    settings_t s = settings_get();
    s.ctl_on = on ? 1 : 0;
    s.kernal = kernal;
    s.reset_ms = reset_ms;
    s.ctl_real = real_on ? 1 : 0;
    return settings_save(&s) == 0;
}

static void choose_kernal(int k);

// ---------------------------------------------------------------------------
// real C64 keyboard

#define SNIFF_EVERY_MS 2
#define COL_VALID_US   150000
static PIO sniff_pio;
static uint sniff_sm;
static bool sniff_ok;
static repeating_timer_t sniff_timer;
static uint8_t real_rows[8];
static uint64_t real_seen[8];
static uint16_t real_prev;               // bits 0..7 digit 1..8, 8 = R, 9 = H
static volatile int real_action = -1;    // 0..7 kernal, 8 reset, 9 hard reset (done in c64ctl_poll)
static volatile uint32_t real_samples;

static bool sniff_tick(repeating_timer_t *t) {
    (void)t;
    uint64_t now = time_us_64();
    while (!pio_sm_is_rx_fifo_empty(sniff_pio, sniff_sm)) {
        uint32_t v = pio_sm_get(sniff_pio, sniff_sm);
        uint8_t pa = (uint8_t)v, pb = (uint8_t)(v >> 8);
        uint8_t sel = (uint8_t)~pa;
        if (!sel || (sel & (sel - 1))) continue;          // not exactly one column selected
        int col = __builtin_ctz(sel);
        real_rows[col] = (uint8_t)(~pb & ~matrix_own_rows(pa));
        real_seen[col] = now;
        real_samples++;
    }
    if (!on || !real_on) { real_prev = 0; return true; }
    // current real keys; rows low in 3+ columns = joystick / noise
    kb_state_t k = {0};
    uint8_t cnt[8] = {0};
    for (int c = 0; c < 8; c++) {
        if (now - real_seen[c] > COL_VALID_US) continue;
        k.cols[c] = real_rows[c];
        for (int r = 0; r < 8; r++) if (real_rows[c] & (1u << r)) cnt[r]++;
    }
    for (int r = 0; r < 8; r++)
        if (cnt[r] >= 3) for (int c = 0; c < 8; c++) k.cols[c] &= (uint8_t)~(1u << r);
    uint16_t now_keys = 0;
    if (held(&k, K_COL_CTRL, K_ROW_CTRL) && held(&k, K_COL_CMDR, K_ROW_CMDR)) {
        for (int i = 0; i < 8; i++) if (held(&k, digit_pos[i][0], digit_pos[i][1])) now_keys |= (uint16_t)(1u << i);
        if (held(&k, K_COL_R, K_ROW_R)) now_keys |= 1u << 8;
        if (held(&k, K_COL_H, K_ROW_H)) now_keys |= 1u << 9;
    }
    uint16_t fresh = now_keys & ~real_prev;
    real_prev = now_keys;
    if (fresh && real_action < 0) {
        for (int i = 0; i < 10; i++) if (fresh & (1u << i)) { real_action = i; break; }
    }
    // real RESTORE: GP16 low while the Pico does not pull it itself
    bool restore = !gpio_get(PIN_RESTORE) && !gpio_is_dir_out(PIN_RESTORE);
    int a = restore_combo(&rst_real, &k, restore, now);
    if (a >= 0 && real_action < 0) real_action = a;
    return true;
}

static void sniff_start(void) {
    uint off;
    if (!pio_claim_free_sm_and_add_program(&c64_sniff_program, &sniff_pio, &sniff_sm, &off)) {
        printf("C64 keyboard watch: no free PIO state machine\n");
        return;
    }
    pio_sm_config c = c64_sniff_program_get_default_config(off);
    sm_config_set_in_pins(&c, 0);
    sm_config_set_in_shift(&c, false, false, 32);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
    sm_config_set_clkdiv(&c, (float)clock_get_hz(clk_sys) / 10000000.0f);   // 10 MHz
    pio_sm_init(sniff_pio, sniff_sm, off, &c);
    pio_sm_exec(sniff_pio, sniff_sm, pio_encode_mov_not(pio_y, pio_null));   // first PA counts as a change
    pio_sm_set_enabled(sniff_pio, sniff_sm, true);
    add_repeating_timer_ms(-SNIFF_EVERY_MS, sniff_tick, NULL, &sniff_timer);
    sniff_ok = true;
}

void c64ctl_poll(void) {
    static const char *const names[10] = { "1", "2", "3", "4", "5", "6", "7", "8", "R", "H" };
    int a = real_action;
    if (a < 0) return;
    real_action = -1;
    if (!on || !real_on) return;
    printf("C64 keyboard: %s%s\n", a < 8 ? "kernal " : "", a < 8 ? names[a] : a == 8 ? "reset" : "hard reset");
    if (a < 8) choose_kernal(a);
    else reset_pulse(a == 9);
}

void c64ctl_start(void) { if (!sniff_ok) sniff_start(); }

void c64ctl_init(void) {
    for (uint p = PIN_RESET; p <= PIN_EXROM; p++) {
        gpio_init(p);                     // input, output value 0 = open drain
        gpio_disable_pulls(p);
    }
    load();
    if (on) set_kernal_lines();
}

static void choose_kernal(int k) {
    if (resetting) return;
    pending_kernal = (uint8_t)k;
    uint8_t old = kernal;
    kernal = pending_kernal;                            // store first (flash write pauses ~50 ms)
    bool ok = save();
    kernal = old;
    reset_pulse(false);                                  // then RESET low
    if (add_alarm_in_ms(SWITCH_DELAY_MS, switch_lines, NULL, true) < 0) switch_lines(0, NULL);
    printf("kernal %d%s - lines switched while the C64 is held in reset\n", k + 1, ok ? "" : " (NOT stored)");
}

static void do_action(int a) {
    if (a < 0) return;
    if (a < 8) choose_kernal(a);
    else reset_pulse(a == 9);
}

void c64ctl_filter(kb_state_t *s) {
    if (on) {
        do_action(restore_combo(&rst_inj, s, s->restore, time_us_64()));
        if (s->restore)                                   // F keys with RESTORE do not reach the C64
            for (int i = 0; i < 4; i++) s->cols[fkey_pos[i][0]] &= (uint8_t)~(1u << fkey_pos[i][1]);
    }
    if (!on || !held(s, K_COL_CTRL, K_ROW_CTRL) || !held(s, K_COL_CMDR, K_ROW_CMDR)) {
        prev_held = 0; prev_r = prev_h = false;
        return;
    }
    uint8_t now = 0;
    for (int i = 0; i < 8; i++)
        if (held(s, digit_pos[i][0], digit_pos[i][1])) now |= (uint8_t)(1u << i);
    bool r = held(s, K_COL_R, K_ROW_R);
    uint8_t fresh = now & ~prev_held;
    prev_held = now;
    bool r_fresh = r && !prev_r;
    prev_r = r;
    bool h = held(s, K_COL_H, K_ROW_H);
    bool h_fresh = h && !prev_h;
    prev_h = h;
    for (int i = 0; i < 8; i++)
        if (fresh & (1u << i)) { choose_kernal(i); break; }
    if (r_fresh) reset_pulse(false);
    if (h_fresh) reset_pulse(true);
    release(s);
}

// 1..8 and R do not go to the C64 while CTRL + C= are held
static void release(kb_state_t *s) {
    for (int i = 0; i < 8; i++) s->cols[digit_pos[i][0]] &= (uint8_t)~(1u << digit_pos[i][1]);
    s->cols[K_COL_R] &= (uint8_t)~(1u << K_ROW_R);
    s->cols[K_COL_H] &= (uint8_t)~(1u << K_ROW_H);
}

static void status(void) {
    printf("kernal switch / reset: %s, kernal %d (A13 %s, A14 %s, A15 %s), reset %u ms\n",
           on ? "on" : "off (pins released)", kernal + 1,
           kernal & 1 ? "high" : "low", kernal & 2 ? "high" : "low", kernal & 4 ? "high" : "low", reset_ms);
    printf("  GP18 RESET, GP19 A13, GP20 A14, GP21 A15, GP22 EXROM - keys CTRL + C= + 1..8 / R / H,\n");
    printf("  RESTORE + F1..F8 = kernal 1..8, RESTORE 1.5 s = reset, 3 s = hard reset\n");
    printf("  real C64 keyboard: %s (!kk1 / !kk0), %s, %lu column samples\n", real_on ? "on" : "off",
           sniff_ok ? "watching the scan" : "not running", (unsigned long)real_samples);
    printf("  !k1 on / !k0 off (stored), !kn<1..8> kernal, !kr reset, !kh hard reset, !kt<ms> reset length %d..%d\n",
           RESET_MS_MIN, RESET_MS_MAX);
}

bool c64ctl_command(const char *cmd, size_t len) {
    if (len < 2 || cmd[0] != '!' || (cmd[1] != 'k' && cmd[1] != 'K')) return false;
    char a = len > 2 ? (char)(cmd[2] | 0x20) : 0;
    if (len == 2) { status(); return true; }
    if (a == 'k' && len == 4 && (cmd[3] == '0' || cmd[3] == '1')) {
        real_on = cmd[3] == '1';
        printf("real C64 keyboard %s%s\n", real_on ? "on" : "off", save() ? " - stored" : " (NOT stored)");
        return true;
    }
    if (len == 3 && (a == '0' || a == '1')) {
        on = a == '1';
        if (on) set_kernal_lines(); else lines_off();
        printf("kernal switch / reset %s%s\n", on ? "on" : "off", save() ? " - stored" : " (NOT stored)");
        return true;
    }
    if (!on && (a == 'n' || a == 'r' || a == 'h')) { printf("switched off - !k1 switches it on\n"); return true; }
    if (a == 'n' && len == 4 && cmd[3] >= '1' && cmd[3] <= '8') { choose_kernal(cmd[3] - '1'); return true; }
    if (a == 'r' && len == 3) { reset_pulse(false); return true; }
    if (a == 'h' && len == 3) { reset_pulse(true); return true; }
    if (a == 't' && len > 3) {
        int ms = atoi(cmd + 3);
        if (ms < RESET_MS_MIN || ms > RESET_MS_MAX) { printf("reset length %d..%d ms\n", RESET_MS_MIN, RESET_MS_MAX); return true; }
        reset_ms = (uint16_t)ms;
        printf("reset %u ms%s\n", reset_ms, save() ? " - stored" : " (NOT stored)");
        return true;
    }
    status();
    return true;
}
