# Pico64 Keyboard

> 🇩🇪 **Deutsche Anleitung: [README.de.md](README.de.md)**

A tiny adapter that turns a **Raspberry Pi Pico 2 W** into a wireless keyboard and joystick
interface for the **Commodore 64** – use your phone with the
[Blue-64 Keyboard app](https://github.com/do2mad/blue64-keyboard-ios) (iPhone and Android),
a **Bluetooth keyboard** or a **Bluetooth gamepad** (e.g. 8BitDo).

**Get the app:** iPhone – [TestFlight beta](https://testflight.apple.com/join/jEn4tsP7) · Android – [APK in the latest release](https://github.com/do2mad/blue64-keyboard-ios/releases/latest)

The Pico plugs in between the C64 mainboard and the keyboard cable and emulates the keyboard
matrix in software. Apart from the Pico you only need **17 resistors and one diode** – no level
shifters and no crosspoint switch, because GPIO 0–25 of the RP2350 are 5 V tolerant.
The original keyboard and both joysticks keep working.

![Pico64 Keyboard V2 with pinout](hardware/images/v2-pinout.en.jpg)

*V2 PCB with pinout – fitting, kernal switch and C64U see [docs/HARDWARE.md](docs/HARDWARE.md).*

![Wiring](docs/wiring.png)

## Features

- Emulates the complete 8×8 keyboard matrix plus RESTORE – any number of keys at the same time
- Reacts very fast to every column the C64 selects (core 1 runs a lookup table from RAM),
  so programs that scan several columns at once work too
- **Both directions** (from 0.14.0, on by default): programs that scan the keyboard "the other
  way round" (drive the rows, read the columns) also see the keys from the app, Bluetooth keyboards
  and the CBM2 Keyboard – e.g. **Bruce Lee** (F3/F5/F7 on the title screen). Tested with Bruce Lee,
  BASIC and the **1541 Ultimate-II+** menu. Emergency off in the USB console: `!r0` (stored)
- Same Bluetooth LE service as the BT-64 / Blue-64 firmware with the BLE keyboard service –
  the Blue-64 Keyboard app works unchanged (the Pico shows up as **Pico64**)
- Type text and short BASIC listings from the app (snippets)
- **Bluetooth keyboards** (Classic and BLE) – German QWERTZ layout typed as printed, or
  positional mapping for games (F10 switches)
- **Bluetooth gamepads** (8BitDo, Xbox, PlayStation, Switch and many more, via
  [Bluepad32](https://github.com/ricardoquesada/bluepad32)) as **joystick in port 1 or 2**
- App, keyboard and gamepads can be used at the same time; **two app devices** (e.g. iPhone and iPad) at once
- **CBM-II keyboard** by cable or Bluetooth with the [CBM2 Keyboard](https://github.com/do2mad/cbm2-keyboard) adapter (from 0.13.1, socket J3 on the V2 PCB)
- **Kernal switching and reset** (from 0.15.0, off by default): up to 8 kernals through A13–A15 of
  a kernal switch, reset and hard reset (with EXROM) – with **RESTORE + 1 … 8** or holding RESTORE,
  also on the **real C64 keyboard** (see [below](#kernal-switching-and-reset)); from 0.15.1 also the
  **28-pin switch for the C64C** (board 250469, 7 kernals)
- **C64 Ultimate** (from 0.15.2): the Pico64 on the C64U's keyboard header, parallel to its own
  keyboard – **RESTORE + M / F / P** = menu / freeze / power off, RESTORE 2 s = reset (see
  [below](#c64-ultimate-c64u-from-0152))
- **Macros on CTRL + F1 … F8** (from 0.15.1): recorded and played on the keyboard, also on the real
  C64 keyboard (see [below](#macros-on-ctrl--f1--f8))
- USB keyboard without a C64: the real C64 keyboard on a Mac, PC or MiSTer
- USB console: every line you type in a terminal is typed on the C64, plus a key log for debugging
- Powered by the C64, no extra power supply

## Status

**v0.15.2 – working.** Tested on a breadbin C64 with an iPhone and an Android phone, Bluetooth
keyboards, gamepads and the CBM2 Keyboard. **PCB V2** with the Pico on top (soldered or plugged in)
and the socket for the CBM2 Keyboard – KiCad project, Gerber files, parts list and photos in
[hardware/](hardware/). Bluetooth keyboard and gamepad support still needs testing with more devices.

> **Hardware change in v0.10:** all 17 resistors are now 100 Ω (PA0–PA7 were 1 kΩ). Joystick
> port 2 needs this – everything else also works with the old values. See [docs/HARDWARE.md](docs/HARDWARE.md).

## Getting started

1. **Build the adapter** – PCB (KiCad project, Gerber files, parts list): [hardware/](hardware/); wiring and safety
   notes, also for perfboard: [docs/HARDWARE.md](docs/HARDWARE.md).
   Check the CN1 pinout of your C64 with a multimeter before soldering.
2. **Flash the firmware** – easiest on the [flash page](https://1mhz.de/Pico64/) straight from Chrome
   or Edge. Or: hold BOOTSEL, plug the Pico into your computer, drag
   `pico64-keyboard-vX.Y.Z.uf2` from the [latest release](https://github.com/do2mad/pico64-keyboard/releases/latest)
   onto the `RP2350` drive. Do this with the Pico **out of the C64** or with the C64 switched off.
3. **Plug it in** between CN1 and the keyboard cable, switch the C64 on – the Pico LED blinks
   (nothing connected yet).
4. **Connect with the app** – [Blue-64 Keyboard](https://github.com/do2mad/blue64-keyboard-ios)
   finds the Pico by itself, the LED stays on while connected.
5. **Or pair a Bluetooth keyboard / gamepad** – see below.

Building the firmware yourself: [docs/BUILDING.md](docs/BUILDING.md).
Bluetooth and cable protocol: [docs/PROTOCOL.md](docs/PROTOCOL.md).

## Bluetooth keyboard and gamepad

The Pico looks for keyboards and gamepads all the time. To pair a new one, put it into pairing
mode – it connects by itself within a few seconds (no PIN, no app needed). Paired devices
reconnect automatically when switched on. Up to 4 Bluetooth connections at the same time
(apps, keyboards and gamepads together).

- **Keyboard:** usually hold the Bluetooth / pairing key (or Fn + a channel key) for 3 s, see
  the keyboard's manual. If the keyboard asks for a code, type `0000` and Enter.
- **8BitDo gamepads:** switch on in **Android / D-input mode** (many models: hold **B + Start**)
  or **Switch mode** (**Y + Start**), then hold the pair button for 3 s. Modes differ per model –
  see the 8BitDo manual and the [Bluepad32 list of supported controllers](https://bluepad32.readthedocs.io/).
- **Other gamepads** (Xbox, PlayStation, Switch Pro …): normal pairing mode.

### Keyboard mapping

Two modes, **F10** switches (the USB console shows the current mode):

| Mode | What it does |
|---|---|
| **Symbolic** (default) | Types what is printed on a **German** keyboard: Shift+0 gives `=`, Shift+2 `"`, AltGr+Q `@`, Z and Y in the right place. Characters the C64 doesn't have (ä ö ü ß € …) are ignored. |
| **Positional** | Every key acts like the C64 key at the same place, SHIFT stays SHIFT – best for games and for the graphic characters. |

| PC key | C64 key |
|---|---|
| Esc | RUN/STOP |
| Tab | CTRL |
| Ctrl | CTRL |
| Alt, Windows/Cmd | C= |
| Backspace, Del | INST/DEL |
| Home | CLR/HOME |
| Insert | £ |
| F1 – F8 | F1 – F8 |
| F9, Page Up, Pause | RESTORE |
| Cursor keys | CRSR (up/left with SHIFT automatically) |
| F10 | switch mapping |

### Gamepad

| Gamepad | C64 |
|---|---|
| D-pad or left stick | joystick directions |
| A, B | fire |
| X | SPACE |
| Y | RETURN |
| Select / − | RUN/STOP |
| Start / + | F1 |
| L1 + R1 together | swap joystick port (1 ↔ 2) |

The first gamepad plays on **port 2** (most games), a second one on port 1.

## USB keyboard (without a C64)

Take the board out of the C64, plug the C64 keyboard cable into it and connect the Pico via USB
to a Mac, PC, Raspberry Pi or MiSTer: the **real C64 keyboard becomes a USB keyboard**. The app
and Bluetooth keyboards work at the same time and are sent via USB too.

The Pico decides when it starts: without USB power it can only be powered by the C64 → C64
mode. With USB power it listens for 0.6 s whether a C64 scans the keyboard → C64 mode,
otherwise USB keyboard. If a C64 starts scanning later, the Pico restarts in C64 mode by itself.
A C64 that is switched off but still connected pulls the lines low – the Pico then stays in C64
mode (the USB keyboard only works with the board outside the C64).

Choose the output with **RESTORE + F key** (stored):

| Keys | Output |
|---|---|
| RESTORE + F1 | MiSTer, C64 core (keys as the core expects them; RESTORE alone = F11) |
| RESTORE + F3 | PC, German layout |
| RESTORE + F5 | PC, US layout |
| RESTORE + F7 | Mac, German layout |
| RESTORE + F8 (SHIFT + F7) | Mac, US layout |

PC / Mac: types what is printed on the key (SHIFT + 2 = `"`, SHIFT + `:` = `[`). DEL = Backspace,
INST = Insert, CRSR = cursor keys, F1–F8, HOME / CLR = Home / End, RUN/STOP = Esc, ← = Tab,
CTRL = Ctrl, C= = Win / Cmd, £ = `\`. Like the original, the keyboard has no diodes, so some
three-key combinations show a phantom key.

In the USB console `!u` shows the mode, `!u0` … `!u4` choose the output.

## Kernal switching and reset

From 0.15.0 the Pico64 can drive a **kernal switch** (up to 8 kernals in one EPROM, e.g. a 27C512)
and reset the C64. The function is **off by default** – the pins are then plain inputs and have no
influence at all. Wiring: [docs/HARDWARE.md](docs/HARDWARE.md#kernal-switching-reset-and-hard-reset-from-0150).

| Keys | Action |
|---|---|
| **RESTORE + 1 … 8** | choose kernal 1–8 (kernal *n* = *n*-th 8 KB block of the EPROM), then reset – stored |
| **hold RESTORE 2 s** | reset – already while held (from 0.15.1; before: 1.5 s and only on release) |
| **keep holding RESTORE to 4 s** | **hard reset**: EXROM stays low a little longer, so the C64 also starts programs that "survive" a reset (CBM80 signature in RAM) cleanly into BASIC |
| **CTRL + C= + F3** | the Pico64 types its info on the C64, e.g. `pico64 v0.15.0 beide richtungen an, kernal 3 an` |
| **CTRL + C= + F5** | kernal switching / reset on or off (stored and shown) |

- RESTORE + digit and holding RESTORE work from the **app, Bluetooth keyboards** (RESTORE = F9,
  Page Up or Pause), the **CBM2 Keyboard, the C64 Keyboard Pico** and the **real C64 keyboard**. The
  Pico64 watches the real keyboard (an extra PIO follows the C64's keyboard scan) and reads RESTORE
  on its own line – so holding RESTORE always works, RESTORE + digit wherever the program scans the
  keyboard normally (BASIC, almost all programs). On the real keyboard the digit is typed for a
  moment, the reset follows at once; from the app and Bluetooth keyboards it is suppressed.
- CTRL + C= + F3 / F5 only from the app, Bluetooth keyboards and the wireless / cable keyboards (on
  the real keyboard F keys start functions with JiffyDOS & co.). With Sven's keyboard this matches its
  CTRL + C= + F1 (the keyboard's info).
- The kernal is only switched while the C64 is held in reset – the address lines never change while
  it runs. Switching off (F5 / `!k0`) leaves them as they are until the C64 is switched off.
- The reset shows on the screen while RESTORE is still held – so you know it was long enough. Sven's
  keyboard (C64 Keyboard Pico) holds RESTORE back for 1 s first (Prev/Next), there the reset comes
  after a good 3 s; it beeps along.
- Console: `!k` status (with the state of the pins), `!k1` / `!k0` on / off, `!kn1` … `!kn8` kernal,
  `!kr` reset, `!kh` hard reset, `!kt250` reset length in ms (20–3000), `!kk0` / `!kk1` real C64
  keyboard off / on, `!km7` / `!km8` C64C mode with 7 kernals / normal.

### C64C: 28-pin switch (from 0.15.1, tested on board 250469)

In the C64C (board 250469) BASIC and kernal share **one** 28-pin ROM. The board
**C64-Switchless-Multi-Kernal-27C256-adapter** by bwack (*shortboard* variant,
[github.com/bwack/C64-Switchless-Multi-Kernal-27C256-adapter](https://github.com/bwack/C64-Switchless-Multi-Kernal-27C256-adapter))
fits – **without its ATtiny85**, the Pico64 takes its place. The W27C512 holds BASIC in block 0 and
up to **7 kernals** in blocks 1–7. A 74LS08 / 74HCT08 on the board makes sure block 0 is read
whenever BASIC is accessed.

- `!km7` switches the mode on (stored): **RESTORE + 1 … 7** chooses kernal 1–7 (= block 1–7),
  RESTORE + 8 is ignored. The pattern 000 (BASIC as kernal = crash) is never put out.
- bwack's board has **no pull-ups** on these lines (the ATtiny drove them), only the RGB LED's
  resistors to GND. So in C64C mode the Pico64 **drives** A13–A15 with 0 V / 3.3 V, from power-on,
  also while the kernal function is off.
- Fit only a **74LS08 or 74HCT08**, **not a 74HC08** (it needs about 3.5 V for high).
- Wiring into the ATtiny socket: see [docs/HARDWARE.md](docs/HARDWARE.md#c64c-28-pin-switch-from-0151).
- Sven's keyboard: choose the list with **7 kernals** in its menu "Kernal", Prev/Next then wrap at 7.
  **In addition** the Pico64 itself must be set to `!km7` – the keyboard setting alone is not enough
  (otherwise kernal 1 = BASIC, no cursor, and everything is shifted by one).
- EPROM contents (W27C512, exactly 64 KB), every block 8 KB:
  `cat basic.bin k1.bin k2.bin k3.bin k4.bin k5.bin k6.bin k7.bin > c64c.bin`
  (block 0 = BASIC at 0x0000, kernal *n* at *n* × 0x2000). Do not use 16 KB files (BASIC + kernal
  together, e.g. 251913-01); fill empty blocks with a copy of kernal 1.

### C64 Ultimate (C64U) (from 0.15.2)

In the **C64 Ultimate** the Pico64 sits on the mainboard's **"Keyboard"** header. The C64U's keyboard
has its own controller and connects to the mainboard by USB-C – it stays connected and works as
always, the Pico64 types **in parallel** (app, Bluetooth keyboard, Sven's keyboard, CBM2 Keyboard).
Instead of kernal lines it works the C64U's **buttons**:

| Keys | Action | Pin |
|---|---|---|
| **hold RESTORE 2 s** | reset (no hard reset) | GP20 |
| **RESTORE + M** | C64U menu | GP19 |
| **RESTORE + F** | freeze | GP18 |
| **RESTORE + P** | **power off** (power button held 5 s) | GP21 |
| Sven's keyboard: **RESTORE + Next / Prev** | menu / freeze (C64 Keyboard Pico 0.2.14 or newer) | |

- **Jumper pin 28 (GND) – pin 29 (GP22)** on the Pico: read at power-on, then the C64U mode is fixed –
  the Pico64 **never starts as a USB keyboard** (not even with a USB cable) and refuses `!km7` / `!km8`.
  Without the jumper `!kmu` works too (stored), but the jumper is safer: the C64C mode would drive
  A13–A15.
- The function must be on: `!k1` or **CTRL + C= + F5**.
- M, F and P with RESTORE do not reach the C64U. After RESTORE + M / F / P there is no reset for that
  press, however long RESTORE is held.
- **Power on** only with the real button – the Pico64 is powered by the C64U and is off while the
  C64U is off.
- **Sven's keyboard:** set the menu **"Kernal" to "Aus"** (off). With a kernal list it holds RESTORE
  back for 1 s for Prev/Next, RESTORE + M then reacts very slowly.
- Real buttons for reset, menu, freeze and power (e.g. the Mad-Taster) may stay connected in parallel –
  all lines are only pulled to GND.
- Wiring: [docs/HARDWARE.md](docs/HARDWARE.md#c64-ultimate-c64u-from-0152). Console: `!kmu`,
  `!kr` reset, `!ku` menu, `!kf` freeze, `!kp` power off; `!k` shows the mode and the pins.

## Macros on CTRL + F1 … F8

From 0.15.1 the Pico64 keeps up to **8 macros** of 500 keys each – on the **real C64 keyboard**,
from the app, Bluetooth keyboards and the CBM2 Keyboard.

| Keys | Action |
|---|---|
| **CTRL + F1 / F3 / F5 / F7**, with SHIFT **F2 / F4 / F6 / F8**, short | play the macro (once all keys are released) |
| the same **held 2 s**, released | recording: the Pico64 types `f1 aufnahme jetzt, ende: ctrl+f1`, then the recording starts – type as usual, everything goes to the C64 as always |
| while recording **CTRL + F key** | end, stored: `f1 ok 9 tasten` |

- Why CTRL: the Pico64 cannot hold back keys of the real keyboard, so the combination always
  reaches the C64 too. With CTRL the KERNAL takes its CTRL table, and there the F keys give no
  character – also with JiffyDOS & co. (Exception: Datel's Delta Electronic DOS V1.2 switches its F
  keys off with CTRL + F8.)
- Every key is stored with SHIFT, CTRL and C= – so RETURN, cursor keys, colours and graphic
  characters work too.
- Recording and playing need the C64 to scan its keyboard (BASIC yes, while loading no). For "load,
  then LIST" use the keyboard buffer: `poke631,76:poke632,201:poke633,13:poke198,3:lO"$",8` + RETURN.
- Own flash area, kept over a firmware update.
- Console: `!m` list, `!m1` show, `!m1 lO"$",8~ret~` set (written like typed text: `a` = A,
  `A` = SHIFT + A), `!m1-` empty, `!mr1` record, `!mp1` play.
- Sven's keyboard (C64 Keyboard Pico) works the same way, with its own texts in the keyboard.
- In **USB keyboard mode** (without a C64) RESTORE + F key still chooses the USB output – the kernal
  function only works in the C64.

## USB console

**Easiest in the browser (from 0.15.1):** [1mhz.de/Pico64/konsole.html](https://1mhz.de/Pico64/konsole.html)
– plug the Pico64 in via USB, “Connect” (Chrome / Edge). All settings, kernal switching and macros by
clicking, type text on the C64, plus the output and an explained command list.

Or the classic way: connect the Pico via USB while it sits in the C64 (the diode protects both sides) and open a
terminal with 115200 baud, e.g. `screen /dev/tty.usbmodem* 115200` on a Mac.

- Every line you type is typed on the C64, followed by RETURN (letters unshifted, tokens like
  `~clr~`, `~home~`, `~f1~` work).
- A line with just `d` switches the key log on or off: every key state received via Bluetooth
  and every state applied to the matrix, with timestamps, plus the connection interval.
- `!s` status (app, keyboards, gamepads, joystick ports), `!p` switch keyboard mapping,
  `!b` search for new Bluetooth devices on/off, `!x` forget all paired keyboards / gamepads,
  `!u` USB keyboard mode (see above), `!r` both directions (status, `!r0` off / `!r1` on, stored;
  `!rt10` blank time in µs, 1–50, stored from 0.15.1 – helps e.g. with CIA replicas with weak
  pull-ups), `!k` kernal switching and reset, `!m` macros (see above), `!?` all settings as data lines (for
  the browser page).
- The start-up message only shows if the terminal is already connected at power-on – `!s` and
  `!r` show the current state at any time.

## Safety

- The Pico **never drives a C64 line high** (only exception: A13–A15 in C64C mode `!km7`, 3.3 V into
  the 74LS08/74HCT08 of bwack's board) – PB0–PB7, RESTORE and (for joystick 2) PA0–PA4
  are only pulled to GND or released (open drain), like a key switch or a joystick does.
- In C64U mode GP18–GP21 are also only pulled to GND, never high – the C64U's button lines carry 3.3 V.
- Use GP0–GP22 only. GP26–GP28 are **not** 5 V tolerant, GP23–25 and GP29 belong to the radio.
- 5 V tolerance only applies while the Pico is powered – which it always is, because it is
  powered by the C64.
- Use at your own risk. Check your wiring twice.

## Related projects

- [Blue-64 Keyboard](https://github.com/do2mad/blue64-keyboard-ios) – the app (iPhone and Android)
- [CBM2 Keyboard](https://github.com/do2mad/cbm2-keyboard) – a CBM-II keyboard (500/600/700) on the C64,
  connected to the Pico64 by cable or Bluetooth
- [Pico USB Keyboard](https://github.com/do2mad/pico-usb-keyboard) – the same app as a USB keyboard:
  a plain Pico 2 W without wiring, for the MiSTer C64 core, PC, Mac or Raspberry Pi
- [BT-64 with BLE keyboard service](https://github.com/do2mad/BT-64/tree/ble-keyboard) – the
  firmware extension for the BT-64 / Blue-64 adapter

## Discussion

Questions, photos, experiences: the thread in the (German) retro forum
[1mhz.de – Pico64-Keyboard, SPL BT-64 oder Blue-64 Tastaturadapter](https://1mhz.de/forum/thread/8761-pico64-keyboard-spl-bt-64-oder-blue-64-tastaturadapter/).
Bug reports and feature requests are also welcome as a GitHub issue.

## Credits & license

- Firmware © 2026 Martin Oswald – [1mhz.de](https://1mhz.de), [MIT License](LICENSE)
- Hardware (schematic, PCB) © 2026 Martin Oswald,
  [CC BY-SA 4.0](LICENSE-HARDWARE.md) – open hardware
- Uses the Raspberry Pi Pico SDK, BTstack, the CYW43 driver and
  [Bluepad32](https://github.com/ricardoquesada/bluepad32) by Ricardo Quesada – see [NOTICE](NOTICE)
- The Bluetooth service follows the protocol of the BLE keyboard extension for
  [BT-64 / Blue-64](https://github.com/sideprojectslab/BT-64) by SideProjectsLab
- C64 keyboard connector pinout after Ruud Baltissen

Changes: [CHANGELOG.md](CHANGELOG.md)

Commodore and Commodore 64 are trademarks of their respective owners. This project is not
affiliated with or endorsed by them, by Raspberry Pi Ltd. or by SideProjectsLab.
