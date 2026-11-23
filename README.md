# ESP32-P4 Speech2Text

An offline dictation device for your computer. Hold the button, speak (English), and your words are typed as you talk. It plugs in over USB as a standard keyboard, so the computer needs no software, and nothing leaves the device.

**Status: firmware started.** The first step, the USB keyboard, passes its [board checks](docs/checklists/step-1-hid-keyboard.md): it types text correctly on the PC with the Canadian Multilingual layout, powered by the keyboard cable alone. [Spike A](docs/spikes/spike-a-results.md) passed: the speech model's kernels run correctly on our board's chip. [Spike B](docs/spikes/spike-b-results.md), which loads the model from the SD card and checks the output and speed on reference clips, is a conditional pass: 8/8 clips identical and faster than real time, with the SD bus at 20 MHz instead of 40.

## How it works

- **ESP32-P4 board:** M5Stack M5Stamp P4, with 32 MB PSRAM.
- **Speech recognition:** [esp32-pie-asr](https://github.com/BoumedineBillal/esp32-pie-asr) runs the Kroko streaming model on the device. The model is 26.65 MB, is stored on a microSD card, and is loaded into PSRAM at boot.
- **Microphone:** I2S MEMS mic (MS3625).
- **Controls:** a push-to-talk button, and a WS2812 LED that shows the device state.
- **Output:** a USB HID keyboard. The keyboard layout is chosen when the firmware is built; the default is Canadian Multilingual Standard.

## Documentation

- **[Spec v0](docs/spec-v0.md):** the full design: behaviour, hardware and wiring, software, testing, plan, and open questions. **Start here.**
- [Glossary](GLOSSARY.md): the project's vocabulary.
- [Architecture decisions](docs/adr/).
- Spikes:
  - [A: chip revision and kernels](docs/spikes/spike-a-chip-and-kernels.md), which also explains how to install ESP-IDF v6.1. [Results](docs/spikes/spike-a-results.md): pass.
  - [B: SD card, model load and golden clips](docs/spikes/spike-b-sd-and-golden-clips.md).

## License

Our code is Apache-2.0. The model weights are CC-BY-SA 4.0 (Kroko by Banafo) and are **not** distributed here. See the [spec](docs/spec-v0.md#7-licensing) for where to download them.

## Build

Clone with `--recurse-submodules`. ESP-IDF v6.1 ([how to install](docs/spikes/spike-a-chip-and-kernels.md)).

```bash
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host   # logic, on the PC
cd firmware && idf.py build                                                                     # firmware
```
