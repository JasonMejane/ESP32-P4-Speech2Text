# Spec v0: ESP32-P4 Speech2Text

Status: **firmware: [step 1](checklists/step-1-hid-keyboard.md) passed on the board; [step 2](checklists/step-2-button-led.md) passed on the board; [step 3](checklists/step-3-mic-and-model.md) passed on the board; [step 4](checklists/step-4-dictation.md) passed on the board. [Spike A](spikes/spike-a-results.md) passed (2026-11-09). [Spike B](spikes/spike-b-results.md): conditional pass (2026-11-22, SD at 20 MHz). [ADR 0002](adr/0002-port-pie-asr-to-p4-v1-on-m5stamp.md) accepted.**
Vocabulary: [GLOSSARY.md](../GLOSSARY.md). Decisions: [docs/adr/](adr/).

## 1. What it is

A USB device that types what you say into the Host, fully offline. Hold the Push-to-Talk Button, speak, release. The text appears as you speak, through a standard USB HID keyboard, with no Host software.

## 2. Scope

**In v0**
- English, free-form dictation. The Model is esp32-pie-asr's Kroko streaming Zipformer2, 26.65 MB.
- Streaming typing during a Press, then Finishing after release.
- One WS2812 status LED and one Push-to-Talk Button.
- Host: Linux required, Windows desired.
- Keyboard Layout fixed at compile time (`keyboard::cms_layout()` in `firmware/main/app_main.cpp`). Only Canadian Multilingual Standard (CMS) so far.

**Not in v0**
- OLED screen.
- French or any language other than English. No suitable free-form model exists for the P4.
- Converting numbers to digits. The Model writes "twenty two", and it stays that way.
- Post-processing of the Model's casing and punctuation.
- A USB serial (CDC) interface on the keyboard port, a Host companion app, or changing settings at runtime.
- Custom PCB. **The hardware is always off-the-shelf.**

## 3. Behaviour

### States (LED)

| State | Meaning | LED |
|---|---|---|
| Booting | powered, Model not yet in memory, or the microphone in its 1 s start-up discard | blue, breathing |
| Ready | Model loaded, microphone ready, Host keyboard set up, waiting for a Press | dim green |
| Listening | Press in progress, final words typed as they come | solid red |
| Finishing | Press ended. Recognising the audio already captured and typing the rest. No new audio | amber |
| Error | Model missing or corrupt, no SD card, the microphone not ready 5 s after the Model, the Host has not set up the keyboard, or the recogniser stuck in Finishing | red, blinking |

### Rules

- A Press only counts if it **starts in Ready**. It is ignored in Booting, Error and Finishing, so Transcripts never interleave.
- A Press ends on release, or at the **Press Cap of 120 s**, which acts as if the button were released. The cap is a safety net against a stuck button.
- Finishing lasts about 2 s, the Model's word-finalisation delay. Then the device types **one Trailing Space** (no Enter) and returns to Ready. If the Press typed nothing, no space either.
- Only **final** words are typed. The Model never revises committed tokens, so no backspacing is needed. A word split by the decoder's timeout can continue without a space (the `cont` flag), so join it correctly.
- Text is typed as the Model produces it: mixed case and punctuation.
- A character the Keyboard Layout cannot produce is **skipped** and logged on the debug port. CMS types all printable ASCII but `^`, `` ` `` and `~` (dead keys), and é è à ç ù with their capitals. Curly quotes and long dashes are typed as their plain forms.
- **CapsLock compensation:** the device reads the Host's CapsLock LED state and inverts Shift for letters. CMS digits under CapsLock on Linux have a known xkb bug; on the board (step 1, KDE Wayland) digits stayed digits.
- Typing pace: a **5 ms** delay between HID reports (about 100 characters/s), a compile-time constant (`TextTyper::DEFAULT_REPORT_DELAY_MS` in `firmware/components/keyboard/include/text_typer.hpp`).
- The Host keyboard going away (unplug or suspend), or a typing failure, **during** Listening or Finishing aborts the Press: nothing more is typed, the device goes to Error, then back to Ready once the Host is back **and** the recogniser has finished flushing.
- Finishing that has not ended after 10 s means the recogniser is stuck: Error until a reboot, as a Model failure.
- A microphone not ready 5 s after the Model is loaded (its start-up discard is 1 s): Error until a reboot, as a Model failure.

## 4. Hardware

| Part | Choice | Notes |
|---|---|---|
| MCU board | **M5Stack M5Stamp P4** ([docs](https://docs.m5stack.com/en/core/Stamp-P4)), ESP32-P4NRW32, 32 MB PSRAM, 16 MB flash, listed at 360 MHz | Probably **chip revision v1.x**. esp32-pie-asr targets v3 → ADR 0002, Spikes A/B |
| Microphone | **MS3625**, sold as INMP441-compatible I2S MEMS | No manufacturer datasheet found. 16 kHz mono expected |
| Storage | **passive 3.3 V microSD breakout** on **SDMMC slot 1, 4-bit, GPIO matrix** (1-bit fallback) | Not SPI (too slow). Not slot 0 (pins behind a 0.4 mm board-to-board connector) → ADR 0003. 5 V "SPI modules" with buffers won't work |
| Keyboard USB | USB-C breakout **with D+/D−** on the **FS OTG pads** | Debug and flashing stay on the board's own USB-C (USB-Serial-JTAG) |
| Power diode | Schottky **1N5817** (through-hole) or SS14 / B5819W / PMEG2010 (SMD). **1N4007 accepted for prototypes** | Keyboard VBUS → anode, cathode → Stamp 5V pad. With a Schottky, about 4.6 V reaches the board's SY8089 regulator, which is enough. With a 1N4007, about 0.8–0.9 V is lost, leaving about 3.9 V in the worst case (4.75 V VBUS). The SY8089 needs about 3.5 V to hold 3.3 V, so the margin is small. Check: the 5V pad reads ≥ 3.7 V while the device is recognising speech. If brownout resets appear, switch to a Schottky |
| LED | **WS2812** | 3.3 V data on a 4.6 V supply is marginal but accepted |
| Button | momentary push-button to GND | internal pull-up, debounced in firmware |

### Wiring

Keyboard USB (pins confirmed on the M5Stamp P4 schematic of 2026-03-16):

| USB-C breakout | Stamp |
|---|---|
| VBUS | diode anode → cathode → **5V** pad |
| GND | GND |
| D+ (A6/B6) | **G27** (GPIO27/USB1P1_1+) |
| D− (A7/B7) | **G26** (GPIO26/USB1P1_1−) |
| CC1, CC2 | not needed: the Host end is always USB-A. Only a USB-C to USB-C cable needs 5.1 kΩ to GND on each |

Keep D+/D− short (under 10 cm) and twisted. No external pull-ups. Optional ESD protection: USBLC6-2SC6.

SD: CLK G23, CMD G21, D0 G16, D1 G18, D2 G17, D3 G20, DET G19 (card detect, only logged). CLK drive strength 0 (Spike B). Pull-ups on CMD and D0–D3: the breakout's built-in 47 kΩ. 10 µF + 100 nF at the card.

I2S mic: SCK **G12**, WS **G10**, SD **G8**, L/R to GND. Button **G0**, LED data **G1** (the 32 kHz crystal pins: the RTC clock runs on the internal RC). Still free: G2–G7, G13–G15 and G39. G22 is dead on this board, do not use.
Pins to avoid: G24–G27 (USB), G34–G36 (straps), G37/G38 (UART0), G28–G33/G41/G52 (Ethernet, if used).

## 5. Software

- **ESP-IDF v6.1** (required by esp32-pie-asr). Our code in **C++17**, with no exceptions and no RTTI.
- **ASR engine:** a GitHub fork of `BoumedineBillal/esp32-pie-asr` (`JasonMejane/esp32-pie-asr`, branch `m5stamp`) as a git submodule in `third_party/`. Base commit `68fcf81`. The fork is public: nothing about this project goes in it. Keep the changes small so it rebases easily:
  - `p4sdcard`: slot, pins and power become configurable.
  - The mic source swaps ES8311 for `i2s_std` RX. About 100 lines in `audio_ring.cpp`.
  - Build settings for a v1 chip, if needed.
- **USB:** esp_tinyusb, **HID keyboard only**, on the **full-speed port** (`TINYUSB_PORT_FULL_SPEED_0`). The library defaults to HS on the P4. VID:PID `303a:4004` (serial `0001`) is from Espressif's test/development range: fine for personal use; request a PID from [espressif/usb-pids](https://github.com/espressif/usb-pids) before distributing devices.
- **Logs:** USB-Serial-JTAG console on the board's own USB-C.
- **Our modules, each behind an interface so it can be faked in host tests:**
  - `AudioSource`: the I2S microphone.
  - `TextSink`: the HID keyboard.
  - `KeyboardLayout`: text → keystrokes; CMS first.
  - The device state machine.
  - The Press logic, including the Press Cap.
  - The LED driver.
- **CMS layout table:** written by us, checked against kbdlayout.info (KBDCAN, KLID 00011009). QMK's table is GPL-2.0, so we don't copy it.

## 6. Testing

- **Test-first, ≥ 90 % coverage** on pure logic: state machine, Press and Cap rules, text → keystroke mapping, CapsLock compensation, Trailing Space and the `cont` word joining. Run on the PC with ESP-IDF's Linux target or CMake + Unity.
- **Driver glue** (I2S, SDMMC, USB, LED): a manual checklist on the board.

## 7. Licensing

- Our code: **Apache-2.0**, the same as esp32-pie-asr.
- Model weights: derived from Kroko by Banafo (2025-08-06 release). Licence unclear: labelled CC-BY-SA 4.0 by the esp32-pie-asr model card, non-commercial only per [Banafo's model card history](https://huggingface.co/Banafo/Kroko-ASR/blob/de5691bd6b/README.md) (see README, License). **Never redistributed.** Users download them from upstream (Hugging Face `BoumedineBillal/esp32-pie-asr-kroko-en`, revision `d97c28a8`), e.g. with `scripts/fetch-model.sh`. File `kroko-en-q24-v1.bin`, 26,651,392 bytes, CRC-32 `bd3ff13c`, SHA-256 `52673e74be9b44948640c6652ce8fd5b2b1b1faa4a66f3f8e43105405a38ce9f`.

## 8. Plan

1. **Spike A**: read the chip revision; run 22 PIE kernel tests. Flash only. → `docs/spikes/spike-a-results.md`: **passed** on chip v1.3, 2026-11-09.
2. **Spike B**, only if A passes: wire the SD card; Model load < 10 s; 8/8 golden clips identical; mean chunk time < 1100 ms. → `docs/spikes/spike-b-results.md`. If A or B fails, choose the fallback from the cause: rewrite the rounding kernels, or move to a v3 board.
3. If both pass, set ADR 0002 to `accepted`, then:
   - fork esp32-pie-asr on GitHub; (done)
   - create our GitHub repo, private until v0 works; (done: public from v0)
   - add the fork as a submodule; (done)
   - start the firmware test-first. (done: steps 1–4 passed on the board)
4. Suggested firmware order, each step on the board before the next:
   1. HID keyboard typing a fixed string through `KeyboardLayout`/CMS.
   2. Button + LED + state machine.
   3. I2S mic captured into the engine.
   4. The full Press → Transcript flow.

## 9. Open questions

- Behaviour of CMS digits under CapsLock on other Linux desktops. The xkb tables are right (`tests/host/test_cms_xkb.cpp`); KDE Wayland passed in the step 1 checklist.
- MS3625 actual specs (bit depth, sensitivity). The gain is fixed at build time in our driver (`MIC_GAIN`, ×4 ≈ +12 dB); measure the level on the device (console `l`) and tune it.
- Windows support in v0: "desired", to be tested once Linux works.

## 10. Key facts from research (Nov 2026)

- esp32-pie-asr runs at about 0.70× real time on a v3 chip at 400 MHz: 895.8 ms per 1.28 s chunk. Word error rate is 4.34 % on clean speech and 10.26 % on harder speech. Words are final about 2 s after being spoken. It needs 32 MB PSRAM.
- Porting to v1:
  - All 34 PIE mnemonics exist on v1; selecting v1 is a rebuild with `ESP32P4_SELECTS_REV_LESS_V3=y`.
  - **Risk:** the kernels that use the round-to-nearest mode (`elementwise.S`, `depthwise.S`, `output.S`).
  - Estimated speed at 360 MHz with 200 MHz PSRAM: 0.78–0.86× real time.
  - Effort: 2–5 days, plus 1–2 weeks if the rounding kernels need rewriting.
- ESP-SR MultiNet only does commands, which is useless here. No Whisper, Vosk, Moonshine or sherpa-onnx port to the P4 was found.
- The P4 has no Wi-Fi or BLE, which is irrelevant here.
