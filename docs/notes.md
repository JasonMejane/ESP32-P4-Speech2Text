# Project notes

Facts, decisions and open items that aren't in the [spec](spec-v0.md). Last updated 2026-11-28.

French support is outside v0 and paused; see [handoff-fr.md](handoff-fr.md).

## Hardware (my board)

- M5Stamp P4, ESP32-P4 v1.3: `REV_LESS_V3`, 360 MHz CPU, PSRAM 200 MHz.
- 5VIN: 4.72 V idle on the keyboard cable; ≥ 3.7 V while recognising (step 4). 1.42 V on the board's USB-C alone: 5VIN is not tied to USB-C VBUS.
- G22 is dead on this board, so microSD D0 moved to G16.
- The WS2812 logic-level margin is fine on this Host (5VIN 4.72 V): colours steady through the step 2 checks.
- Microphone ([debug/mic-diagnostics](../debug/mic-diagnostics/)): sub-Hz drift and a start-up burst, fixed by a 60 Hz DC blocker and a 1 s start-up discard (`MicPipeline`). Levels at ×4: silence ≈ −50 dBFS (3D printer nearby), speech peaks ≈ −13 dBFS. I2S mono 32-bit read verified. I tried 32 kHz I2S; it was noisier, so it stays at 16 kHz.
- Golden clips (Spike B): 8/8, 942 ms mean / 971 ms max per 1280 ms chunk.

## Design decisions

- Finishing stuck 10 s (`RecogniserWatch::FINISHING_TIMEOUT_MS`) → Error until reboot.
- Mic not ready 5 s after Model loaded (`RecogniserWatch::MIC_READY_TIMEOUT_MS`) → Error until reboot; Booting held until the mic is ready; 1 s start-up discard + 60 Hz DC blocker.
- Mic gain ×4 (≈ +12 dB) at compile time in our driver (`MIC_GAIN`, `mic_samples.hpp`); the fork's gain stays unity.
- An empty Press types no Trailing Space.
- Host lost, or a typing failure, during a Press → abort + Error, back to Ready once the Host is there and the recogniser idle.
- The LED is tested with the USB-A cable only (5VIN power, no console).
- LED brightness: FULL 48, DIM 6, FAINT 2, AMBER_GREEN 20 (`led_pattern.cpp`).
- One-line enum dispatch switches (-Wswitch) are exempt from the complexity limit: `name_state`, `DictationController::handle_event`, `DictationController::run_action`.

## Open review items

- The chunk real-time factor with core 0 loaded was never measured exactly, but the lag stayed stable over 60 s of speech (step 4).
- The dictation loop blocks while typing a burst of words (`WordFeed::type_words_from`); optional per-poll word cap.
- `WordFeed` ignores the transcript's dropped words (safe under the 120 s cap).
- The stand-in build still links the ASR components; `StandInRecogniser` ignores a typing failure of `press N`.
- Never plug both cables (untested).

## Commands

```sh
source ~/esp/esp-idf-v6.1/export.sh
cd firmware && idf.py build && idf.py -p /dev/ttyACM0 flash monitor
cd firmware && idf.py -B build-stand-in -D SDKCONFIG=build-stand-in/sdkconfig \
    -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.stand_in" build      # step 2 stand-in
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host
cd third_party/esp32-pie-asr/firmwares/golden_clips && idf.py build flash   # lines start with "GOLDEN"
```

- `idf.py monitor` needs a TTY. Without one, read the port with pyserial from the IDF Python env (reset: `rts=True` then `False`).
- Console on the board's USB-C: `l` prints the mic level, `f` fakes a Model failure.
