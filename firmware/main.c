// Pico64 Keyboard – C64 keyboard matrix adapter with Raspberry Pi Pico 2 W
// Copyright (c) 2026 Martin Oswald (1mhz.de) - SPDX-License-Identifier: MIT
//
// Core 1: emulates the C64 keyboard matrix and the joystick lines (matrix.c)
// Core 0: Bluetooth (BTstack + Bluepad32): app service, Bluetooth keyboards and
//         gamepads, key scheduling, text feed, USB console
//
// USB console (any terminal, 115200 baud): every line you type is typed on the
// C64 followed by RETURN. Letters are sent unshifted (= upper case on the C64),
// tokens like ~clr~ ~home~ ~f1~ work as in the app's text window.
// Commands (a line with only this):
//   d    key log on/off           !s   status
//   !p   keyboard mapping (symbolic DE / positional, same as F10)
//   !b   scanning for new Bluetooth devices on/off
//   !x   forget all paired Bluetooth keyboards / gamepads
//   !u   USB keyboard mode status, !u0..!u4 choose its output (see usb_mode.c)
//   !?   everything as "#" lines for the web console (konsole.html on the flash page)
//   !r   both directions (reverse scans): status, !r1 on (default) / !r0 off (stored), !rt<us> blank time
//   !m   macros on CTRL + F1..F8 (makro.c): list, !m<n> show, !m<n> <text> set, !m<n>- empty,
//        !mr<n> record, !mp<n> play. On the keyboard: CTRL + F-key short = play, held 2 s = record.
//
// USB keyboard mode: powered by USB and no C64 scanning the keyboard -> the
// real C64 keyboard on the board becomes a USB keyboard (PC, Mac, MiSTer).
// Without USB power the Pico can only be powered by the C64 -> C64 mode.

#include <stdio.h>
#include <ctype.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "btstack.h"
#include <uni.h>

#include "matrix.h"
#include "c64ctl.h"
#include "makro.h"
#include "version.h"
#include "keys.h"
#include "joystick.h"
#include "input_bt.h"
#include "textfeed.h"
#include "usb_kbd.h"
#include "usb_mode.h"
#include "wire.h"

#define CONSOLE_POLL_MS 20

static btstack_timer_source_t console_timer;
static char line[TEXTFEED_MAX - 8];
static size_t line_len;

static bool is_cmd(const char *cmd) {
    size_t n = strlen(cmd);
    if (line_len != n) return false;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)line[i]) != cmd[i]) return false;
    return true;
}

// "!?": everything for the web console (1mhz.de/Pico64/konsole.html), one "#" line each
static void dump(void) {
    printf("#dev pico64 " PICO64_VERSION "\n");
    printf("#cfg bidir %d\n#cfg rt %lu\n#cfg log %d\n", matrix_bidir() ? 1 : 0, (unsigned long)matrix_blank_us(),
           keys_debug() ? 1 : 0);
    c64ctl_dump();
    usb_mode_dump();
    input_bt_dump();
    makro_dump();
    printf("#end\n");
}

static bool handle_command(void) {
    if (is_cmd("d"))  { keys_toggle_debug();        return true; }
    if (is_cmd("!p")) { input_bt_toggle_keymap();   return true; }
    if (is_cmd("!s")) { printf("Pico64 Keyboard v" PICO64_VERSION "\n"); input_bt_status(); return true; }
    if (is_cmd("!?")) { dump();                     return true; }
    if (is_cmd("!b")) { input_bt_toggle_scan();     return true; }
    if (is_cmd("!x")) { input_bt_forget_all();      return true; }
    if (usb_mode_command(line, line_len))           return true;
    if (matrix_bidir_command(line, line_len))       return true;
    if (c64ctl_command(line, line_len))             return true;
    if (makro_command(line, line_len))              return true;
    return false;
}

static void console_poll(btstack_timer_source_t *ts) {
    int c;
    while ((c = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT) {
        if (c == '\r' || c == '\n') {
            if (line_len == 0 && c == '\n') continue;       // CR LF
            if (handle_command()) {
                line_len = 0;
                continue;
            }
            static char out[TEXTFEED_MAX];
            size_t n = 0;
            for (size_t i = 0; i < line_len && n < sizeof(out) - 6; i++)
                out[n++] = (char)tolower((unsigned char)line[i]);
            memcpy(&out[n], "~ret~", 5);
            n += 5;
            if (keys_type_text(out, n)) printf("typing: %.*s\n", (int)line_len, line);
            else                               printf("busy - try again\n");
            line_len = 0;
        } else if ((c == 8 || c == 127) && line_len > 0) {
            line_len--;
        } else if (c >= 32 && c < 127 && line_len < sizeof(line)) {
            line[line_len++] = (char)c;
        }
    }
    c64ctl_poll();               // keys seen on the real C64 keyboard (kernal switch / reset)
    btstack_run_loop_set_timer(ts, CONSOLE_POLL_MS);
    btstack_run_loop_add_timer(ts);
}

int main(void) {
    matrix_init();               // all C64 lines released first
    c64ctl_init();               // kernal lines (if switched on) before the C64's reset ends
    makro_init();                // macros on CTRL + F1..F8 (flash)

    if (cyw43_arch_init()) return -1;

    // C64 or USB keyboard? No USB power -> only the C64 can power us. With USB
    // power, a running C64 still shows itself by scanning the keyboard (a C64
    // that is switched off but connected pulls the lines low - also C64 mode).
    bool vbus = cyw43_arch_gpio_get(CYW43_WL_GPIO_VBUS_PIN);
    bool usb_keyboard = vbus && !c64ctl_c64u_jumper() && !matrix_detect_c64(600, NULL);   // C64U jumper: always C64

    // USB: serial console (+ keyboard in USB keyboard mode); TinyUSB is run by
    // usb_mode.c every 1 ms
    usb_kbd_init(usb_keyboard);
    stdio_init_all();

    if (usb_keyboard) matrix_start_usb();
    else            { matrix_start_c64(); c64ctl_start(); }
    printf("Pico64 Keyboard v" PICO64_VERSION " starting (%s)\n",
           usb_keyboard ? "USB keyboard, no C64" : (matrix_bidir() ? "C64, both directions" : "C64, normal scan only (!r1 = both directions)"));
    usb_mode_start(usb_keyboard);

    keys_init();
    joystick_init();
    wire_init();                 // CBM2 Keyboard via cable (GP17)

    console_timer.process = &console_poll;
    btstack_run_loop_set_timer(&console_timer, CONSOLE_POLL_MS);
    btstack_run_loop_add_timer(&console_timer);

    // Bluepad32 sets up BTstack (L2CAP, Security Manager, Classic + LE) and
    // switches Bluetooth on. When it is ready, input_bt.c starts the app
    // service (GATT + advertising) and the search for keyboards / gamepads.
    uni_platform_set_custom(input_bt_platform());
    uni_init(0, NULL);

    btstack_run_loop_execute();  // does not return
    return 0;
}
