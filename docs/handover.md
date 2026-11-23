# Handover (2026-11-22)

Where the work stands, for picking it up in a fresh session.

## Working rules

- Commit on `main`. The user pushes this repo; never push it.
- The fork `third_party/esp32-pie-asr` (JasonMejane/esp32-pie-asr, branch `m5stamp`) is **public**: nothing about this project goes in it (no project name, docs or ADRs). Its `upstream` remote (BoumedineBillal) is push-disabled.
- Commits use the GitHub noreply address, never the personal email.
- Act as the captain: ask the user only for critical decisions.

## Hardware

- M5Stamp P4, ESP32-P4 **v1.3**. Built with ESP-IDF v6.1 (`~/esp/esp-idf-v6.1`, alias `get_idf6`).
- v1 settings: `REV_LESS_V3`, 360 MHz CPU, PSRAM at 200 MHz.
- **microSD (SDMMC slot 1, GPIO matrix):** CLK G23, CMD G21, D0 G22, D1 G18, D2 G17, D3 G20, DET G19.
  - 47 kΩ pull-ups on CMD and D0–D3.
  - Settings: CLK drive strength 0, internal pull-ups, CMD12 "unstick" before mounting.
  - Runs at 4-bit **20 MHz**, the most the SU02G card accepts.
  - See ADR 0003 and `docs/spikes/spike-b-results.md`.
- **USB keyboard to the PC (Host):** a USB-A cable soldered to D+ **G27**, D− **G26**, GND. VBUS → 1N5817 → **5VIN** pad. No CC resistors are needed: the Host end is USB-A.
- The board's own USB-C (USB-Serial-JTAG, `303a:1001`, `/dev/ttyACM0`) is for power, the console and flashing.
- Free GPIOs for the button, LED and mic: G2–G8, G10, G12–G16, G39 (not assigned yet).
- The sparks seen earlier are gone; their cause was never found. The DET level changes are also unexplained.

## Status

- **Spike A** (chip and kernels): passed.
- **Spike B** (SD card and golden clips): conditional pass at SD 20 MHz; ADR 0002 accepted.
- **Golden clips rerun** on the cleaned-up fork (`firmwares/golden_clips`):
  - 8/8 match.
  - 4-bit SD at 20 MHz on the first setting tried.
  - Model read in 6.5 s (4.1 MB/s); ready 7.9 s after boot.
  - 938 ms mean and 971 ms max per 1280 ms chunk (0.73× real time).
- **Step 1, USB HID keyboard:** all six typing checks **pass on the board** (text identical, CapsLock, 10 ms per character, unplug and replug). Results in the checklist.
  - Power from the keyboard cable also passes: 1N5817 to **5VIN**, 4.72 V on 5VIN and 3.36 V on 3.3V (idle). **Step 1 is done.**
  - Never plug both cables: whether 5VIN is tied to the USB-C VBUS is unchecked. Flash and log over USB-C with the USB-A cable unplugged.
- **Dictation logic** (`firmware/components/dictation`): the button, the state machine and the LED colours are done and host-tested. There are no GPIO or LED drivers yet.

## Next steps

1. ~~D+/D− soldering and typing test~~: done.
2. ~~Power from the keyboard cable~~: done. Re-measure 5VIN while the ASR runs (≥ 3.7 V).
3. **Then:**
   - Assign the button, LED and mic pins.
   - Write the GPIO and LED drivers and wire up the dictation state machine.
   - Plug in the ASR service via `asr::Config.sd`/`sd_n`/`microphone`.

## Decisions the user still has to confirm

- An empty Press types no Trailing Space.
- If the Host disappears during a Press, the Press is aborted and the device goes to Error.

## Commands

```sh
get_idf6                                   # or: source ~/esp/esp-idf-v6.1/export.sh
cd firmware && idf.py build && idf.py -p /dev/ttyACM0 flash
cd third_party/esp32-pie-asr/firmwares/golden_clips && idf.py build flash   # output lines start with "GOLDEN"
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host   # 7 suites, ASan/UBSan
```

- Typing test without a TTY: a script that sends `t` on `/dev/ttyACM0` with pyserial and prints the log; the user runs it with `!` and clicks into an editor.
- `idf.py monitor` needs a TTY. Without one, read the port with pyserial from the IDF Python environment, after running `export.sh`.
- To reset the board from that script: `rts=True`, then `False`.

## Key files

- `docs/spec-v0.md`: the spec.
- ADRs:
  - `docs/adr/0001`: USB HID keyboard, no Host app.
  - `docs/adr/0002`: port pie-asr to the P4 v1 on the M5Stamp.
  - `docs/adr/0003`: SD card on SDMMC slot 1 through the GPIO matrix.
- `docs/checklists/step-1-hid-keyboard.md`: wiring, run steps and checks.
- Keyboard component (`firmware/components/keyboard`):
  - CMS layout table: `ca(multix)`, the same as Windows KBDCAN. `^`, `` ` `` and `~` are skipped.
  - UTF-8 decoding.
  - `TextTyper`, with a 5 ms report delay. It needs `CONFIG_FREERTOS_HZ=1000`.
- `firmware/main/usb_keyboard.cpp`: esp_tinyusb 3.0.1, full-speed port 0, boot keyboard.
- `tests/host`: Unity tests, including a libxkbcommon oracle for the layout table. Line coverage is 100%.


## Nest steps

Here's where things stand. Nothing needs the hardware yet.

Done:
- Step 1 is finished: typing, CapsLock, unplug and replug all passed, and the board runs on the keyboard cable alone (4.72 V on 5VIN, 3.36 V on 3.3V). Committed as 7b750b9, not pushed.
- Step 2 firmware is written and builds with your pins:
  - WS2812 LED on G1, driven with Espressif's led_strip component.
  - Button on G0, with the internal pull-up and 20 ms debounce.
  - The state machine runs with a stand-in for the speech model: it "loads" in 3 s, and each Press types press N. A Press shorter than 1 s types nothing, and f on the console fakes a model failure.
  - G0 and G1 are free to use: the 32 kHz clock comes from the internal oscillator.
- A small change to the fork: a counter, asr::streams_done(), so our side knows reliably when the model has finished a Press, even a very short one. It's generic and mentions nothing about this project, and it isn't committed yet.

A problem I found and am fixing: the USB keyboard task would run on core 1 next to the model's high-priority worker. It would get starved during recognition, and typing would stall or wrongly decide the Host is gone. I'm moving it to core 0.

What I'm writing now (steps 3 and 4), test-first:
1. Word feed: decides which final Transcript words to type and adds a space between them, except before punctuation and inside words the model split. It stops typing after an aborted Press.
2. Recogniser watch: turns the speech model's state into the events the state machine needs: model loaded, model failed, Press finished. It has a safety timeout in case Finishing gets stuck.
3. I2S microphone driver for the MS3625 on G12/G10/G8: 16 kHz mono, 24-bit samples scaled to 16 bits with about +12 dB of gain, which can be tuned later.
4. Wiring the real speech model into the firmware:
   - It reads the model from the SD card.
   - It uses the same memory and cache settings as the golden clips firmware.
   - A build option keeps the step 2 stand-in, so you can check the button and LED without an SD card.
   - A console command prints the microphone level, to tune the gain.
5. Checklists for steps 2–4, so each one is ready to run once you've soldered the clean board.

I'll keep going and report when it's all built and tested.