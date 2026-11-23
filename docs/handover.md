# Handover (2026-11-23)

For the next agent, on a machine **with ESP-IDF v6.1 and the board**.

## Working rules

- Work on `main`. Commit only when the user asks; the user normally pushes. Commits use the GitHub noreply address, never the personal email.
- The fork `third_party/esp32-pie-asr` (JasonMejane/esp32-pie-asr, branch `m5stamp`) is **public**: nothing about this project goes in it (no project name, docs or ADRs). Its `upstream` remote is push-disabled.
- Hardware steps are done by the user; ask for measurements and results.

## Hardware

- M5Stamp P4, ESP32-P4 **v1.3**: `REV_LESS_V3`, 360 MHz CPU, PSRAM 200 MHz.
- microSD on SDMMC slot 1 (GPIO matrix): CLK G23, CMD G21, D0 G22, D1 G18, D2 G17, D3 G20, DET G19. 4-bit 20 MHz, CLK drive 0, pull-ups, CMD12 unstick (ADR 0003).
- Keyboard: USB-A cable to D+ **G27**, D− **G26**, GND; VBUS → 1N5817 → **5VIN** (4.72 V idle).
- Board USB-C (USB-Serial-JTAG, `/dev/ttyACM0`): console and flashing.
- Button **G0**, WS2812 DIN **G1** (VDD from 5VIN). MS3625 mic: SCK **G12**, WS **G10**, SD **G8**, L/R to GND. Free: G2–G7, G13–G16, G39.
- **Never plug both cables** (5VIN vs USB-C VBUS untested).

## Done

- Spike A passed; Spike B conditional pass (SD 20 MHz); golden clips 8/8, 938 ms mean / 971 ms max per 1280 ms chunk.
- Step 1 (USB HID keyboard, keyboard-cable power) passed on the board.
- Steps 2–4: written and host-tested, **never compiled** for the target.

## User decisions

- Finishing stuck 10 s (`RecogniserWatch::FINISHING_TIMEOUT_MS`) → Error until reboot.
- Mic gain ×4 (≈ +12 dB) at compile time in our driver (`MIC_GAIN`, `mic_samples.hpp`); the fork's gain stays unity.
- An empty Press types no Trailing Space.
- Host lost **or a typing failure** during a Press → abort + Error, back to Ready once the Host is there and the recogniser idle.
- The LED is tested with the USB-A cable only (5VIN power, no console).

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
- `firmware/main`: `app_main.cpp` (wiring), `dictation_app.cpp` (main loop; console `l` mic level, `f` fake Model failure), `asr_recogniser.cpp` (fork glue), `asr_setup.cpp` (SD + mic config), `i2s_microphone.cpp`, `usb_keyboard.cpp` (esp_tinyusb 3.0.1), `Kconfig.projbuild` (stand-in or Model).
- `firmware/components`: `keyboard` (CMS layout, UTF-8, `TextTyper`, needs `CONFIG_FREERTOS_HZ=1000`), `dictation` (`StateMachine`, `Button`, LED pattern, `WordFeed`, `RecogniserWatch`, `StandInRecogniser`), `microphone` (`mic_samples`, `mic_level`).
- `tests/host`: Unity suites + a libxkbcommon oracle.

## Next steps

1. **Toolchain and first build.**
   - Check ESP-IDF v6.1 and cmake are installed (`idf.py --version`).
   - Delete `firmware/sdkconfig` if present (defaults changed).
   - Run the host tests with cmake (the `tests/host/CMakeLists.txt` has never been run with cmake; so far a g++ script was used). All suites must pass.
   - `idf.py build` for the real build and for the stand-in build (`sdkconfig.stand_in`). Expect `firmware/dependencies.lock` to change.
2. **Fix first-build issues.** APIs written from memory, unverified against v6.1 / esp_tinyusb 3.0.1:
   - `usb_keyboard.cpp`: `tinyusb_config_t.task.xCoreID` (TinyUSB task to core 0).
   - `i2s_microphone.cpp`: i2s_std mono 32-bit RX frame layout (one slot per frame?), `on_recv_q_ovf` callback signature.
   - `dictation_app.cpp`: `usb_serial_jtag_read_bytes` alongside the fork's `printf` on the same port (driver install).
3. **Checklists with the user**, in order, each passing before the next: step 2 (stand-in, button, LED via USB-A) → step 3 (SD, Model, mic level, tune `MIC_GAIN`) → step 4 (dictation on keyboard power).
4. **Open review items (not fixed):**
   - Chunk real-time factor never measured with core 0 loaded: the main task's half of `pq_par_run` shares core 0 with audio, TinyUSB and the dictation loop. Measure once.
   - MS3625 minimum SCK vs our 1.024 MHz BCLK (`i2s_microphone.cpp`); if too low, 32/48 kHz + decimate.
   - The dictation loop blocks while typing a burst of words (`WordFeed::type_words_from`); optional per-poll word cap.
   - `WordFeed` ignores the transcript's dropped words (safe under the 120 s cap); `AsrTranscript::MAX_WORD_BYTES` 256 can split a UTF-8 character (`asr_recogniser.cpp`).
   - `microphone::LevelMeter` duplicates `asr::level()` / `stats().clipped`: propose removing it (needs user approval).
   - `DictationApp` untested (`handle_event`, `run_action`) and borderline SRP.
   - Cyclomatic complexity ≥ 4: `state_name`, `DictationApp::handle_event`, `DictationApp::run_action` (enum switches).
   - Noun function names: `state_name`, `now_ms` (`dictation_app.cpp`), `std_config` (`i2s_microphone.cpp`), `card_config`, `card_configs` (`asr_setup.cpp`).
   - The stand-in build still links the ASR components; `StandInRecogniser` ignores a typing failure of `press N`.
   - Test `the_gain_is_twelve_db` (`tests/host/test_mic_samples.cpp`) pins a tunable constant.
   - WS2812 logic-level margin (DIN 3.3 V vs 0.7 × 4.72 V): see the step 2 checklist.
   - Re-measure 5VIN while recognising: must stay ≥ 3.7 V.
   - Never plug both cables.
