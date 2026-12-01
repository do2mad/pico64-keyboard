# Building the firmware

*Deutsche Version: [BUILDING.de.md](BUILDING.de.md)*

You only need this if you want to change the firmware – a ready-to-flash `.uf2` is attached to
every [release](https://github.com/do2mad/pico64-keyboard/releases), and the
[flash page](https://1mhz.de/Pico64/) installs it straight from the browser.

Requirements: CMake, Ninja (or Make), the Arm GNU toolchain (`arm-none-eabi-gcc`) and the
**Raspberry Pi Pico SDK 2.2.0** with the `cyw43-driver` and `btstack` submodules, and git.
[Bluepad32](https://github.com/ricardoquesada/bluepad32) is downloaded automatically by CMake
(fixed revision `e9b755f`); to use a local copy add `-DBLUEPAD32_ROOT=/path/to/bluepad32`.

```sh
git clone --depth 1 --branch 2.2.0 https://github.com/raspberrypi/pico-sdk.git
cd pico-sdk && git submodule update --init lib/cyw43-driver lib/btstack && cd ..
export PICO_SDK_PATH=$PWD/pico-sdk

git clone https://github.com/do2mad/pico64-keyboard.git
cd pico64-keyboard/firmware
cmake -S . -B build -G Ninja
ninja -C build            # -> build/pico64.uf2
```

On macOS: `brew install cmake ninja` and `brew install --cask gcc-arm-embedded`.
Alternatively use the "Raspberry Pi Pico" extension for VS Code, which installs everything.

## Source overview

| File | Content |
|---|---|
| `matrix.c/.h` | pin assignment, core 1 loop (runs from the scratch RAM of core 1), lookup tables (both directions: one loop, PA and PB as one 16-bit word), open-drain outputs, joystick lines |
| `settings.c/.h` | settings (both directions, USB output, kernal/reset) in a flash sector of their own, below the Bluetooth flash bank; all keys are released before writing |
| `keys.c/.h` | key scheduler: merges app, keyboards, gamepad buttons and the cable input, hold times, key log |
| `ble_service.c/.h` | BLE service for the app (GATT, advertising), LED |
| `input_bt.c/.h` | Bluepad32 platform: Bluetooth keyboards and gamepads, port assignment |
| `keymap.c/.h` | HID keyboard → C64 keys (symbolic German / positional) |
| `joystick.c/.h` | joystick ports 1 and 2, minimum hold time |
| `textfeed.c/.h` | types text in BT-64 macro syntax (`~ret~`, `~clr~`, `~f1~` …) |
| `wire.c/.h` | cable input from the CBM2 Keyboard (UART on GP17) |
| `c64ctl.c/.h`, `c64ctl.pio` | kernal switching (A13–A15), reset and hard reset (EXROM) on GP18–22; RESTORE keys; the PIO follows the C64's keyboard scan (real C64 keyboard) |
| `version.h` | firmware version |
| `usb_kbd.c/.h` | USB device: serial console (CDC) and keyboard (HID) |
| `usb_mode.c/.h` | USB keyboard mode without a C64: scans the real C64 keyboard |
| `main.c` | start-up, mode detection, USB console |
| `pico64.gatt` | GATT database (compiled into `pico64.h` by the build) |
| `btstack_config.h` | BTstack configuration (Classic + LE, from the Bluepad32 example) |
| `sdkconfig.h` | Bluepad32 configuration |
| `tusb_config.h` | TinyUSB configuration |
| `CMakeLists.txt` | build for `PICO_BOARD=pico2_w`, fetches Bluepad32 |
