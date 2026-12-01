// Pico64 Keyboard – settings in a flash sector of their own
// Copyright (c) 2026 Martin Oswald (1MHz.de) - SPDX-License-Identifier: MIT
//
// The BTstack TLV store (used by Bluepad32 for pairing keys) did not keep our own small
// values (store ok, read back: not found). So the Pico64 settings get their own 4 KB
// sector, right below the Bluetooth flash bank (which on the RP2350 sits below the last
// sector). Written with flash_safe_execute(): core 1 is paused meanwhile (it runs from
// RAM, the keyboard lines keep their state for the ~50 ms of the sector erase).

#include "settings.h"
#include "matrix.h"

#include <string.h>
#include "pico/stdlib.h"
#include "pico/flash.h"
#include "pico/btstack_flash_bank.h"
#include "hardware/flash.h"

#define SETTINGS_OFFSET (PICO_FLASH_BANK_STORAGE_OFFSET - FLASH_SECTOR_SIZE)
#define SETTINGS_MAGIC  0x53343650u            // 'P64S'

typedef struct {
    uint32_t   magic;
    settings_t s;
} stored_t;

static_assert(SETTINGS_OFFSET % FLASH_SECTOR_SIZE == 0, "settings sector not aligned");

settings_t settings_get(void) {
    const stored_t *p = (const stored_t *)(XIP_BASE + SETTINGS_OFFSET);
    settings_t s = { .bidir = 1, .usb_out = SETTINGS_UNSET };
    if (p->magic == SETTINGS_MAGIC) {
        s = p->s;
        if (s.bidir > 1) s.bidir = 1;
    }
    return s;
}

static void do_write(void *param) {
    flash_range_erase(SETTINGS_OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(SETTINGS_OFFSET, (const uint8_t *)param, FLASH_PAGE_SIZE);
}

int settings_save(const settings_t *s) {
    static uint8_t page[FLASH_PAGE_SIZE];
    memset(page, 0xFF, sizeof(page));
    stored_t st = { .magic = SETTINGS_MAGIC, .s = *s };
    memcpy(page, &st, sizeof(st));
    matrix_flash_begin();                        // keys released while core 1 is paused
    int r = flash_safe_execute(do_write, page, 500);
    matrix_flash_end();
    if (r != PICO_OK) return r;
    settings_t back = settings_get();
    return memcmp(&back, s, sizeof(back)) == 0 ? 0 : -100;
}
