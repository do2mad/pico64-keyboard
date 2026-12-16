# Hardware

*Deutsche Version: [HARDWARE.de.md](HARDWARE.de.md)*

## How it works

The C64 scans its keyboard through CIA 1:

1. It writes `$DC00` (port **A**, PA0–PA7) and pulls one or more **columns** low.
2. A few microseconds later it reads `$DC01` (port **B**, PB0–PB7). Every pressed key in an
   active column connects its **row** to that column and pulls the PB line low.

The Pico does exactly what the key switches would do:

- **Core 1** reads PA0–PA7 in a tight loop and looks up, in a table with 256 entries, which PB
  lines must be low for this column pattern. Reaction time is about 60–80 ns (9 instructions at
  150 MHz, code in RAM). The C64 reads several microseconds later.
- **Core 0** runs Bluetooth (BTstack + Bluepad32): the app service, Bluetooth keyboards and
  gamepads. It holds every key change long enough for the KERNAL (which scans every 1/60 s) and
  rebuilds the table on every change. It also runs the text feed, the USB console and the cable
  input for the CBM2 Keyboard.

**Joysticks** use the same lines: port 1 = PB0–PB4, port 2 = PA0–PA4 (up, down, left, right,
fire), a real joystick simply shorts them to GND. Gamepad port 1 is ORed into every table entry;
for port 2 the Pico pulls PA0–PA4 low itself – exactly what a joystick in port 2 does.

Because the table covers **every** column pattern, programs that select several columns at once
(e.g. `$DC00 = 0` for "any key?") work, and any number of keys can be pressed at the same time.

### The one rule

All C64 lines are **only pulled to GND or released** (open drain): PB0–PB7 and RESTORE for keys
and joystick 1, PA0–PA4 for joystick 2. The Pico never drives any of them high. That keeps it
compatible with the real keyboard, the joystick ports (which share these lines) and the CIA – and
no current flows into the C64 when the C64 is off and the Pico is powered via USB.

## Why the Pico 2 W

| Fact | Consequence |
|---|---|
| RP2350: GPIO 0–25 are **5 V tolerant** (while the chip is powered) | PA lines can be read directly, no level shifters |
| GPIO 26–29 (ADC) are **not** 5 V tolerant | never connect anything from the C64 there |
| On the Pico 2 W, GPIO 23, 24, 25 and 29 are used by the radio module | free and 5 V tolerant: **GP0–GP22** |
| Absolute maximum 5.5 V per pin | only use the C64 with a healthy power supply |
| BTstack is part of the Pico SDK | same Bluetooth stack as the BT-64, the service is compatible |

## Wiring

![Wiring](wiring.png)

Finished V2 board with pinout (J1 = the C64 keyboard connector CN1, same pin numbers, pin 1 at the bottom):

![Pico64 Keyboard V2 with pinout](../hardware/images/v2-pinout.en.jpg)

| C64 CN1 | Signal | Resistor | Pico | Pico pin |
|---|---|---|---|---|
| 13 | PA0 | 100 Ω | GP0 | 1 |
| 19 | PA1 | 100 Ω | GP1 | 2 |
| 18 | PA2 | 100 Ω | GP2 | 4 |
| 17 | PA3 | 100 Ω | GP3 | 5 |
| 16 | PA4 | 100 Ω | GP4 | 6 |
| 15 | PA5 | 100 Ω | GP5 | 7 |
| 14 | PA6 | 100 Ω | GP6 | 9 |
| 20 | PA7 | 100 Ω | GP7 | 10 |
| 12 | PB0 | 100 Ω | GP8 | 11 |
| 11 | PB1 | 100 Ω | GP9 | 12 |
| 10 | PB2 | 100 Ω | GP10 | 14 |
| 5 | PB3 | 100 Ω | GP11 | 15 |
| 8 | PB4 | 100 Ω | GP12 | 16 |
| 7 | PB5 | 100 Ω | GP13 | 17 |
| 6 | PB6 | 100 Ω | GP14 | 19 |
| 9 | PB7 | 100 Ω | GP15 | 20 |
| 3 | RESTORE | 100 Ω | GP16 | 21 |
| 4 | +5 V | Schottky 1N5817 (anode at the C64) | VSYS | 39 |
| 1 | GND | – | GND | 38 (PCB V2: 18) |
| 2 | key (no pin) | | | |

**GND:** all GND pins of the Pico are connected on the Pico (3, 8, 13, 18, 23, 28, 33, 38), any of
them works. On perfboard pin 38 is the handiest (next to VSYS); the **V2 PCB** uses **pin 18**.

CN1 pinout after Ruud Baltissen ("Commodore 64 keyboard connector and keyboard matrix").
**Check it with a multimeter before soldering** – GND (1), +5 V (4) and RESTORE (3) are easy to
verify, PA/PB by continuity to CIA 1 (pins 2–9 = PA0–PA7, 10–17 = PB0–PB7).

### Cable to the CBM2 Keyboard (V2 PCB, J3)

The [CBM2 Keyboard](https://github.com/do2mad/cbm2-keyboard) (a CBM-II keyboard on the C64) can be
connected with a 4-pin JST-XH cable, wired 1:1:

| J3 | Pico64 | CBM2 Keyboard |
|---|---|---|
| 1 | GP17 (pin 22), UART0 RX, pull-up | GP28 through 330 Ω – data, 115200 baud |
| 2 | GND | GP22 – cable detect |
| 3 | VSYS (after D1) | → 1N5817 → VSYS – power from the C64 |
| 4 | GND | GND |

Protocol: see [PROTOCOL.md](PROTOCOL.md#cable-input-cbm2-keyboard). Firmware 0.13.1 or newer.
On a perfboard adapter you can add the same socket.

### Kernal switching, reset and hard reset (from 0.15.0)

Free pins of the Pico 2 W, not brought out on the V2 PCB – wires straight to the Pico's pins. All
**open drain** like the C64 itself: pulled low or released, never driven to 5 V. GP18–GP22 are 5 V
tolerant.

| Pico | GPIO | Signal | on the C64 |
|---|---|---|---|
| pin 24 | GP18 | **RESET** | e.g. user port pin 3 or expansion port pin C |
| pin 25 | GP19 | **A13** | kernal switch |
| pin 26 | GP20 | **A14** | kernal switch |
| pin 27 | GP21 | **A15** | kernal switch |
| pin 29 | GP22 | **EXROM** | expansion port **pin 9** (top row) |

- The **kernal switch needs its own pull-ups** on A13–A15 (most have them).
- **Kernal *n* = *n*-th 8 KB block of the EPROM**: kernal 1 = A13–A15 low, kernal 8 = all released (high).
- **Finding EXROM on the expansion port:** top row pins 1–22, pins 1 and 22 = GND, pins 2 and 3 = +5 V –
  count from the side with +5 V on contacts 2/3 to the 9th contact. Without a cartridge it reads about 5 V.
- Off by default (`!k1` or CTRL + C= + F5 switches it on) – operation see the [README](../README.md#kernal-switching-and-reset).
- Idea for a later PCB: bring GP18–GP22 out to a pin header.

Until then: solder an angled pin header straight to pins 24–29 of the Pico (pin 28 = GND stays free, in the C64U it takes the jumper to pin 29),
see the right side of the [board photo](#wiring).

### C64C: 28-pin switch (from 0.15.1)

For the C64C (board 250469): bwack's board **C64-Switchless-Multi-Kernal-27C256-adapter**,
*shortboard* variant ([GitHub](https://github.com/bwack/C64-Switchless-Multi-Kernal-27C256-adapter)),
**without the ATtiny85**. The wires go into its socket:

| Pico | GPIO | Signal | ATtiny socket |
|---|---|---|---|
| pin 25 | GP19 | **A13** | pin 3 |
| pin 26 | GP20 | **A14** | pin 2 |
| pin 27 | GP21 | **A15** | pin 6 |
| (GND) | – | GND | pin 4 – not needed, ground comes through the C64 |

- Socket pins 1, 5, 7 and 8 stay free. RESET as above via GP18, EXROM via GP22.
- Console **`!km7`** (stored): 7 kernals in blocks 1–7 of the W27C512, block 0 = BASIC.
- The board has **no pull-ups** on these lines, only the RGB LED's resistors on J4 to GND (1 kΩ,
  3.3 kΩ, 560 Ω). So in C64C mode the Pico64 drives them with 0 V / 3.3 V – from power-on, also
  while the kernal function is off.
- **U2 only as 74LS08 or 74HCT08** – a 74HC08 does not take 3.3 V as a safe high.
- Tested on a C64C with board 250469 (12 Dec 2026, with a 74HCT08).

Build: the three ATtiny socket contacts (pins 3, 2, 6) are wired to three pins at the front of the
board (red A13, green A14, yellow A15):

![bwack shortboard from the top, wires from the ATtiny socket to the pins A13–A15](../hardware/images/c64c-switch-top.jpg)

| Bottom side with 74HCT08 (U2), ATtiny (U1) not fitted | Bare boards: Kernal Switcher and C64 shortboard V1.0 |
|---|---|
| ![Bottom side with U2](../hardware/images/c64c-switch-bottom.jpg) | ![Bare boards](../hardware/images/c64c-switch-bare.jpg) |

### C64 Ultimate (C64U) (from 0.15.3)

The Pico64 sits on the C64U mainboard's **"Keyboard"** header. The pins used for kernal switching
become **button lines** here:

| Pico | GPIO | Signal | on the C64U |
|---|---|---|---|
| pin 24 | GP18 | **FREEZE** | button header P4 |
| pin 25 | GP19 | **MENU** | button header P4 |
| pin 26 | GP20 | **RESET** | button header P4, "right" (as with the Mad-Taster) |
| pin 27 | GP21 | **POWER** | power button line, **through a Schottky diode** (see below) |
| pin 28 | GND | jumper | **jumper pin 28 – pin 29** = C64U mode |
| pin 29 | GP22 | jumper | (EXROM is not used in the C64U) |

- The lines carry **3.3 V** and are, like a button does, **only pulled to GND** (open drain) – the
  Pico64 never puts a voltage on them. GND comes through the keyboard header.
- **Power button (GP21):** Schottky diode (e.g. 1N5817, BAT43, BAT85), **cathode (stripe) to GP21**,
  anode to the power button line. The Pico64 can then only pull the line down; low is about
  0.2–0.3 V. The line carries 3.3 V even with the C64U off – measured 3.19 V with the (unpowered) Pico
  connected, 3.28 V with the C64U on; switching on with the real button still works normally. To
  switch off the Pico64 holds the line low for 5 s.
- The real buttons and the Mad-Taster may stay connected **in parallel**. The Mad-Taster ignores long
  presses (> 1.5 s), the 5 s for power off give no reset there.
- **Jumper GP22 – GND:** read at power-on for 100 µs with the internal pull-up, then the pin is free
  again. With the jumper the C64U mode is fixed (no start as a USB keyboard, no C64C mode).
- Tested on a C64U (2026-12-15/16) with Pico64 0.15.3 and C64 Keyboard Pico 0.2.16.

![Pico64 in the C64 Ultimate on the "Keyboard" header](../hardware/images/c64u-overview.jpg)

| Jumper pins 28–29 (pink) and the wires on GP18–GP21 | Button lines: Pico64 (red, yellow, blue) together with the existing buttons |
|---|---|
| ![Pico64 with jumper and wires](../hardware/images/c64u-pico64-jumper.jpg) | ![Button lines on the mainboard](../hardware/images/c64u-button-wires.jpg) |

### Why these resistors

All 17 resistors are **100 Ω**.

- **PA lines:** the Pico reads them, and pulls PA0–PA4 low for joystick port 2. Up to v0.9.1
  they were 1 kΩ – fine for reading, but too much for pulling a line low enough against the
  CIA's pull-up (joystick 2 would not work reliably). Adapters with 1 kΩ in PA still work for
  the keyboard and joystick port 1. Check: hold "up" on a gamepad assigned to port 2 and measure
  PA0 at CN1 pin 13 – below 0.4 V is good.
- **PB lines and RESTORE:** protection, but small enough to keep the low level well
  below the CIA's input threshold (V<sub>IL</sub> max. 0.8 V) against its pull-ups. The pull-ups
  on a real breadbin measured about 2.4 kΩ: with 100 Ω the line goes down to about 0.3 V, with the
  330 Ω of the first prototype only to 0.69 V – too close, some short key presses were missed.
  The firmware drives these pins with 12 mA strength and never drives them high, so 100 Ω is
  enough protection. Check: hold a key in the app and measure the PB line at CN1 – below 0.4 V is good.
- **Schottky diode:** the Pico is powered from the C64's +5 V. When USB is connected as well,
  the diode stops the Pico from feeding the C64 through VSYS (VBUS→VSYS already has a diode on
  the Pico board).

The Pico must be running whenever the C64 is running (5 V tolerance needs supply voltage) –
powering it from the C64 guarantees that.

## Parts list

| Qty | Part | Note |
|---|---|---|
| 1 | Raspberry Pi Pico 2 W | with pin headers or soldered directly |
| 17 | Resistor 100 Ω | or 2 × resistor network 8 × 100 Ω, isolated (Bourns 4116R-1-101) + 1 single resistor (RESTORE) |
| 1 | Schottky diode 1N5817 (or BAT54 SMD) | |
| 1 | Female header 1 × 20, 2.54 mm | goes onto CN1 on the mainboard |
| 1 | Male header 1 × 20, 2.54 mm | for the keyboard cable plug |
| 1 | JST-XH socket 4-pin (optional) | cable to the CBM2 Keyboard |
| 1 | PCB (see below) or perfboard | |

Material cost roughly 10–15 €.

## Mechanical

The adapter is a **pass-through**: the female header sits on CN1 on the mainboard, the male
header above it takes the keyboard cable plug, all 20 lines are connected 1:1. The Pico taps the
lines through the resistors. Mind the key pin (pin 2) so the keyboard cable cannot be plugged in
the wrong way round.

There is a **PCB** (V2) – KiCad project, Gerber files, parts list and photos in [../hardware/](../hardware/):
the Pico sits on top, soldered directly or plugged in with headers, plus the JST-XH socket J3 for
the CBM2 Keyboard. 47 × 68 mm.

## Test plan

1. **Without the C64:** flash the firmware, the LED blinks, the USB console shows
   "Pico64 Keyboard v… starting". The app finds "Pico64" and connects (LED on).
2. **Measure without the C64:** GP8–GP15 must never be actively high (3.3 V) – measure against
   GND while pressing keys in the app.
3. **In the C64, first power only:** plug in the adapter, switch the C64 on, the LED blinks,
   the original keyboard types normally.
4. **USB console:** type `print"hello"` + RETURN → appears on the C64.
5. **App:** typing, SHIFT / C= / CTRL, RESTORE with RUN/STOP, charset switch, snippets.
6. **Joysticks:** joysticks in port 1 and 2 keep working, also while the app is connected.
7. **Bluetooth keyboard / gamepad:** pair them (see the README), type, play a game on port 2,
   swap the gamepad to port 1 with L1 + R1.
8. **CBM2 Keyboard (V2):** plug in the cable, the CBM2 Keyboard's LED flashes every 4 s,
   C= + F10 on the CBM-II keyboard types its version.
9. **Games:** a few games with keyboard control, including ones that scan several columns at once.

## Known limitations / ideas

- **Pairing / allow list:** like the BT-64 extension, anyone in range can connect with the app.
- **Joystick in the app:** the joystick emulation is there (used by gamepads) – a joystick view
  in the app would be almost free.
- **While pairing:** when a new Bluetooth device is paired, the Pico writes the key to flash and
  core 1 pauses for some milliseconds – keys held at that moment can briefly show up wrong. (When
  saving its own settings the firmware releases all keys first from 0.15.0 – held keys had crashed
  the C64 there.)
- **Paddles / mouse:** not supported (they need the analogue POT lines, which are not on CN1).
