# ESP32-P4 Speech2Text

[![Host tests](https://github.com/JasonMejane/ESP32-P4-Speech2Text/actions/workflows/host-tests.yml/badge.svg)](https://github.com/JasonMejane/ESP32-P4-Speech2Text/actions/workflows/host-tests.yml)

An offline push-to-talk dictation device. Hold the button, speak (English), and your words are typed as you talk. It plugs into the computer as a standard USB keyboard: no software on the computer, nothing leaves the device.

v0 works end to end. All four board checklists passed on my board: [1](docs/checklists/step-1-hid-keyboard.md) USB keyboard, [2](docs/checklists/step-2-button-led.md) button and LED, [3](docs/checklists/step-3-mic-and-model.md) microphone and Model, [4](docs/checklists/step-4-dictation.md) full dictation (I skipped one step-3 check). I've tested it on Linux (KDE Wayland), not yet on Windows.

## How it works

- Board: M5Stack M5Stamp P4 (ESP32-P4, chip v1.3 on mine, 32 MB PSRAM, 16 MB flash).
- Speech recognition: [esp32-pie-asr](https://github.com/BoumedineBillal/esp32-pie-asr) runs the Kroko streaming model on the device, about 0.74× real time. The Model (26.65 MB) is read from a microSD card into PSRAM at boot; the device is ready about 10 s after power-on.
- Microphone: an MS3625 I2S MEMS mic, 16 kHz mono.
- Controls: one push-to-talk button, and one WS2812 LED that shows the state (blue breathing: booting; dim green: ready; red: listening; amber: finishing; red blinking: error).
- Output: a USB HID keyboard. The Keyboard Layout is fixed at build time, and so far the only one is Canadian Multilingual Standard (CMS). Characters the layout can't type are skipped.

## Hardware

| Part | Notes |
|---|---|
| M5Stack M5Stamp P4 ([docs, pin map, schematic](https://docs.m5stack.com/en/core/Stamp-P4)) | its own USB-C is for flashing and the debug console |
| MS3625 I2S microphone | sold as INMP441-compatible |
| Passive 3.3 V microSD breakout | no level shifter or regulator; 5 V "SPI modules" won't work |
| USB-C breakout with D+/D− | for the keyboard cable to the computer (USB-A at the computer end) |
| Schottky diode, 1N5817 or similar | keyboard VBUS → Stamp 5VIN |
| WS2812 LED | |
| Momentary push-button | to GND |

### Wiring

| Signal | Stamp pin |
|---|---|
| Keyboard USB D+ / D− | G27 / G26 |
| Keyboard USB VBUS | diode anode; cathode → **5VIN** |
| microSD CLK, CMD | G23, G21 |
| microSD D0, D1, D2, D3 | G16, G18, G17, G20 |
| microSD DET (optional, only logged) | G19 |
| Mic SCK, WS, SD | G12, G10, G8 (L/R to GND) |
| Button | G0 (to GND, internal pull-up) |
| LED DIN | G1 (VDD from 5VIN) |

microSD: 4-bit SDMMC slot 1 at 20 MHz, 10 µF + 100 nF at the card, the breakout's and the chip's internal pull-ups. The reasons are in [spec, section 4](docs/spec-v0.md#4-hardware) and [ADR 0003](docs/adr/0003-sd-on-sdmmc-slot1-gpio-matrix.md). D0 is on G16 because G22 was dead on my board.

> **Never plug both cables in at once** (the board's USB-C and the keyboard cable): I haven't tested that case. Flash over the board's USB-C with the keyboard cable unplugged, and use the device on the keyboard cable alone.

## Get the Model

The Model weights aren't in this repo, and they have their own licence terms (see [License](#license)). This script downloads them at a pinned revision and checks the SHA-256:

```bash
scripts/fetch-model.sh     # → models/kroko-en-q24-v1.bin
```

Copy `kroko-en-q24-v1.bin` to the top folder of a FAT32 microSD card.

## Build and flash

Clone with `--recurse-submodules`. You'll need ESP-IDF v6.1 ([install notes](docs/spikes/spike-a-chip-and-kernels.md#0-install-esp-idf-v61-once)).

```bash
source ~/esp/esp-idf-v6.1/export.sh
cd firmware
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

To check the button, LED and keyboard without a microSD card or mic, use the stand-in build, where each Press types `press N`:

```bash
idf.py -B build-stand-in -D SDKCONFIG=build-stand-in/sdkconfig \
       -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.stand_in" build
```

On the console (the board's USB-C), `l` prints the mic level and `f` fakes a Model failure.

The keyboard enumerates as `303a:4004`: Espressif's VID and a PID from its test/development range. That's fine for personal use, but before distributing devices, request a PID from Espressif's [usb-pids](https://github.com/espressif/usb-pids) programme and set it in `firmware/main/usb_keyboard.cpp`.

## Host tests

The pure logic (state machine, layout, typing, mic pipeline) runs on the PC, and the CMS table is checked against libxkbcommon.

```bash
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host
```

## Documentation

- [Spec v0](docs/spec-v0.md): behaviour, hardware, software, testing, plan, open questions. Start here.
- [Glossary](GLOSSARY.md): the project's vocabulary.
- [Project notes](docs/notes.md): board measurements, design decisions, open review items, commands.
- [Architecture decisions](docs/adr/).
- Board checklists: [docs/checklists/](docs/checklists/).
- Spikes: [A: chip and kernels](docs/spikes/spike-a-chip-and-kernels.md) ([results](docs/spikes/spike-a-results.md)), [B: SD card, Model load, golden clips](docs/spikes/spike-b-sd-and-golden-clips.md) ([results](docs/spikes/spike-b-results.md)).

## License

- This project's code: [Apache-2.0](LICENSE).
- ASR engine: [esp32-pie-asr](https://github.com/BoumedineBillal/esp32-pie-asr) (BoumedineBillal), Apache-2.0, used through a fork as a git submodule (`third_party/esp32-pie-asr`).
- Model weights: not part of this repo, not distributed here. Derived by esp32-pie-asr from Kroko by Banafo (2025-08-06 release). The [esp32-pie-asr model card](https://huggingface.co/BoumedineBillal/esp32-pie-asr-kroko-en) labels them CC-BY-SA 4.0, but [Banafo's model card history](https://huggingface.co/Banafo/Kroko-ASR/blob/de5691bd6b/README.md) states those `.onnx` models are for non-commercial use only. Check the licence yourself before using them for anything beyond personal, non-commercial use.
- ESP-IDF and the components fetched at build time (`esp_tinyusb`, `led_strip`) keep their own licences.
