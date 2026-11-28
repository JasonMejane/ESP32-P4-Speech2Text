# Handover (2026-11-28)

For the next agent, on a machine **with ESP-IDF v6.1 and the board**.

## Working rules

- Work on `main`. Commit only when the user asks; the user normally pushes. Commits use the GitHub noreply address, never the personal email.
- The fork `third_party/esp32-pie-asr` (JasonMejane/esp32-pie-asr, branch `m5stamp`) is **public**: nothing about this project goes in it (no project name, docs or ADRs). Its `upstream` remote is push-disabled.
- Hardware steps are done by the user; ask for measurements and results.

## Hardware

- M5Stamp P4, ESP32-P4 **v1.3**: `REV_LESS_V3`, 360 MHz CPU, PSRAM 200 MHz.
- microSD on SDMMC slot 1 (GPIO matrix): CLK G23, CMD G21, D0 G16, D1 G18, D2 G17, D3 G20, DET G19. 4-bit 20 MHz, CLK drive 0, pull-ups, CMD12 unstick (ADR 0003).
- Keyboard: USB-A cable to D+ **G27**, D− **G26**, GND; VBUS → 1N5817 → **5VIN** (4.72 V idle).
- Board USB-C (USB-Serial-JTAG, `/dev/ttyACM0`): console and flashing.
- Button **G0**, WS2812 DIN **G1** (VDD from 5VIN). MS3625 mic: SCK **G12**, WS **G10**, SD **G8**, L/R to GND. Free: G2–G7, G13–G15, G39. G22 dead on this board, do not use.
- **Never plug both cables** (5VIN not tied to USB-C VBUS: 1.42 V on USB-C alone; both plugged untested).

## Done

- Spike A passed; Spike B conditional pass (SD 20 MHz); golden clips 8/8, 938 ms mean / 971 ms max per 1280 ms chunk.
- Step 1 (USB HID keyboard, keyboard-cable power) passed on the board.
- Step 2 (stand-in, button, LED) passed on the board; 5VIN reads 1.42 V on USB-C alone.
- Step 3: SD and Model checks passed on the board; microSD D0 moved to G16 (G22 dead).
- Mic diagnosed on the board (`debug/mic-diagnostics`): sub-Hz drift + start-up burst, fixed by a 60 Hz DC blocker + 1 s start-up discard (`MicPipeline`). Levels at ×4: silence ≈ −50 dBFS (3D printer nearby), speech peaks ≈ −13 dBFS. i2s mono 32-bit read verified; 32 kHz I2S tried, noisier: stays 16 kHz.
- Booting held until the Model is loaded **and** the mic ready; mic-ready timeout (host-tested).
- Steps 3–4: host-tested (15 suites pass with cmake/ctest), both target builds compile; step 3 mic level rows and step 4 not yet run on the board.
- `DictationApp`'s dispatch moved to `dictation::DictationController` (host-tested, 25 cases); log lines unchanged, now through `dictation::Journal`.
- WS2812 logic-level margin closed for this Host (5VIN 4.72 V): colours steady through the step 2 checks. LED brightness halved afterwards (FULL 48, DIM 6, FAINT 2, AMBER_GREEN 20 in `led_pattern.cpp`).

## User decisions

- Finishing stuck 10 s (`RecogniserWatch::FINISHING_TIMEOUT_MS`) → Error until reboot.
- Mic not ready 5 s after Model loaded (`RecogniserWatch::MIC_READY_TIMEOUT_MS`) → Error until reboot; Booting held until the mic is ready; 1 s start-up discard + 60 Hz DC blocker.
- Mic gain ×4 (≈ +12 dB) at compile time in our driver (`MIC_GAIN`, `mic_samples.hpp`); the fork's gain stays unity.
- An empty Press types no Trailing Space.
- Host lost **or a typing failure** during a Press → abort + Error, back to Ready once the Host is there and the recogniser idle.
- The LED is tested with the USB-A cable only (5VIN power, no console).
- One-line enum dispatch switches (-Wswitch) are exempt from the complexity limit: `name_state`, `DictationController::handle_event`, `DictationController::run_action`.

## Commands

```sh
get_idf6                         # or: source ~/esp/esp-idf-v6.1/export.sh
cd firmware && idf.py build && idf.py -p /dev/ttyACM0 flash monitor
cd firmware && idf.py -B build-stand-in -D SDKCONFIG=build-stand-in/sdkconfig \
    -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.stand_in" build      # step 2 stand-in
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host
cd third_party/esp32-pie-asr/firmwares/golden_clips && idf.py build flash   # lines start with "GOLDEN"
```

- `idf.py monitor` needs a TTY; otherwise read the port with pyserial from the IDF Python env (reset: `rts=True` then `False`).

## Key files

- `docs/spec-v0.md` (spec), `docs/adr/0001–0003`, `GLOSSARY.md`, `docs/checklists/step-{1..4}-*.md`.
- `firmware/main`: `app_main.cpp` (wiring), `dictation_app.cpp` (main loop's ESP glue: task, GPIO, console `l` mic level, `f` fake Model failure, LED), `esp_journal.cpp` (`Journal` to ESP_LOG), `asr_recogniser.cpp` (fork glue), `asr_setup.cpp` (SD + mic config), `i2s_microphone.cpp`, `usb_keyboard.cpp` (esp_tinyusb 3.0.1), `Kconfig.projbuild` (stand-in or Model).
- `firmware/components`: `keyboard` (CMS layout, UTF-8, `TextTyper`, needs `CONFIG_FREERTOS_HZ=1000`), `dictation` (`DictationController`: one loop pass, host-tested; `StateMachine`, `Button`, LED pattern, `WordFeed`, `RecogniserWatch`, `StandInRecogniser`), `microphone` (`mic_samples`, `DcBlocker`, `MicPipeline`).
- `tests/host`: Unity suites + a libxkbcommon oracle.
- `debug/`: kept-out diagnostics, each with a README: `mic-diagnostics` (`diag.patch` firmware instrumentation + PC scripts), `convert-samples` (removed code, as patches).

## Next steps

1. **Checklists with the user**, in order, each passing before the next: ~~step 2~~ (passed) → step 3 (SD, Model, mic level, tune `MIC_GAIN`) → step 4 (dictation on keyboard power).
2. **Open review items (not fixed):**
   - Compiled, never run: console input via `usb_serial_jtag_read_bytes` with `printf` routed through the same driver (`usb_serial_jtag_vfs_use_driver`, `app_main.cpp`); TinyUSB task on core 0 (`tinyusb_config_t.task.xCoreID`, `usb_keyboard.cpp`).
   - Chunk real-time factor never measured with core 0 loaded: the main task's half of `pq_par_run` shares core 0 with audio, TinyUSB and the dictation loop. Measure once.
   - The dictation loop blocks while typing a burst of words (`WordFeed::type_words_from`); optional per-poll word cap.
   - `WordFeed` ignores the transcript's dropped words (safe under the 120 s cap).
   - The stand-in build still links the ASR components; `StandInRecogniser` ignores a typing failure of `press N`.
   - Re-measure 5VIN while recognising: must stay ≥ 3.7 V.
   - Never plug both cables.
