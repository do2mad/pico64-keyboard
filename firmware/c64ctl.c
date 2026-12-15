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
// The chosen kernal is stored and set right at power-on, before the C64's own power-on reset ends.
//
// C64C mode (!km7, 0.15.1): the 28-pin switch for the C64C board 250469 (bwack's
// "C64-Switchless-Multi-Kernal-27C256-adapter", shortboard, WITHOUT its ATtiny85): BASIC and the
// kernal share one W27C512, a 74LS08 / 74HCT08 ANDs our A13..A15 with the BASIC / kernal select, so
// bank 0 is always BASIC and only banks 1..7 can be kernals. Kernal n (1..7) = bank n - the pattern
// 000 is never put out (BASIC as kernal = crash). That board has no pull-ups on these lines (the
// ATtiny drove them), only the RGB-LED resistors to GND - so here the lines are DRIVEN: 0 V / 3.3 V
// (fine for 74LS08 / 74HCT08, NOT for a 74HC08). They are driven from power-on on, also when the
// kernal switch is off (!k0), so they never float. Wires into the ATtiny socket: GP19 (A13) -> pin 3,
// GP20 (A14) -> pin 2, GP21 (A15) -> pin 6, GND -> pin 4. RESET as before via GP18.
//
// C64U mode (!kmu, 0.15.2): the Pico64 inside a Commodore 64 Ultimate, next to its own keyboard.
// No kernal switch - the three lines go to the C64U's buttons instead (3.3 V lines with their own
// pull-ups, a button pulls them to GND): GP18 = FREEZE, GP19 = MENU, GP20 = RESET. Strictly open
// drain: the output value is set to 0 before every pulse and the pins are released at power-on,
// so they are NEVER driven high (a 3.3 V output against a pressed button would be a short).
// GP21 = the power button line (0.15.2-test4, only to switch OFF: held low 5 s; the Pico has no power
// while the C64U is off - wire it through a Schottky diode, cathode at GP21, so it can only pull low).
// GP22 stays an input (jumper). RESTORE + P = power off. RESTORE held 2 s = reset, RESTORE + M = menu, RESTORE + F = freeze
// (M / F do not reach the C64 while RESTORE is held); no hard reset (no EXROM).
// The C64U's own keyboard is NOT on this header (it has its own PIC and talks over USB-C), so these
// combinations come from the app / Bluetooth / the cable keyboards only.
// A jumper GP22 (pin 29) - GND (pin 28) - both unused in a C64U - is read at power-on: set = C64U
// mode, whatever is stored, and !km7 / !km8 are refused. The C64C mode also checks the lines before
// it drives them (km7_lines_free).
//
// Keys - RESTORE combinations (CTRL + C= of test1..6 and the F keys of test6/7 are gone - on the real
// keyboard CTRL + digit changed the colour, F keys load a directory with JiffyDOS & co.):
//   RESTORE + 1..8 = kernal 1..8 (on the real keyboard the digit is typed for a moment - the reset follows)
//   RESTORE held 2 s = RESET;  held on to 4 s = hard reset (EXROM)  (0.15.1: was 1.5 / 3 s and done on
//   release - now done while RESTORE is still held, so the reset on the screen shows that it was long
//   enough; keep holding for the hard reset)
// (like Sven Petersen's keyboard firmware). The real RESTORE is read on GP16 while the Pico does not
// pull it itself. For keys from the app etc. the digit does not reach the C64 while RESTORE is held.
//
// Keys from the app / Bluetooth keyboard / CBM2 Keyboard / C64 Keyboard Pico only (since 0.15.0-test9,
// F keys with CTRL + C= do not reach the C64):
//   CTRL + C= + F3 = type the Pico64 info on the C64, e.g. "pico64 v0.15.0 beide richtungen an,
//                    kernal 3 an" (like CTRL + C= + F1 on the keyboards types theirs)
//   CTRL + C= + F5 = kernal switch / reset on / off (stored, the C64 types the new state)
// (Not CTRL + C= + F7: on the C64 Keyboard Pico that is "sleep now". Not from the real C64 keyboard:
// F keys start functions there with JiffyDOS & co.)
//
// RESTORE combinations work from the app, Bluetooth keyboards (F9 / Page Up / Pause = RESTORE), the CBM2 Keyboard,
// the C64 Keyboard Pico and the REAL C64 keyboard (switch that off with !kk0): a PIO state machine
// (c64ctl.pio) watches the C64's own keyboard scan - each time the C64 selects exactly one column,
// the rows that are low and not pulled by the Pico are real keys of that column (needed for the
// digits). A timer (every 2 ms) collects them; a column counts for 150 ms after it was last seen. A row
// low in three or more columns at once is a joystick (port 1) or noise and is ignored. RESTORE is
// read on its own line, so the long press works even when the C64 does not scan the keyboard.

#include "c64ctl.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "settings.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "c64ctl.pio.h"
#include "keys.h"
#include "version.h"
#include "makro.h"

#define PIN_RESET   18
#define PIN_A13     19
#define PIN_EXROM   22
#define EXROM_EXTRA_MS 300
#define RESET_MS_DEF 250
#define SWITCH_DELAY_MS 20     // kernal lines switch this long after RESET went low
#define RESET_MS_MIN 20
#define RESET_MS_MAX 3000

// C64 matrix (PA column, PB row)
static const uint8_t digit_pos[8][2] = {   // 1..8: { column, row }
    {7, 0}, {7, 3}, {1, 0}, {1, 3}, {2, 0}, {2, 3}, {3, 0}, {3, 3},
};
#define C64U_KEYS 3
static const uint8_t c64u_pos[C64U_KEYS][2] = {   // C64U mode: M = menu, F = freeze, P = power off { column, row }
    {4, 4}, {2, 5}, {5, 1},
};
#define A_RESET  8
#define A_HARD   9
#define A_MENU   10
#define A_FREEZE 11
#define A_POWER  12
#define PIN_U_FREEZE 18                   // C64U mode (Martin's C64U, P4 GND - left - middle - right):
#define PIN_MENU     19                   //   GP18 freeze, GP19 menu, GP20 reset (P4 "right", as with
#define PIN_U_RESET  20                   //   the Mad-Taster)
#define PIN_FREEZE   PIN_U_FREEZE
#define BUTTON_MS  250                    // C64U menu / freeze pulse
#define PIN_U_POWER 21                    // C64U power button line (parallel to the Mad-Taster, Schottky diode
#define POWER_MS   5000                   //   with its cathode at GP21): held low 5 s = the C64U switches off
static bool c64u;                         // C64U mode: GP18..20 = RESET / MENU / FREEZE buttons
static bool c64u_jumper;                  // jumper GP22 (pin 29) - GND (pin 28) at power-on: C64U mode, fixed
static bool km7_driving;                  // C64C mode: we drive A13..A15 right now (checked before)
static bool km7_blocked;                  // C64C mode refused: a line had an outside pull-up
#define RESTORE_RESET_US 2000000
#define RESTORE_HARD_US  4000000

// RESTORE combinations: returns 0..7 kernal (RESTORE + 1..8, newly pressed), 8 reset (RESTORE held
// 2 s), 9 hard reset (held on to 4 s), -1 nothing. st keeps the state per source. Called on every key
// change and also every few ms (c64ctl_poll), so the times are reached while RESTORE is held.
typedef struct { bool restore; uint64_t since; uint8_t fprev; bool used; uint8_t level; } rst_state_t;
static int restore_combo(rst_state_t *st, const kb_state_t *k, bool restore, uint64_t now) {
    int action = -1;
    if (restore && !st->restore) { st->since = now; st->used = false; st->fprev = 0; st->level = 0; }
    if (restore) {
        uint8_t d = 0;
        if (c64u) {
            for (int i = 0; i < C64U_KEYS; i++) if (k->cols[c64u_pos[i][0]] & (1u << c64u_pos[i][1])) d |= (uint8_t)(1u << i);
        } else {
            for (int i = 0; i < 8; i++) if (k->cols[digit_pos[i][0]] & (1u << digit_pos[i][1])) d |= (uint8_t)(1u << i);
        }
        uint8_t fresh = d & ~st->fprev;
        st->fprev = d;
        if (c64u && d) st->used = true;          // M / F / P held with RESTORE: never a reset after it
        if (st->level == 0)
            for (int i = 0; i < 8; i++)
                if (fresh & (1u << i)) { action = c64u ? A_MENU + i : i; st->used = true; break; }
        if (action < 0 && !st->used) {
            uint64_t t = now - st->since;
            if (st->level == 0 && t >= RESTORE_RESET_US)     { action = A_RESET; st->level = 1; if (c64u) st->used = true; }
            else if (st->level == 1 && t >= RESTORE_HARD_US) { action = A_HARD; st->level = 2; st->used = true; }
        }
    }
    st->restore = restore;
    return action;
}
static rst_state_t rst_inj, rst_real;
static kb_state_t inj_last;              // last injected keys (app / Bluetooth / cable) for the hold times

static bool on, real_on;
static char pending_text[64];            // CTRL + C= + F3 / F5: typed when the keys are released
static volatile bool text_pending;
static volatile bool toggle_pending;     // CTRL + C= + F5: switched in c64ctl_poll, not inside the key handling
static uint8_t kernal;                 // 0..7 (0..6 in C64C mode)
static bool kmode7;                    // C64C 28-pin switch: 7 kernals, lines driven
static uint16_t reset_ms = RESET_MS_DEF;
static bool resetting;


// The kernal lines never change while the C64 runs - only at power-on and inside a reset
// (0.15.0-test9 released them when switched off: with pull-ups that is kernal 8, the C64 crashed).
static bool lines_driven;               // A13..A15 are set by us (since power-on or a kernal switch)

static void release_all(void) {          // all five pins inputs, output value 0 (open drain)
    for (uint p = PIN_RESET; p <= PIN_EXROM; p++) { gpio_set_dir(p, GPIO_IN); gpio_put(p, 0); }
    lines_driven = false;
    km7_driving = false;
}

// C64C mode safety (0.15.2): before A13..A15 are driven with 3.3 V for the first time, each line is
// released and read with the Pico's pull-down (~50 kOhm). On bwack's board only the RGB LED (with its
// resistor) hangs on them, so they read low. A line that reads high has an outside pull-up - a kernal
// switch with pull-ups or the buttons of a C64U - and must never be driven high (a pressed button
// would short the output). Then nothing is driven and the mode is refused until it is chosen again.
static bool km7_lines_free(void) {
    bool ok = true;
    for (int b = 0; b < 3; b++) { gpio_set_dir(PIN_A13 + b, GPIO_IN); gpio_put(PIN_A13 + b, 0); gpio_pull_down(PIN_A13 + b); }
    busy_wait_us(100);
    for (int b = 0; b < 3; b++) {
        if (gpio_get(PIN_A13 + b)) ok = false;
        gpio_disable_pulls(PIN_A13 + b);
    }
    return ok;
}

static void set_kernal_lines(void) {
    if (c64u) { release_all(); return; }               // C64U: no kernal lines, never driven
    if (kmode7 && !km7_driving && (km7_blocked || !km7_lines_free())) {
        km7_blocked = true;
        release_all();
        printf("C64C mode REFUSED: A13..A15 have an outside pull-up (C64U buttons or a switch with pull-ups) -\n"
               "  lines released, nothing driven. Wrong board? !km8 = 8 kernals (open drain)\n");
        return;
    }
    if (kmode7) {                                       // C64C: bank = kernal + 1 (1..7), driven 0 / 3.3 V
        if (kernal > 6) kernal = 0;
        km7_driving = true;
        uint8_t bank = (uint8_t)(kernal + 1);
        for (int b = 0; b < 3; b++) {
            gpio_put(PIN_A13 + b, (bank >> b) & 1);
            gpio_set_dir(PIN_A13 + b, GPIO_OUT);
        }
    } else {
        for (int b = 0; b < 3; b++) {
            gpio_put(PIN_A13 + b, 0);                   // open drain: output value always 0
            gpio_set_dir(PIN_A13 + b, (kernal >> b) & 1 ? GPIO_IN : GPIO_OUT);   // 0 bit = low
        }
    }
    lines_driven = true;
    printf("[c64ctl] kernal lines set: kernal %d%s\n", kernal + 1, kmode7 ? " (C64C, 7 kernals)" : "");
}

// switched off: keys, RESET and EXROM off; the kernal lines stay as they are until power-off
static void switch_off(void) {
    if (c64u) { release_all(); printf("[c64ctl] off: C64U buttons released\n"); return; }
    gpio_set_dir(PIN_RESET, GPIO_IN);
    gpio_set_dir(PIN_EXROM, GPIO_IN);
    printf("[c64ctl] off: RESET and EXROM released, kernal lines unchanged\n");
}

// switched on at run time: if the lines were free, the running kernal is kernal 8 (all high) -
// that is what we remember, the lines stay free until a kernal is chosen
static void switch_on(void) {
    if (c64u) return;
    if (!lines_driven) kernal = kmode7 ? 0 : 7;
}

static int64_t exrom_end(alarm_id_t id, void *data) {
    (void)id; (void)data;
    gpio_set_dir(PIN_EXROM, GPIO_IN);
    resetting = false;
    return 0;
}

static uint reset_pin = PIN_RESET;       // GP18, in C64U mode GP20
static int64_t reset_end(alarm_id_t id, void *data) {
    (void)id;
    gpio_set_dir(reset_pin, GPIO_IN);
    if (data) {                           // hard reset: EXROM stays low a little longer
        if (add_alarm_in_ms(EXROM_EXTRA_MS, exrom_end, NULL, true) < 0) exrom_end(0, NULL);
        return 0;
    }
    resetting = false;
    return 0;
}

// C64U: MENU / FREEZE button pressed for BUTTON_MS (open drain, value 0 set first)
static volatile bool button_busy;
static int64_t button_end(alarm_id_t id, void *data) {
    (void)id;
    gpio_set_dir((uint)(uintptr_t)data, GPIO_IN);
    button_busy = false;
    return 0;
}

static void button_pulse(uint pin) {
    uint32_t ms = pin == PIN_U_POWER ? POWER_MS : BUTTON_MS;
    if (!c64u || button_busy || resetting) return;
    button_busy = true;
    gpio_put(pin, 0);
    gpio_set_dir(pin, GPIO_OUT);
    if (add_alarm_in_ms(ms, button_end, (void *)(uintptr_t)pin, true) < 0) button_end(0, (void *)(uintptr_t)pin);
    printf("C64U %s (%lu ms)\n", pin == PIN_MENU ? "menu" : pin == PIN_U_POWER ? "power off" : "freeze", (unsigned long)ms);
}

static void reset_pulse(bool hard) {
    if (resetting) return;
    if (c64u && hard) { printf("C64U mode: no hard reset\n"); return; }
    if (c64u && button_busy) { printf("C64U: reset ignored - menu / freeze / power line still pressed\n"); return; }
    resetting = true;
    reset_pin = c64u ? PIN_U_RESET : PIN_RESET;
    gpio_put(reset_pin, 0);
    gpio_put(PIN_EXROM, 0);
    if (hard) gpio_set_dir(PIN_EXROM, GPIO_OUT);     // EXROM low first
    gpio_set_dir(reset_pin, GPIO_OUT);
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
    kmode7 = s.kmode7 == 1;
    c64u = s.kmode7 == 2;
    kernal = s.kernal < (kmode7 ? 7 : 8) ? s.kernal : 0;
    reset_ms = (s.reset_ms >= RESET_MS_MIN && s.reset_ms <= RESET_MS_MAX) ? s.reset_ms : RESET_MS_DEF;
    real_on = s.ctl_real != 0;          // 0xFF (never stored) = on
}

static bool save(void) {
    settings_t s = settings_get();
    s.ctl_on = on ? 1 : 0;
    s.kernal = kernal;
    s.reset_ms = reset_ms;
    s.ctl_real = real_on ? 1 : 0;
    s.kmode7 = c64u ? 2 : kmode7 ? 1 : 0;
    return settings_save(&s) == 0;
}

static void choose_kernal(int k);
static void do_action(int a);
static void queue_text(const char *t);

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
static volatile int real_action = -1;    // 0..7 kernal, 8 reset, 9 hard reset (done in c64ctl_poll)
static volatile uint32_t real_samples;
#define REAL_Q_LEN 32
static kb_state_t real_q[REAL_Q_LEN], real_last;   // changes of the real keys for makro.c
static volatile uint8_t real_q_head, real_q_tail;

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
    if (!real_on) return true;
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
    // macros (makro.c): changes go to the main loop
    if (memcmp(&k, &real_last, sizeof(k)) != 0) {
        real_last = k;
        uint8_t nh = (uint8_t)((real_q_head + 1) % REAL_Q_LEN);
        if (nh != real_q_tail) { real_q[real_q_head] = k; __dmb(); real_q_head = nh; }
    }
    if (!on) return true;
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
    static const char *const names[8] = { "1", "2", "3", "4", "5", "6", "7", "8" };
    if (toggle_pending) {                // CTRL + C= + F5, done here like the console command
        toggle_pending = false;
        on = !on;
        if (on) switch_on(); else switch_off();
        bool ok = save();
        printf("kernal switch / reset %s%s (CTRL + C= + F5)\n", on ? "on" : "off", ok ? " - stored" : " (NOT stored)");
        queue_text(on ? "kernal/reset an" : "kernal/reset aus");
    }
    // typed text (CTRL + C= + F3 / F5): only once all keys are released, else CTRL / C= change it
    if (text_pending && !keys_text_busy()) {
        const kb_state_t *v = matrix_virtual();
        bool any = v->restore;
        for (int c = 0; c < 8; c++) any |= v->cols[c] != 0;
        if (!any) {
            text_pending = false;
            keys_type_text(pending_text, strlen(pending_text));
        }
    }
    while (real_q_tail != real_q_head) {               // real keys for the macros
        __dmb();
        makro_real(&real_q[real_q_tail]);
        real_q_tail = (uint8_t)((real_q_tail + 1) % REAL_Q_LEN);
    }
    makro_poll();
    if (on && inj_last.restore)          // injected RESTORE held: reset / hard reset when the time is reached
        do_action(restore_combo(&rst_inj, &inj_last, true, time_us_64()));
    int a = real_action;
    if (a < 0) return;
    real_action = -1;
    if (!on || !real_on) return;
    printf("C64 keyboard: %s%s\n", a < 8 ? "kernal " : "", a < 8 ? names[a] : a == A_RESET ? "reset" :
           a == A_HARD ? "hard reset" : a == A_MENU ? "C64U menu" : a == A_POWER ? "C64U power off" : "C64U freeze");
    do_action(a);
}

void c64ctl_start(void) { if (!sniff_ok) sniff_start(); }

void c64ctl_init(void) {
    for (uint p = PIN_RESET; p <= PIN_EXROM; p++) {
        gpio_init(p);                     // input, output value 0 = open drain
        gpio_disable_pulls(p);
    }
    load();
    // jumper GP22 (pin 29) - GND (pin 28): C64U. Read with the pull-up for a moment only (on a C64 the
    // EXROM line has 5 V, the pull-up must not stay on against it).
    gpio_pull_up(PIN_EXROM);
    busy_wait_us(100);
    c64u_jumper = !gpio_get(PIN_EXROM);
    gpio_disable_pulls(PIN_EXROM);
    if (c64u_jumper) {
        c64u = true;
        kmode7 = false;
        printf("[c64ctl] jumper GP22 - GND: C64U mode (GP18 freeze, GP19 menu, GP20 reset)\n");
    }
    if (c64u) release_all();                 // C64U: buttons, never driven
    else if (on || kmode7) set_kernal_lines();   // power-on: the C64's own reset is still running (C64C: never floating)
}

static void choose_kernal(int k) {
    if (resetting) return;
    if (c64u) { printf("C64U mode: no kernal switch\n"); return; }
    if (kmode7 && k > 6) { printf("C64C mode: only kernal 1..7\n"); return; }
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
    else if (a == A_MENU) button_pulse(PIN_MENU);
    else if (a == A_FREEZE) button_pulse(PIN_FREEZE);
    else if (a == A_POWER) button_pulse(PIN_U_POWER);
    else reset_pulse(a == A_HARD);
}

// CTRL + C= + F3 / F5 (injected keys): text typed later, when the keys are released
#define K_CTRL_COL 7
#define K_CTRL_ROW 2
#define K_CMDR_COL 7
#define K_CMDR_ROW 5
#define K_F3_COL   0
#define K_F3_ROW   5
#define K_F5_COL   0
#define K_F5_ROW   6
static uint8_t cf_prev;                  // bit 0 F3, bit 1 F5 held before

static void queue_text(const char *t) {
    snprintf(pending_text, sizeof(pending_text), "%s~sret~", t);   // SHIFT + RETURN: next line, no SYNTAX ERROR
    text_pending = true;
}

static void info_text(void) {
    char t[64];
    if (c64u) snprintf(t, sizeof(t), "pico64 v%s beide richtungen %s, c64u-tasten %s", PICO64_VERSION,
                       matrix_bidir() ? "an" : "aus", on ? "an" : "aus");
    else snprintf(t, sizeof(t), "pico64 v%s beide richtungen %s, kernal %d %s", PICO64_VERSION,
                  matrix_bidir() ? "an" : "aus", kernal + 1, on ? "an" : "aus");
    queue_text(t);
}

static void ctrl_cmdr_keys(kb_state_t *s) {
    bool cc = (s->cols[K_CTRL_COL] & (1u << K_CTRL_ROW)) && (s->cols[K_CMDR_COL] & (1u << K_CMDR_ROW));
    uint8_t f = 0;
    if (cc && (s->cols[K_F3_COL] & (1u << K_F3_ROW))) f |= 1;
    if (cc && (s->cols[K_F5_COL] & (1u << K_F5_ROW))) f |= 2;
    uint8_t fresh = f & ~cf_prev;
    cf_prev = f;
    if (fresh & 1) info_text();
    if (fresh & 2) toggle_pending = true;
    if (cc) {                                          // F3 / F5 with CTRL + C= do not reach the C64
        s->cols[K_F3_COL] &= (uint8_t)~(1u << K_F3_ROW);
        s->cols[K_F5_COL] &= (uint8_t)~(1u << K_F5_ROW);
    }
}

void c64ctl_filter(kb_state_t *s) {
    ctrl_cmdr_keys(s);
    if (!keys_text_busy() && !makro_busy()) makro_injected(s);   // CTRL + F-key: macros
    if (!on) return;
    inj_last = *s;
    do_action(restore_combo(&rst_inj, s, s->restore, time_us_64()));
    if (s->restore && c64u)                           // M / F with RESTORE do not reach the C64
        for (int i = 0; i < C64U_KEYS; i++) s->cols[c64u_pos[i][0]] &= (uint8_t)~(1u << c64u_pos[i][1]);
    else if (s->restore)                              // 1..8 with RESTORE do not reach the C64
        for (int i = 0; i < 8; i++) s->cols[digit_pos[i][0]] &= (uint8_t)~(1u << digit_pos[i][1]);
}

static void pin_state(void) {
    static const char *const nm[5] = { "RESET", "A13", "A14", "A15", "EXROM" };
    static const char *const nu[5] = { "FREEZE", "MENU", "RESET", "POWER", "GP22" };
    printf("  pins now:");
    for (int i = 0; i < 5; i++) {
        uint p = PIN_RESET + (uint)i;
        printf(" %s=%s", c64u ? nu[i] : nm[i], gpio_is_dir_out(p) ? "LOW(driven)" : (gpio_get(p) ? "high" : "low(ext)"));
    }
    printf("\n");
}

static void status(void) {
    if (c64u) {
        printf("C64U buttons: %s, reset %u ms, menu / freeze %u ms\n", on ? "on" : "off (pins released)", reset_ms, BUTTON_MS);
        pin_state();
        printf("  GP18 FREEZE, GP19 MENU, GP20 RESET, GP21 POWER (open drain to the C64U's 3.3 V buttons), GP22 jumper\n");
        printf("  mode: C64U %s\n", c64u_jumper ? "by the jumper GP22 - GND (fixed)" : "(!kmu, stored; jumper GP22 - GND fixes it)");
        printf("  RESTORE held 2 s = reset, RESTORE + M = menu, RESTORE + F = freeze, RESTORE + P = power off (5 s low)\n");
        printf("  CTRL + C= + F3 = Pico64 info on the C64, CTRL + C= + F5 = this function on / off (app / BT keyboard)\n");
        printf("  real C64 keyboard: %s (!kk1 / !kk0), %s, %lu column samples\n", real_on ? "on" : "off",
               sniff_ok ? "watching the scan" : "not running", (unsigned long)real_samples);
        printf("  !k1 on / !k0 off (stored), !kr reset, !ku menu, !kf freeze, !kp power off, !kt<ms> reset length %d..%d\n",
               RESET_MS_MIN, RESET_MS_MAX);
        return;
    }
    printf("kernal switch / reset: %s, kernal %d (A13 %s, A14 %s, A15 %s), reset %u ms\n",
           on ? "on" : (lines_driven ? "off (kernal lines kept until power-off)" : "off (pins released)"), kernal + 1,
           kernal & 1 ? "high" : "low", kernal & 2 ? "high" : "low", kernal & 4 ? "high" : "low", reset_ms);
    pin_state();
    printf("  GP18 RESET, GP19 A13, GP20 A14, GP21 A15, GP22 EXROM\n");
    if (km7_blocked) printf("  C64C mode REFUSED: outside pull-up on A13..A15 - nothing driven\n");
    printf("  mode: %s (!km8 / !km7 / !kmu)\n", kmode7 ? "C64C 28-pin switch, 7 kernals = banks 1..7, lines driven 0 / 3.3 V"
                                                  : "8 kernals, open drain (pull-ups on the switch)");
    printf("  RESTORE + 1..8 = kernal 1..8, RESTORE held 2 s = reset, held on to 4 s = hard reset\n");
    printf("  CTRL + C= + F3 = Pico64 info on the C64, CTRL + C= + F5 = this function on / off (app / BT keyboard)\n");
    printf("  real C64 keyboard: %s (!kk1 / !kk0), %s, %lu column samples\n", real_on ? "on" : "off",
           sniff_ok ? "watching the scan" : "not running", (unsigned long)real_samples);
    printf("  !k1 on / !k0 off (stored), !kn<1..8> kernal, !kr reset, !kh hard reset, !km7 / !km8 C64C / normal,\n"
           "  !kt<ms> reset length %d..%d\n",
           RESET_MS_MIN, RESET_MS_MAX);
}

void c64ctl_dump(void) {
    printf("#cfg ctl %d\n#cfg kernal %d\n#cfg kt %u\n#cfg kk %d\n#cfg km %s\n#cfg kj %d\n", on ? 1 : 0, kernal + 1, reset_ms,
           real_on ? 1 : 0, c64u ? "u" : kmode7 ? "7" : "8", c64u_jumper ? 1 : 0);
}

bool c64ctl_c64u_jumper(void) { return c64u_jumper; }

bool c64ctl_command(const char *cmd, size_t len) {
    if (len < 2 || cmd[0] != '!' || (cmd[1] != 'k' && cmd[1] != 'K')) return false;
    char a = len > 2 ? (char)(cmd[2] | 0x20) : 0;
    if (len == 2) { status(); return true; }
    if (a == 'k' && len == 4 && (cmd[3] == '0' || cmd[3] == '1')) {
        real_on = cmd[3] == '1';
        printf("real C64 keyboard %s%s\n", real_on ? "on" : "off", save() ? " - stored" : " (NOT stored)");
        return true;
    }
    if (a == 'm' && len == 4 && c64u_jumper) {
        printf("C64U jumper (GP22 - GND) is set - the mode stays C64U. Remove the jumper and power off / on.\n");
        return true;
    }
    if (a == 'm' && len == 4 && (cmd[3] | 0x20) == 'u') {
        if (c64u) { printf("already C64U mode\n"); return true; }
        c64u = true;
        kmode7 = false;
        release_all();                                  // at once: no line may stay driven (C64C mode drove them high)
        bool ok = save();
        printf("C64U mode: GP18 FREEZE, GP19 MENU, GP20 RESET, GP21 POWER, open drain%s\n", ok ? " - stored" : " (NOT stored)");
        return true;
    }
    if (a == 'm' && len == 4 && (cmd[3] == '7' || cmd[3] == '8')) {
        bool m7 = cmd[3] == '7';
        if (m7) km7_blocked = false;                    // chosen again: check the lines again
        if (c64u) {                                     // from C64U back to a kernal switch
            c64u = false;
            kmode7 = !m7;                               // force the change below
            kernal = 0;
            printf("WARNING: kernal lines again - not inside a C64U (GP19 / GP20 go to its buttons)\n");
        }
        if (m7 != kmode7) {
            kmode7 = m7;
            if (kernal > (kmode7 ? 6 : 7)) kernal = 0;
            bool ok = save();
            printf("%s%s\n", kmode7 ? "C64C mode: 7 kernals (banks 1..7), lines driven" : "8 kernals, open drain",
                   ok ? " - stored" : " (NOT stored)");
            if (on) choose_kernal(kernal);              // lines new, inside a reset
            else if (kmode7) set_kernal_lines();        // never floating (the C64 may need a reset)
            else printf("lines unchanged until the next kernal switch / power-on\n");
        } else printf("already %s\n", kmode7 ? "C64C mode (7 kernals)" : "8 kernals");
        return true;
    }
    if (len == 3 && (a == '0' || a == '1')) {
        bool was = on;
        on = a == '1';
        if (on && !was) switch_on();
        if (!on) switch_off();
        printf("kernal switch / reset %s%s\n", on ? "on" : "off", save() ? " - stored" : " (NOT stored)");
        return true;
    }
    if (!on && (a == 'n' || a == 'r' || a == 'h' || a == 'u' || a == 'f' || a == 'p')) { printf("switched off - !k1 switches it on\n"); return true; }
    if (a == 'u' && len == 3) { if (c64u) button_pulse(PIN_MENU); else printf("only in C64U mode (!kmu)\n"); return true; }
    if (a == 'f' && len == 3) { if (c64u) button_pulse(PIN_FREEZE); else printf("only in C64U mode (!kmu)\n"); return true; }
    if (a == 'p' && len == 3) { if (c64u) button_pulse(PIN_U_POWER); else printf("only in C64U mode (!kmu)\n"); return true; }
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
