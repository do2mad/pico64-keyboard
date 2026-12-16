// Pico64 Keyboard – macros on CTRL + F1..F8, recorded on the keyboard
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
//
// (0.15.1-test4, like the F-key texts of the C64 Keyboard Pico 0.2.13.) Works with the real C64
// keyboard and with keys from the app, Bluetooth keyboards and the CBM2 Keyboard. The real keyboard
// cannot be held back by the Pico64, so the combination has to be one the C64 ignores: with CTRL
// held the KERNAL takes its CTRL table, and there the F-keys give no character (also with SHIFT).
// (One exception known: Datel's Delta Electronic DOS ROM V1.2 switches its F-keys off with CTRL + F8.)
//
//   CTRL + F1 / F3 / F5 / F7, with SHIFT F2 / F4 / F6 / F8:
//     short          = type the macro (once all keys are released)
//     held 2 s       = record into this key: once all keys are released the Pico64 types
//                      "f1 aufnahme jetzt, ende: ctrl+f1" + SHIFT + RETURN, and only then the recording
//                      starts - type as usual (it goes to the C64 as always) ...
//                      (Nothing can be shown while CTRL is still held: the real CTRL cannot be held
//                      back, every typed key would become a CTRL key - colours, RVS.)
//     while recording: CTRL + any F-key ends it, the Pico64 types "f1 ok 23 tasten".
//   An empty key types "f1 leer, 2 s halten = aufnahme".
//
// Every newly pressed key is stored with the modifiers held (SHIFT, CTRL, C=). A modifier alone only
// while another one is held (SHIFT + C= switches the character set). Played back with 70 ms pressed,
// 50 ms released. Recording needs the C64 to read its keyboard (BASIC editor yes, while loading no) -
// the same holds for playing.
//
// Stored in two flash sectors of their own right below the settings sector (settings.c); a firmware
// update (UF2) does not touch them. Console: see makro_command().

#include "makro.h"
#include "keys.h"
#include "textfeed.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/flash.h"
#include "pico/btstack_flash_bank.h"
#include "hardware/flash.h"

#define MAKRO_SIZE   (2 * FLASH_SECTOR_SIZE)
#define MAKRO_OFFSET (PICO_FLASH_BANK_STORAGE_OFFSET - FLASH_SECTOR_SIZE - MAKRO_SIZE)   // below settings.c
#define MAKRO_MAGIC  0x4D343650u                // 'P64M'

#define HOLD_US    2000000
#define PRESS_MS   70
#define RELEASE_MS 50
#define MOD_MS     25          // modifiers alone before / after the key

// one key press: matrix code PA*8+PB (bits 0..5) and the modifiers (bits 8..10)
#define MOD_SHIFT 0x100
#define MOD_CTRL  0x200
#define MOD_CMDR  0x400

#define C_F1      4
#define C_F3      5
#define C_F5      6
#define C_F7      3
#define C_LSHIFT  (KB_LSHIFT_COL * 8 + KB_LSHIFT_ROW)
#define C_RSHIFT  (KB_RSHIFT_COL * 8 + KB_RSHIFT_ROW)
#define C_CTRL    (KB_CTRL_COL * 8 + KB_CTRL_ROW)
#define C_CMDR    (KB_CMDR_COL * 8 + KB_CMDR_ROW)

typedef struct {
    uint32_t magic;
    uint16_t len[MAKRO_SLOTS];
    uint16_t keys[MAKRO_SLOTS][MAKRO_MAX];
} store_t;

static_assert(sizeof(store_t) <= MAKRO_SIZE, "macros do not fit");
static_assert(MAKRO_OFFSET % FLASH_SECTOR_SIZE == 0, "macro sectors not aligned");

static union { store_t s; uint8_t raw[MAKRO_SIZE]; } st __attribute__((aligned(4)));

static const uint8_t fkeys[4] = { C_F1, C_F3, C_F5, C_F7 };
static const char *const slot_names[MAKRO_SLOTS] = { "f1", "f3", "f5", "f7", "f2", "f4", "f6", "f8" };

// a key source: real C64 keyboard or app / Bluetooth / cable
typedef struct {
    kb_state_t last;
    int        slot;             // CTRL + F-key going on (until the F-key is released), -1 = none
    bool       done;             // recording started / ended with it: no playing on release
    uint64_t   since;
} src_t;
static src_t src_real = { .slot = -1 }, src_inj = { .slot = -1 };

static int      rec_slot = -1;
static int      arm_slot = -1;       // held 2 s: recording starts once the hint is typed
static uint16_t rec[MAKRO_MAX];
static uint16_t rec_n;

static int      play_slot = -1;
static uint16_t play_pos;
static uint8_t  play_phase;      // 0 up, 1 modifiers only, 2 key down, 3 modifiers only after
static uint16_t play_key;
static int      play_pending = -1;   // CTRL + F-key released: played once all keys are released

static bool     save_pending;
static char     say[48];             // typed on the C64 once all keys are released
static bool     say_pending;

static bool held(const kb_state_t *s, uint8_t code) { return (s->cols[code >> 3] >> (code & 7)) & 1; }

static bool empty(const kb_state_t *s) {
    for (int i = 0; i < 8; i++) if (s->cols[i]) return false;
    return !s->restore;
}

static void say_text(const char *t) {
    snprintf(say, sizeof(say), "%s~sret~", t);       // SHIFT + RETURN: next line, no SYNTAX ERROR
    say_pending = true;
}

void makro_init(void) {
    const store_t *p = (const store_t *)(XIP_BASE + MAKRO_OFFSET);
    memset(&st, 0xFF, sizeof(st));
    if (p->magic == MAKRO_MAGIC) memcpy(&st.s, p, sizeof(store_t));
    else memset(&st.s, 0, sizeof(store_t));
    st.s.magic = MAKRO_MAGIC;
    for (int i = 0; i < MAKRO_SLOTS; i++) if (st.s.len[i] > MAKRO_MAX) st.s.len[i] = 0;
}

// ---------------------------------------------------------------------------
// flash

static void do_write(void *param) {
    uint32_t sector = (uint32_t)(uintptr_t)param;
    flash_range_erase(MAKRO_OFFSET + sector * FLASH_SECTOR_SIZE, FLASH_SECTOR_SIZE);
    flash_range_program(MAKRO_OFFSET + sector * FLASH_SECTOR_SIZE, st.raw + sector * FLASH_SECTOR_SIZE, FLASH_SECTOR_SIZE);
}

static bool save(void) {
    // one sector per call (~50 ms each); core 1 is paused meanwhile, so all keys are released first
    bool ok = true;
    for (uint32_t sec = 0; sec < MAKRO_SIZE / FLASH_SECTOR_SIZE && ok; sec++) {
        matrix_flash_begin();
        int r = flash_safe_execute(do_write, (void *)(uintptr_t)sec, 500);
        matrix_flash_end();
        if (r != PICO_OK) { printf("macros: flash write error %d\n", r); ok = false; }
    }
    if (ok && memcmp((const void *)(XIP_BASE + MAKRO_OFFSET), &st.s, sizeof(store_t)) != 0) {
        printf("macros: flash read back differs\n");
        ok = false;
    }
    return ok;
}

// ---------------------------------------------------------------------------
// recording

static bool is_mod(uint8_t code) {
    return code == C_LSHIFT || code == C_RSHIFT || code == C_CTRL || code == C_CMDR;
}

static bool is_fkey(uint8_t code) { return code == C_F1 || code == C_F3 || code == C_F5 || code == C_F7; }

static bool ctrl_only(const kb_state_t *s) { return held(s, C_CTRL) && !held(s, C_CMDR); }

static uint16_t mods_of(const kb_state_t *s, uint8_t except) {
    uint16_t m = 0;
    bool shift_key = except == C_LSHIFT || except == C_RSHIFT;
    if (!shift_key && (held(s, C_LSHIFT) || held(s, C_RSHIFT))) m |= MOD_SHIFT;
    if (except != C_CTRL && held(s, C_CTRL)) m |= MOD_CTRL;
    if (except != C_CMDR && held(s, C_CMDR)) m |= MOD_CMDR;
    return m;
}

static void record_keys(const kb_state_t *now, const kb_state_t *before) {
    for (uint8_t code = 0; code < 64; code++) {
        if (!held(now, code) || held(before, code)) continue;             // newly pressed only
        uint16_t m = mods_of(now, code);
        if (is_mod(code) && !m) continue;                                  // SHIFT / CTRL / C= alone
        if (is_fkey(code) && ctrl_only(now)) continue;                     // CTRL + F-key: the end
        if (rec_n < MAKRO_MAX) rec[rec_n++] = (uint16_t)(code | m);
    }
}

// the hint first, the recording starts in makro_poll once it is typed (keys typed meanwhile would
// mix with it on the screen)
static void record_arm(int slot) {
    arm_slot = slot;
    char t[40];
    snprintf(t, sizeof(t), "%s aufnahme jetzt, ende: ctrl+%s", slot_names[slot], slot_names[slot]);
    say_text(t);
    printf("macro CTRL + %s: recording starts once the hint is typed\n", slot_names[slot]);
}

static void record_start(int slot) {
    rec_slot = slot;
    rec_n = 0;
    printf("macro CTRL + %s: recording - type on the keyboard, CTRL + an F-key ends it\n", slot_names[slot]);
}

static void record_stop(void) {
    int slot = rec_slot;
    rec_slot = -1;
    // ended with CTRL + SHIFT + F-key: the SHIFT + CTRL stored on the way there is not part of it
    while (rec_n > 0 && is_mod((uint8_t)(rec[rec_n - 1] & 0x3F))) rec_n--;
    st.s.len[slot] = rec_n;
    memset(st.s.keys[slot], 0, sizeof(st.s.keys[slot]));
    memcpy(st.s.keys[slot], rec, rec_n * sizeof(rec[0]));
    save_pending = true;
    char t[24];
    if (rec_n) snprintf(t, sizeof(t), "%s ok %u tasten", slot_names[slot], rec_n);
    else       snprintf(t, sizeof(t), "%s leer", slot_names[slot]);
    say_text(t);
    printf("macro CTRL + %s: %u key presses stored\n", slot_names[slot], rec_n);
}

// ---------------------------------------------------------------------------
// CTRL + F-key

static void input(src_t *x, const kb_state_t *k) {
    if (x->slot >= 0) {
        if (!held(k, fkeys[x->slot & 3])) {                            // released
            if (!x->done) play_pending = x->slot;
            x->slot = -1;
        }
    } else if (ctrl_only(k)) {
        bool shift = held(k, C_LSHIFT) || held(k, C_RSHIFT);
        for (int i = 0; i < 4; i++)
            if (held(k, fkeys[i]) && !held(&x->last, fkeys[i])) {
                x->slot = i + (shift ? 4 : 0);
                x->since = time_us_64();
                x->done = rec_slot >= 0 || arm_slot >= 0;
                if (x->done) record_stop();
                break;
            }
    }
    if (rec_slot >= 0) record_keys(k, &x->last);
    x->last = *k;
}

static void hold_check(src_t *x) {
    if (x->slot < 0 || x->done || time_us_64() - x->since < HOLD_US) return;
    x->done = true;
    if (rec_slot < 0 && arm_slot < 0 && play_slot < 0) record_arm(x->slot);
}

void makro_injected(kb_state_t *s) {
    input(&src_inj, s);
    if (ctrl_only(s) || src_inj.slot >= 0)                             // the F-keys do not reach the C64
        s->cols[0] &= (uint8_t)~((1u << C_F1) | (1u << C_F3) | (1u << C_F5) | (1u << C_F7));   // all in PA column 0
}

void makro_real(const kb_state_t *s) { input(&src_real, s); }

// ---------------------------------------------------------------------------
// playback

bool makro_busy(void) { return play_slot >= 0; }

void makro_abort(void) { play_slot = -1; }

static void press_mods(kb_state_t *s, uint16_t k) {
    if (k & MOD_SHIFT) kb_press(s, KB_LSHIFT_COL, KB_LSHIFT_ROW);
    if (k & MOD_CTRL)  kb_press(s, KB_CTRL_COL, KB_CTRL_ROW);
    if (k & MOD_CMDR)  kb_press(s, KB_CMDR_COL, KB_CMDR_ROW);
}

// SHIFT / CTRL / C= go down MOD_MS before the key and up MOD_MS after it, like real typing (pressed
// in the same moment the C64U sometimes scanned the key without SHIFT)
bool makro_next(kb_state_t *out, uint32_t *ms) {
    if (play_slot < 0) return false;
    memset(out, 0, sizeof(*out));
    bool mods = (play_key & (MOD_SHIFT | MOD_CTRL | MOD_CMDR)) != 0;
    if (play_phase == 1) {
        press_mods(out, play_key);
        kb_press_code(out, (uint8_t)(play_key & 0x3F));
        play_phase = 2;
        *ms = PRESS_MS;
        return true;
    }
    if (play_phase == 2 && mods) {
        press_mods(out, play_key);
        play_phase = 3;
        *ms = MOD_MS;
        return true;
    }
    if (play_phase >= 2) {
        play_phase = 0;
        *ms = RELEASE_MS;
        return true;
    }
    if (play_pos < st.s.len[play_slot]) {
        play_key = st.s.keys[play_slot][play_pos++];
        if (play_key & (MOD_SHIFT | MOD_CTRL | MOD_CMDR)) {
            press_mods(out, play_key);
            play_phase = 1;
            *ms = MOD_MS;
        } else {
            kb_press_code(out, (uint8_t)(play_key & 0x3F));
            play_phase = 2;
            *ms = PRESS_MS;
        }
        return true;
    }
    play_slot = -1;                                    // done
    return false;
}

static void play(int slot) {
    if (st.s.len[slot] == 0) {
        char t[40];
        snprintf(t, sizeof(t), "%s leer, 2 s halten = aufnahme", slot_names[slot]);
        say_text(t);
        return;
    }
    play_slot = slot;
    play_pos = 0;
    play_phase = 0;
    keys_feed_start();
    printf("macro CTRL + %s: %u key presses\n", slot_names[slot], st.s.len[slot]);
}

void makro_poll(void) {
    hold_check(&src_real);
    hold_check(&src_inj);
    // the rest only once all keys are released (else CTRL would change what is typed)
    if (!empty(&src_real.last) || !empty(&src_inj.last) || keys_text_busy() || play_slot >= 0) return;
    if (save_pending) {
        save_pending = false;
        if (!save()) say_text("makro speicherfehler");
        return;
    }
    if (say_pending) {
        if (keys_type_text(say, strlen(say))) say_pending = false;
        return;
    }
    if (arm_slot >= 0) {                               // hint typed: now the recording starts
        record_start(arm_slot);
        arm_slot = -1;
        return;
    }
    if (play_pending >= 0) {
        int slot = play_pending;
        play_pending = -1;
        if (rec_slot < 0 && arm_slot < 0) play(slot);
    }
}

// ---------------------------------------------------------------------------
// console

static int fkey_slot(char c) {
    int f = c - '0';
    if (f < 1 || f > 8) return -1;
    return (f & 1) ? (f - 1) / 2 : 4 + f / 2 - 1;
}

static void print_slot_text(int slot) {
    uint16_t n = st.s.len[slot];
    for (uint16_t i = 0; i < n; i++) {
        uint16_t k = st.s.keys[slot][i];
        uint8_t code = (uint8_t)(k & 0x3F);
        char t[16];
        if (k & MOD_CTRL) printf("~ctrl-psh~");
        if (k & MOD_CMDR) printf("~cmdr-psh~");
        if (textfeed_key_text(code, (k & MOD_SHIFT) != 0, t, sizeof(t))) printf("%s", t);
        else if ((k & MOD_SHIFT) && textfeed_key_text(code, false, t, sizeof(t))) printf("~shft-psh~%s~shft-rel~", t);
        else printf("{%u}", code);
        if (k & MOD_CMDR) printf("~cmdr-rel~");
        if (k & MOD_CTRL) printf("~ctrl-rel~");
    }
}

static void print_slot(int slot) {
    printf("CTRL + %s (%u key presses): ", slot_names[slot], st.s.len[slot]);
    print_slot_text(slot);
    printf("\n");
}

void makro_dump(void) {
    for (int f = 1; f <= 8; f++) {
        int slot = fkey_slot((char)('0' + f));
        printf("#mac %d ", f);
        print_slot_text(slot);
        printf("\n");
    }
}

// append = add to the slot (long texts come in pieces: console !m<n>+<text>, web console backup 0.15.2)
static int set_text(int slot, const char *text, size_t n, bool append) {
    static kb_state_t states[MAKRO_MAX];
    size_t c = textfeed_parse(text, n, states, MAKRO_MAX);
    uint16_t len = append ? st.s.len[slot] : 0;
    for (size_t i = 0; i < c; i++) {
        const kb_state_t *s = &states[i];
        uint16_t m = 0;
        int key = -1;
        for (uint8_t code = 0; code < 64; code++) {
            if (!held(s, code)) continue;
            if (code == C_LSHIFT || code == C_RSHIFT) m |= MOD_SHIFT;
            else if (code == C_CTRL) m |= MOD_CTRL;
            else if (code == C_CMDR) m |= MOD_CMDR;
            else if (key < 0) key = code;
        }
        if (key < 0) {                                  // a modifier alone (~lsh~ ~cmdr~ ...)
            for (uint8_t code = 0; code < 64 && key < 0; code++) if (held(s, code)) key = code;
            if (key < 0) continue;                      // RESTORE (~rest~) is not stored
            m = 0;
        }
        if (len >= MAKRO_MAX) break;
        st.s.keys[slot][len++] = (uint16_t)(key | m);
    }
    st.s.len[slot] = len;
    return save() ? len : -1;
}

bool makro_command(const char *cmd, size_t len) {
    if (len < 2 || cmd[0] != '!' || (cmd[1] != 'm' && cmd[1] != 'M')) return false;
    if (len == 2) {
        for (int f = 1; f <= 8; f++) print_slot(fkey_slot((char)('0' + f)));
        printf("CTRL + F-key short = play, held 2 s = record (end: CTRL + F-key)\n"
               "!m<1..8> <text> sets CTRL + F<n> (syntax as typed text: a = A, A = SHIFT + A, ~ret~ ...),\n"
               "!m<n>+<text> appends, !m<n>- empties it, !mr<n> records on the keyboard, !mp<n> plays it\n");
        return true;
    }
    size_t i = 2;
    char op = (char)tolower((unsigned char)cmd[i]);
    if (op == 'r' || op == 'p') i++;
    else op = 0;
    int slot = i < len ? fkey_slot(cmd[i]) : -1;
    if (slot < 0) { printf("F-key 1..8, e.g. !m1 or !mr3\n"); return true; }
    i++;
    if (op == 'r') {
        if (rec_slot >= 0) record_stop();
        record_arm(slot);
    } else if (op == 'p') {
        if (play_slot >= 0 || keys_text_busy()) printf("busy\n");
        else play_pending = slot;
    } else if (i < len && cmd[i] == '-') {
        st.s.len[slot] = 0;
        memset(st.s.keys[slot], 0, sizeof(st.s.keys[slot]));
        printf("CTRL + %s %s\n", slot_names[slot], save() ? "emptied" : "- flash error");
    } else if (i < len && (cmd[i] == ' ' || cmd[i] == '+')) {   // '+' = append
        if (play_slot == slot) { printf("busy\n"); return true; }
        if (set_text(slot, cmd + i + 1, len - i - 1, cmd[i] == '+') < 0) printf("CTRL + %s: flash error\n", slot_names[slot]);
        else print_slot(slot);
    } else print_slot(slot);
    return true;
}
