// Pico64 Keyboard – C64 keyboard matrix and joystick emulation (core 1)
// Copyright (c) 2026 Martin Oswald (1mhz.de) - SPDX-License-Identifier: MIT
//
// The C64 KERNAL (and most programs) scan the keyboard by pulling one or more
// CIA1 port A lines (columns) low and reading port B (rows). Core 1 watches
// PA0..7 in a tight loop and, via a 256-entry lookup table, pulls exactly those
// PB lines low whose keys are "pressed" in any of the active columns - just like
// the real key switches would. Reaction time is well below 100 ns, the C64
// reads port B at the earliest a few microseconds after writing port A.
//
// Joysticks share these lines: port 1 = PB0..PB4, port 2 = PA0..PA4. A real
// joystick simply shorts the line to GND. Joystick 1 bits are ORed into every
// table entry (they pull PB low regardless of the column), joystick 2 pulls
// PA0..PA4 low directly - core 1 then sees these columns as active, exactly
// like the C64 does with a real joystick in port 2.
//
// All C64 lines are only ever driven LOW or released (output enable on/off with
// output value 0). They are never driven HIGH, so the real keyboard, joysticks
// and the CIA can stay connected in parallel.
//
// "Both directions" (since 0.14.0, on by default; console !r0 / !r1, stored in settings.c).
// Some programs scan the other way round - port B as outputs, port A read (e.g. Bruce Lee:
// all rows low, read the columns to see which columns hold a key). Then core 1 also pulls
// the PA columns of the pressed keys whose row is low (second table "rev"). Tested on a
// real C64 with Bruce Lee, BASIC and the 1541 Ultimate-II+ menu. Rules (the idea came from
// another Claude, thanks):
//   - only lines pulled low by somebody else count as source (own lines masked out,
//     otherwise column and row would keep each other low),
//   - a line just released by us is not a source for a blank time (the CIA pull-up needs
//     a moment) - but it may be pulled again at once,
//   - one step only (no chains over several keys).
// Timing: the 1541 Ultimate menu reads the rows in the bus cycle right after selecting the
// columns ("*col = 0; if (*row != 0xFF)"). Loops of 280 ns and more made it skip lines.
// 0.14.0 therefore had a fast path (forward only) and a slow path (full logic). This
// version uses ONE loop for both directions, kept short enough for the Ultimate:
// PA and PB as one 16-bit word, a single output-enable write pair, the blank time on the
// cycle counter (checked only while something is blanked), code and tables in SCRATCH_X.
// The reverse direction then reacts within one loop instead of after ~1.5 us, and a held
// joystick no longer forces the slow path. "!r" shows the measured loop time.
//
// USB keyboard mode (no C64): core 1 scans the real C64 keyboard itself - one
// PA column after the other is pulled low, the PB rows are read with the
// Pico's pull-ups. The result is turned into USB key presses (usb_mode.c).
// Between two scans all lines are released; if a PA line is low then, a
// running C64 is scanning too (usb_mode.c then restarts in C64 mode).

#include "matrix.h"

#include <string.h>

#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "pico/flash.h"
#include "hardware/structs/sio.h"
#include "hardware/sync.h"
#include "hardware/timer.h"
#include "hardware/clocks.h"
#include "hardware/structs/m33.h"
#include <assert.h>
#include "settings.h"
#include "c64ctl.h"
#include <stdio.h>

// Two sets of lookup tables; core 0 fills the inactive one and then switches the pointer.
// fwd: PB rows to pull for every PA value; rev: PA columns to pull for every PB value
// (rev only used with "both directions"). ctrl: requested mode (CTRL_BIDIR) and, with
// both directions, the joystick lines (PA0..4 = port 2, PB0..4 = bits 8..12 = port 1).
// Everything core 1 touches in its loop - code, tables, this pointer - lives in SCRATCH_X,
// the 4 KB RAM bank of core 1 (its stack is there as well): no wait states when core 0,
// Bluetooth or DMA use the main RAM at the same time, so the loop time stays even.
typedef struct { uint8_t fwd[256]; uint8_t rev[256]; uint32_t ctrl; } tables_t;
#define CTRL_JOY_MASK 0x1F1Fu
#define CTRL_BIDIR    (1u << 31)
static tables_t tables[2] __scratch_x("pico64_data") __attribute__((aligned(256)));
static tables_t *volatile active_table __scratch_x("pico64_data") = &tables[0];

// the single both-directions loop treats PA and PB as one 16-bit word
static_assert(PIN_PA_BASE == 0 && PIN_PB_BASE == 8, "core 1 expects PA on GP0..7, PB on GP8..15");

#define BLANK_US_DEF    2
#define BLANK_US_MAX    50          // 0.15.1: up to 50 us and stored - CIA replicas with weak pull-ups
                                    // (Public Domain 6526 / uni64.com: 10 us needed, 1 us fails)
static uint8_t joy2;                    // joystick port 2 bits (for switching back to normal mode)
static volatile uint32_t joy_lines;       // both directions: PA0..4 = port 2, PB0..4 (bits 8..12) = port 1
static volatile uint32_t blank_us = BLANK_US_DEF;
// diagnostics: written by core 1 (both directions), printed by "!r"
static volatile uint32_t dbg_rev, dbg_last_low, dbg_last_own;
static volatile uint32_t dbg_n __scratch_x("pico64_data");   // core 1 loop counter (both directions)

static kb_state_t current_kb;   // last keyboard state (core 0 only)
static uint8_t joy1;            // joystick port 1 bits, part of every table entry
static bool    usb_mode;        // true: no C64, core 1 scans the real keyboard

// USB mode: debounced state of the real keyboard, written by core 1
static volatile uint32_t scan_seq;          // odd while core 1 writes
static kb_state_t        scan_state;
static volatile bool     c64_seen;          // a running C64 pulls PA lines low

// Core 1 in C64 mode. Normal: watch PA, pull PB (fwd table). With "both directions" also
// watch PB and pull PA (rev table), see above. The mode is part of the active table
// (ctrl), set by core 0 (bidir_req): core 1 then releases all its lines and starts over
// in the other mode. bidir_act tells core 0 that the switch is done.
static volatile bool bidir_req, bidir_act;

static void __scratch_x("pico64_code") core1_main(void) {
    // Allow core 0 to pause this core while it writes the flash (Bluetooth
    // pairing keys). The pause handler runs from RAM; the pins keep their state.
    flash_safe_execute_core_init();

    // cycle counter of this core: blank time and loop speed (diagnostics)
    m33_hw->demcr    |= M33_DEMCR_TRCENA_BITS;
    m33_hw->dwt_ctrl |= M33_DWT_CTRL_CYCCNTENA_BITS;
    const uint32_t mhz = clock_get_hz(clk_sys) / 1000000u;

    for (;;) {
        // normal mode: watch PA, pull PB
        uint32_t current = 0;
        for (;;) {
            const tables_t *t = active_table;
            if (t->ctrl & CTRL_BIDIR) break;
            uint32_t want = t->fwd[(sio_hw->gpio_in >> PIN_PA_BASE) & 0xFFu];
            if (want != current) {
                sio_hw->gpio_oe_set = (want & ~current) << PIN_PB_BASE;   // pull low
                sio_hw->gpio_oe_clr = (current & ~want) << PIN_PB_BASE;   // release
                current = want;
            }
        }
        sio_hw->gpio_oe_clr = current << PIN_PB_BASE;
        bidir_act = true;

        // Both directions - ONE loop for everything, no fast/slow path. PA (bits 0..7) and
        // PB (bits 8..15) are handled as one 16-bit word, so every line is treated alike:
        //   own   = lines pulled by us (keys and joysticks),
        //   blank = lines we released a moment ago: not a source while the CIA pull-up
        //           lifts them, but they may be pulled again at once,
        //   m     = gpio_in | own | blank: a 0 bit is a line held low by somebody else
        //           (the CIA, a real key, a real joystick) - a source,
        //   joy   = our joysticks: always pulled, always a source.
        // One step only: a low column pulls the rows of its keys (fwd), a low row pulls the
        // columns of its keys (rev). "& m" keeps us from taking over a line held low from
        // outside. The blank time runs on the cycle counter and is only looked at while
        // something is blanked. Usual loop: ~20 instructions.
        uint32_t own = 0, blank = 0, mask = 0, deadline = 0, n = 0;
        const tables_t *t = active_table;
        uint32_t ctrl = t->ctrl;
        while (ctrl & CTRL_BIDIR) {
            const uint32_t joy = ctrl & CTRL_JOY_MASK;
            const uint32_t blank_cyc = blank_us * mhz;
            const uint8_t *tab = t->fwd;                  // fwd at +0, rev at +256
            for (;;) {
                uint32_t m    = sio_hw->gpio_in | mask;   // 1 = high, ours or blanked
                uint32_t nsrc = m & ~joy;                 // 0 = source
                uint32_t want = ((((uint32_t)tab[nsrc & 0xFFu] << 8)
                                 | tab[256u + ((nsrc >> 8) & 0xFFu)]) & m) | joy;
                if (__builtin_expect(want != own, 0)) {  // rare: keep the usual path short
                    uint32_t set = want & ~own, clr = own & ~want;
                    sio_hw->gpio_oe_set = set;           // pull low (PA and PB at once)
                    sio_hw->gpio_oe_clr = clr;           // release
                    if (clr) {
                        blank |= clr;
                        deadline = m33_hw->dwt_cyccnt + blank_cyc;
                    }
                    if (set & ~joy & 0xFFu) {            // a column pulled: reverse scan
                        dbg_rev++;
                        dbg_last_low = ~m & 0xFFFFu;
                        dbg_last_own = want;
                    }
                    own = want;
                    mask = own | blank;
                } else if (blank && (int32_t)(m33_hw->dwt_cyccnt - deadline) >= 0) {
                    blank = 0;
                    mask = own;
                }
                dbg_n = ++n;                              // loop counter for "!r" (ns per loop)
                if (active_table != t) break;             // new keys, joysticks or mode
            }
            t = active_table;
            ctrl = t->ctrl;
        }
        sio_hw->gpio_oe_clr = own;
        bidir_act = false;
    }
}

static void init_open_drain(uint pin, bool hysteresis) {
    gpio_init(pin);              // SIO function, input, clears pad isolation
    gpio_disable_pulls(pin);     // the CIA has its own pull-ups
    gpio_put(pin, 0);            // output value stays 0 forever
    gpio_set_drive_strength(pin, GPIO_DRIVE_STRENGTH_12MA);   // low level as close to 0 V as possible
    gpio_set_slew_rate(pin, GPIO_SLEW_RATE_FAST);
    gpio_set_input_hysteresis_enabled(pin, hysteresis);
    gpio_set_dir(pin, GPIO_IN);  // released
}

static bool c64_running;            // core 1 runs the C64 matrix (flash write: release keys first)

static void build_table(void) {
    tables_t *t = (active_table == &tables[0]) ? &tables[1] : &tables[0];
    for (uint32_t pa = 0; pa < 256; pa++) {
        uint8_t rows = bidir_req ? 0 : joy1;      // both directions: joysticks via joy_lines
        for (uint32_t col = 0; col < 8; col++)
            if (!(pa & (1u << col))) rows |= current_kb.cols[col];   // column active = low
        t->fwd[pa] = rows;
    }
    for (uint32_t pb = 0; pb < 256; pb++) {       // rows low -> columns of the pressed keys
        uint8_t cols = 0;
        for (uint32_t col = 0; col < 8; col++)
            if (current_kb.cols[col] & (uint8_t)~pb) cols |= (uint8_t)(1u << col);
        t->rev[pb] = cols;
    }
    t->ctrl = bidir_req ? (CTRL_BIDIR | (joy_lines & CTRL_JOY_MASK)) : 0;
    __dmb();
    active_table = t;
}

void matrix_init(void) {
    for (uint i = 0; i < 8; i++) {
        init_open_drain(PIN_PA_BASE + i, true);    // read by core 1, pulled low for joystick 2
        init_open_drain(PIN_PB_BASE + i, false);
    }
    init_open_drain(PIN_RESTORE, false);

    memset(tables, 0, sizeof(tables));
    active_table = &tables[0];
}

void matrix_start_c64(void) {
    usb_mode = false;
    settings_t st = settings_get();
    bidir_req = bidir_act = st.bidir;                // default: on
    blank_us = (st.blank_us >= 1 && st.blank_us <= BLANK_US_MAX) ? st.blank_us : BLANK_US_DEF;
    build_table();
    c64_running = true;
    multicore_launch_core1(core1_main);
}

bool matrix_bidir(void) { return bidir_req; }
uint32_t matrix_blank_us(void) { return blank_us; }

// switch at once (core 1 releases its lines and starts over)
static void set_bidir(bool on) {
    if (usb_mode || on == bidir_req) return;
    bidir_req = on;
    build_table();                                   // with / without joystick 1 in fwd
    for (int i = 0; i < 10000 && bidir_act != on; i++) busy_wait_us(1);
    if (!on) {                                       // normal mode: joystick 2 on PA again by core 0
        sio_hw->gpio_oe_set = (uint32_t)joy2 << PIN_PA_BASE;
        sio_hw->gpio_oe_clr = (uint32_t)(~joy2 & 0x1F) << PIN_PA_BASE;
    }
}

bool matrix_bidir_command(const char *cmd, size_t len) {
    // "!r" status, "!r0" / "!r1" both directions off / on (stored, restarts),
    // "!rt<us>" blank time in microseconds (1..BLANK_US_MAX, stored since 0.15.1)
    if (len < 2 || cmd[0] != '!' || (cmd[1] != 'r' && cmd[1] != 'R')) return false;
    if (len == 2) {
        printf("both directions (reverse scans): %s (core 1: %s), blank time %lu us\n",
               bidir_req ? "on" : "off", bidir_act ? "on" : "off", (unsigned long)blank_us);
        printf("  !r1 on (default) / !r0 off (at once, stored), !rt<us> blank time 1..%d us (stored, default %d)\n",
               BLANK_US_MAX, BLANK_US_DEF);
        printf("  stored setting: %s\n", settings_get().bidir ? "on" : "off");
        uint32_t n0 = dbg_n;
        busy_wait_ms(10);
        uint32_t dn = dbg_n - n0;
        printf("  core 1: %lu ns per loop (both directions, measured now), PA pulled (reverse) %lu x, clock %lu MHz\n",
               (unsigned long)(dn ? 10000000u / dn : 0), (unsigned long)dbg_rev,
               (unsigned long)(clock_get_hz(clk_sys) / 1000000u));
        printf("  last reverse pull: lines low %04lx (PB.PA), pulled %04lx\n",
               (unsigned long)dbg_last_low, (unsigned long)dbg_last_own);
        uint32_t lv = ~sio_hw->gpio_in & 0xFFFFu;
        printf("  now: lines low %04lx (PB.PA), virtual keys:", (unsigned long)lv);
        for (int c = 0; c < 8; c++) printf(" %02x", current_kb.cols[c]);
        printf("\n");
        return true;
    }
    if (len == 3 && (cmd[2] == '0' || cmd[2] == '1')) {
        uint8_t v = (uint8_t)(cmd[2] - '0');
        set_bidir(v == 1);
        settings_t st = settings_get();
        st.bidir = v;
        int r = settings_save(&st);
        printf("both directions %s (core 1: %s) - %s\n", v ? "on" : "off", bidir_act ? "on" : "off",
               r == 0 ? "stored" : "NOT stored");
        return true;
    }
    if (len >= 4 && (cmd[2] == 't' || cmd[2] == 'T')) {
        unsigned v = 0;
        for (size_t i = 3; i < len; i++) {
            if (cmd[i] < '0' || cmd[i] > '9') return false;
            v = v * 10 + (unsigned)(cmd[i] - '0');
        }
        if (v < 1 || v > BLANK_US_MAX) { printf("blank time 1..%d us\n", BLANK_US_MAX); return true; }
        blank_us = v;
        if (!usb_mode) build_table();    // core 1 loads the blank time on a table change: apply at once
        settings_t st = settings_get();
        st.blank_us = (uint8_t)v;
        int r = settings_save(&st);
        printf("blank time %u us - %s\n", v, r == 0 ? "stored" : "NOT stored");
        return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// USB keyboard mode

#define PA_MASK (0xFFu << PIN_PA_BASE)
#define PB_MASK (0xFFu << PIN_PB_BASE)

static void set_pullups(bool on) {
    for (uint i = 0; i < 8; i++) {
        gpio_set_pulls(PIN_PA_BASE + i, on, false);
        gpio_set_pulls(PIN_PB_BASE + i, on, false);
    }
    gpio_set_pulls(PIN_RESTORE, on, false);
}

bool matrix_detect_c64(uint32_t ms, void (*idle)(void)) {
    // A running C64 scans the keyboard at least every 1/60 s by pulling PA lines
    // low. Without a C64 the lines stay high (Pico pull-ups; the CIA pull-ups
    // pull to 5 V, the inputs are 5 V tolerant).
    set_pullups(true);
    busy_wait_us(200);
    bool seen = false;
    absolute_time_t end = make_timeout_time_ms(ms);
    while (!time_reached(end) && !seen) {
        if (((sio_hw->gpio_in & PA_MASK) >> PIN_PA_BASE) != 0xFF) seen = true;
        if (idle) idle();
    }
    if (seen) set_pullups(false);   // back to C64 mode: the CIA has its own pull-ups
    return seen;
}

static void core1_scan(void) {
    flash_safe_execute_core_init();          // see core1_main
    kb_state_t last = {0};
    int stable = 0, c64_low = 0;
    for (;;) {
        // all lines released: a low PA line now means a C64 is scanning too
        if (((sio_hw->gpio_in & PA_MASK) >> PIN_PA_BASE) != 0xFF) {
            if (++c64_low >= 5) c64_seen = true;
        } else {
            c64_low = 0;
        }

        kb_state_t s = {0};
        for (uint col = 0; col < 8; col++) {
            sio_hw->gpio_oe_set = 1u << (PIN_PA_BASE + col);       // column low
            busy_wait_us(10);
            s.cols[col] = (uint8_t)~((sio_hw->gpio_in & PB_MASK) >> PIN_PB_BASE);
            sio_hw->gpio_oe_clr = 1u << (PIN_PA_BASE + col);       // release
            busy_wait_us(40);                                      // pull-up needs time
        }
        s.restore = !gpio_get(PIN_RESTORE);

        // debounce: publish a state once it was read 3 times in a row (~3 ms)
        if (memcmp(&s, &last, sizeof(s)) == 0) {
            if (stable < 3 && ++stable == 3) {
                scan_seq++;
                __dmb();
                scan_state = s;
                __dmb();
                scan_seq++;
            }
        } else {
            last = s;
            stable = 0;
        }
        busy_wait_us(500);
    }
}

void matrix_start_usb(void) {
    usb_mode = true;
    set_pullups(true);
    multicore_launch_core1(core1_scan);
}

bool matrix_usb_mode(void) { return usb_mode; }
bool matrix_c64_seen(void) { return c64_seen; }

void matrix_scan_get(kb_state_t *out) {
    uint32_t a, b;
    do {
        a = scan_seq;
        __dmb();
        *out = scan_state;
        __dmb();
        b = scan_seq;
    } while (a != b || (a & 1));
}

const kb_state_t *matrix_virtual(void) { return &current_kb; }

// Flash write: core 1 is paused for ~50 ms (flash_safe_execute) and its lines stay frozen. With keys
// held that is a state that fits only the column being scanned just then - the C64 crashed (Martin,
// 0.15.0-test11: CTRL + C= held while saving). So all keys are released first: core 1 switches to an
// empty table within one loop (~200 ns), 50 us are plenty. Joysticks stay (they are static anyway).
static kb_state_t flash_saved_kb;
static bool flash_quiet;

void matrix_flash_begin(void) {
    if (usb_mode || flash_quiet || !c64_running) return;
    flash_saved_kb = current_kb;
    memset(&current_kb, 0, sizeof(current_kb));
    build_table();
    busy_wait_us(50);
    flash_quiet = true;
}

void matrix_flash_end(void) {
    if (!flash_quiet) return;
    flash_quiet = false;
    current_kb = flash_saved_kb;
    build_table();
}

uint8_t matrix_own_rows(uint8_t pa) {
    const tables_t *t = active_table;
    uint8_t r = t->fwd[pa];
    if (bidir_req) r |= (uint8_t)(joy_lines >> 8);   // both directions: joystick 1 not in fwd
    return r;
}

void matrix_apply(const kb_state_t *s) {
    current_kb = *s;
    if (usb_mode) return;        // app / Bluetooth keys go to USB (usb_mode.c)
    c64ctl_filter(&current_kb);  // CTRL + C= + 1..8 / R: kernal switch, reset (off by default)
    s = &current_kb;
    build_table();
    gpio_set_dir(PIN_RESTORE, s->restore ? GPIO_OUT : GPIO_IN);
}

void matrix_release_all(void) {
    kb_state_t none = {0};
    matrix_apply(&none);
    matrix_set_joystick(0, 0);
}

void matrix_set_joystick(uint8_t port1, uint8_t port2) {
    if (usb_mode) return;        // no joystick ports without a C64
    port1 &= 0x1F;
    port2 &= 0x1F;
    uint32_t jl = (uint32_t)port2 | ((uint32_t)port1 << 8);
    bool changed = jl != joy_lines;
    joy2 = port2;
    joy_lines = jl;
    if (bidir_req) {             // core 1 pulls all lines itself (joysticks via the table)
        joy1 = port1;
        if (changed) build_table();
        return;
    }
    if (port1 != joy1) {
        joy1 = port1;
        build_table();
    }
    // Port 2: PA0..PA4 - only touched here (core 1 only changes PB bits).
    // The SIO set/clear registers are atomic, so both cores can use them.
    sio_hw->gpio_oe_set = (uint32_t)port2 << PIN_PA_BASE;
    sio_hw->gpio_oe_clr = (uint32_t)(~port2 & 0x1F) << PIN_PA_BASE;
}
