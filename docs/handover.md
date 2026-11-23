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
- **USB keyboard to the PC (Host):** a USB-A cable soldered to D+ **G27**, D− **G26**, GND. **VBUS is not connected** until the last part of the step 1 checklist. No CC resistors are needed: the Host end is USB-A.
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
- **Step 1, USB HID keyboard:** code done and host-tested. The firmware is **flashed** on the board, and its console waits for `t`.
  - **In progress:** the user is soldering D+, D− and GND.
- **Dictation logic** (`firmware/components/dictation`): the button, the state machine and the LED colours are done and host-tested. There are no GPIO or LED drivers yet.

## Next steps

1. **After soldering:**
   - Check with the multimeter: no short between G26 and G27, and neither one to GND.
   - Plug in the board's USB-C first, then the USB-A cable.
   - `lsusb` should show `303a:4004` (the prototype keyboard).
2. **Typing test:**
   - Check that the Host layout is Canadian Multilingual `ca(multix)`.
   - Send `t` on the console. The user has 5 s to click into an empty editor.
   - Go through the checks table in `docs/checklists/step-1-hid-keyboard.md`.
3. **Power from the keyboard cable:** the last section of that checklist.
   - The board's USB-C is unplugged.
   - VBUS → diode (stripe toward the Stamp) → 5V pad.
   - Expect 5V ≥ 3.7 V and 3.3V ≈ 3.3 V.
4. **Then:**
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
