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
// Optional (TEST, off by default, console !r1 / !r0, stored): "both directions". Some
// programs scan the other way round - port B as outputs, port A read (e.g. Bruce Lee).
// Then core 1 also watches PB0..7 and pulls the PA columns of the pressed keys whose
// row is low (second table "rev"). Rules (proposed by another Claude, thanks):
//   - only lines pulled low by somebody else count as source (own lines masked out,
//     otherwise column and row would keep each other low),
//   - a line just released is ignored for a blank time (it takes the CIA pull-up a moment
//     to pull it back up; otherwise its remaining low would count as a foreign source),
//   - one step only (no chains over several keys), never take over a line that is
//     already held low by somebody else,
//   - the joystick lines (port 1 PB0..4, port 2 PA0..4) are handled by core 1 too.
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
#include "btstack_tlv.h"
#include <stdio.h>

// Two sets of lookup tables; core 0 fills the inactive one and then switches the pointer.
// fwd: PB rows to pull for every PA value; rev: PA columns to pull for every PB value
// (rev only used with "both directions"). Placed in RAM, 256-byte aligned.
typedef struct { uint8_t fwd[256]; uint8_t rev[256]; } tables_t;
// (test8 tried SCRATCH_X for loop and tables: no gain - 606 ns per loop instead of 567.
// The loop was simply long. Everything stays in normal RAM.)
#define CORE1_DATA(name)
static tables_t tables[2] __attribute__((aligned(256))) CORE1_DATA("tables");
static tables_t *volatile active_table CORE1_DATA("vars") = &tables[0];

#define TLV_BIDIR       0x50363452u    // 'P64R': 1 = both directions
#define BLANK_US_DEF    2
static uint8_t joy2;                    // joystick port 2 bits (for switching back to normal mode)
static int  tlv_read = -1;              // diagnostics: result of reading the stored setting
static volatile uint32_t joy_lines CORE1_DATA("vars");       // both directions: PA0..4 = port 2, PB0..4 (bits 8..12) = port 1
static volatile uint32_t blank_us CORE1_DATA("vars") = BLANK_US_DEF;
// diagnostics (TEST): written by core 1, printed by "!r"
static volatile uint32_t dbg_loops, dbg_ns, dbg_slow, dbg_rev, dbg_fwd, dbg_last_low, dbg_last_own;

static kb_state_t current_kb;   // last keyboard state (core 0 only)
static uint8_t joy1;            // joystick port 1 bits, part of every table entry
static bool    usb_mode;        // true: no C64, core 1 scans the real keyboard

// USB mode: debounced state of the real keyboard, written by core 1
static volatile uint32_t scan_seq;          // odd while core 1 writes
static kb_state_t        scan_state;
static volatile bool     c64_seen;          // a running C64 pulls PA lines low

// Core 1 in C64 mode. Normal: watch PA, pull PB (fwd table). With "both directions"
// (TEST, bidir_act) also watch PB and pull PA (rev table), see above. The mode can be
// switched at any time (bidir_req, set by core 0): core 1 then releases all its lines
// and starts over in the other mode.
static volatile bool bidir_req CORE1_DATA("vars"), bidir_act CORE1_DATA("vars");

static void __not_in_flash_func(core1_main)(void) {
    // Allow core 0 to pause this core while it writes the flash (Bluetooth
    // pairing keys). The pause handler runs from RAM; the pins keep their state.
    flash_safe_execute_core_init();

    for (;;) {
        // normal mode: watch PA, pull PB (about 15 instructions per loop)
        uint32_t current = 0;
        while (!bidir_req) {
            const uint8_t *t = active_table->fwd;
            uint32_t pa = (sio_hw->gpio_in >> PIN_PA_BASE) & 0xFFu;
            uint32_t want = t[pa];
            if (want != current) {
                sio_hw->gpio_oe_set = (want & ~current) << PIN_PB_BASE;   // pull low
                sio_hw->gpio_oe_clr = (current & ~want) << PIN_PB_BASE;   // release
                current = want;
            }
        }
        sio_hw->gpio_oe_clr = current << PIN_PB_BASE;
        bidir_act = true;

        // both directions. The 1541 Ultimate menu reads the rows very soon after selecting
        // the columns ("*col = 0; if (*row != 0xFF)" in the next bus cycle): the forward
        // direction must react as fast as in normal mode (test7..10 with longer loops made
        // the menu skip lines). So:
        //  - FAST path (almost always): exactly like normal mode (PA -> fwd -> PB) plus a
        //    tiny check whether a row is low from outside;
        //  - SLOW path: only when a row stays low from outside for FOREIGN_LOOPS loops (a
        //    reverse scan like Bruce Lee - it waits ~4 us) or a joystick is active: full
        //    both-directions logic, back to the fast path once all is quiet again.
        // a = PA (columns), b = PB (rows); own = pulled by us, blank = released by us a
        // moment ago (still rising: not a source, but may be pulled again at once).
        #define FOREIGN_LOOPS 16u
        #define QUIET_LOOPS   64u
        uint32_t own_a = 0, own_b = 0, fcount = 0, n = 0;
        uint32_t t0 = timer_hw->timerawl;
        while (bidir_req) {
            // ---- fast path
            const uint8_t *fwd = active_table->fwd;
            uint32_t in = sio_hw->gpio_in;
            uint32_t want_b = fwd[in & 0xFFu];
            if (want_b != own_b) {
                sio_hw->gpio_oe_set = (want_b & ~own_b) << PIN_PB_BASE;   // pull low
                sio_hw->gpio_oe_clr = (own_b & ~want_b) << PIN_PB_BASE;   // release
                own_b = want_b;
            }
            uint32_t fb = ~(in >> 8) & ~own_b & 0xFFu;    // rows low from outside (or still rising)
            uint32_t joy = joy_lines;
            if ((++n & 0xFFFFu) == 0) {                   // every 65536 loops: speed of the fast path
                uint32_t t1 = timer_hw->timerawl;
                dbg_loops += 65536u;
                dbg_ns = (t1 - t0) * 1000u / 65536u;
                t0 = t1;
            }
            if (!fb && !joy) { fcount = 0; continue; }
            if (!joy && ++fcount < FOREIGN_LOOPS) continue;
            fcount = 0;

            // ---- slow path: full both-directions logic until quiet again
            dbg_slow++;
            uint32_t blank_a = 0, blank_b = 0, blank_n = 0, quiet = 0;
            uint32_t blank_steps = blank_us * 3u;         // slow loop ~300 ns
            while (bidir_req) {
                const tables_t *t = active_table;
                joy = joy_lines;
                uint32_t joy_a = joy & 0xFFu, joy_b = (joy >> 8) & 0xFFu;
                in = sio_hw->gpio_in;
                uint32_t keep_b = ~(own_b | blank_b);     // rows that count as foreign when low
                want_b = (t->fwd[((in | own_a | blank_a) & ~joy_a) & 0xFFu] & ~(~(in >> 8) & keep_b)) | joy_b;
                if (want_b != own_b) {
                    uint32_t rel = own_b & ~want_b;
                    sio_hw->gpio_oe_set = (want_b & ~own_b) << PIN_PB_BASE;
                    sio_hw->gpio_oe_clr = rel << PIN_PB_BASE;
                    if (rel) { blank_b |= rel; blank_n = blank_steps; }
                    if (want_b & ~own_b & ~joy_b) dbg_fwd++;
                    own_b = want_b;
                    keep_b = ~(own_b | blank_b);
                }
                fb = ~(in >> 8) & keep_b & 0xFFu;
                uint32_t low_a = ~in & 0xFFu;
                uint32_t src_b = fb | joy_b;
                uint32_t want_a = (t->rev[~src_b & 0xFFu] & ~(low_a & ~own_a & ~blank_a)) | joy_a;
                if (want_a != own_a) {
                    uint32_t rel = own_a & ~want_a;
                    sio_hw->gpio_oe_set = (want_a & ~own_a) << PIN_PA_BASE;
                    sio_hw->gpio_oe_clr = rel << PIN_PA_BASE;
                    if (rel) { blank_a |= rel; blank_n = blank_steps; }
                    if (want_a & ~own_a & ~joy_a) { dbg_rev++; dbg_last_low = ~in & 0xFFFFu; dbg_last_own = want_a | (own_b << 8); }
                    own_a = want_a;
                }
                if (blank_n && --blank_n == 0) blank_a = blank_b = 0;
                if (!fb && !joy && !own_a) { if (++quiet >= QUIET_LOOPS) break; }
                else quiet = 0;
            }
        }
        uint32_t own = own_a | (own_b << 8);
        sio_hw->gpio_oe_clr = own & 0xFFFFu;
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

static bool bidir_stored(void) {
    const btstack_tlv_t *tlv; void *ctx;
    btstack_tlv_get_instance(&tlv, &ctx);
    uint8_t v = 0;
    tlv_read = tlv ? tlv->get_tag(ctx, TLV_BIDIR, &v, 1) : -2;
    return tlv_read == 1 && v == 1;
}

void matrix_start_c64(void) {
    usb_mode = false;
    bidir_req = bidir_act = bidir_stored();
    build_table();
    multicore_launch_core1(core1_main);
}

bool matrix_bidir(void) { return bidir_req; }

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
    // "!rt<us>" blank time in microseconds (1..20, not stored)
    if (len < 2 || cmd[0] != '!' || (cmd[1] != 'r' && cmd[1] != 'R')) return false;
    if (len == 2) {
        printf("both directions (reverse scan, TEST): %s (core 1: %s), blank time %lu us\n",
               bidir_req ? "on" : "off", bidir_act ? "on" : "off", (unsigned long)blank_us);
        printf("  !r1 on / !r0 off (at once, also stored), !rt<us> blank time 1..20\n");
        printf("  stored setting read at start: %d (1 = found, 0/-1 = not found, -2 = no store)\n", tlv_read);
        printf("  core 1: fast path %lu loops, %lu ns per loop, slow path entered %lu x, PA pulled (reverse) %lu x, clock %lu MHz\n",
               (unsigned long)dbg_loops, (unsigned long)dbg_ns, (unsigned long)dbg_slow, (unsigned long)dbg_rev,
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
        const btstack_tlv_t *tlv; void *ctx;
        btstack_tlv_get_instance(&tlv, &ctx);
        int st = tlv ? tlv->store_tag(ctx, TLV_BIDIR, &v, 1) : -99;
        uint8_t back = 0xEE;
        int rd = tlv ? tlv->get_tag(ctx, TLV_BIDIR, &back, 1) : -99;
        printf("both directions %s (core 1: %s) - stored: result %d, read back %d / value %u\n",
               v ? "on" : "off", bidir_act ? "on" : "off", st, rd, back);
        return true;
    }
    if (len >= 4 && (cmd[2] == 't' || cmd[2] == 'T')) {
        unsigned v = 0;
        for (size_t i = 3; i < len; i++) {
            if (cmd[i] < '0' || cmd[i] > '9') return false;
            v = v * 10 + (unsigned)(cmd[i] - '0');
        }
        if (v < 1 || v > 20) { printf("blank time 1..20 us\n"); return true; }
        blank_us = v;
        printf("blank time %u us\n", v);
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

void matrix_apply(const kb_state_t *s) {
    current_kb = *s;
    if (usb_mode) return;        // app / Bluetooth keys go to USB (usb_mode.c)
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
    joy2 = port2;
    joy_lines = (uint32_t)port2 | ((uint32_t)port1 << 8);
    if (bidir_req) {             // core 1 pulls all lines itself
        joy1 = port1;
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
