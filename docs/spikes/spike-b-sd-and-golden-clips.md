# Spike B: SD card, Model load time, and the golden clips on the M5Stamp P4

Goal: check that the full Model loads from our SD wiring, that it reproduces esp32-pie-asr's reference outputs bit for bit, and that it runs in real time on our chip. Second go/no-go input for [ADR 0002](../adr/0002-port-pie-asr-to-p4-v1-on-m5stamp.md). Also validates [ADR 0003](../adr/0003-sd-on-sdmmc-slot1-gpio-matrix.md).

Prerequisite: [Spike A](spike-a-chip-and-kernels.md) passed. Reuse its scratch clone (`~/spikes/esp32-pie-asr` at `68fcf81`) and its `sdkconfig.v1`.

## Facts from reading upstream (commit `68fcf81`)

- **Reference numbers.** `benchmarks/timing/stream_check.txt` was measured on the Function-EV board: chip v3 at 400 MHz, PSRAM at 250 MHz, with the screen running. All 8 clips matched. It took 895.8 ms per 1.28 s chunk: features 14.0, encoder 742.2, search 138.1 ms. PSRAM free ≈ 700 KB, internal RAM free ≈ 73 KB.
- **Expected outputs.** `pieasr/tests/data/golden.json` holds them for the 8 clips. Per clip it gives the encoder CRC (`crc`) and the text from greedy and from 4-wide beam search (`beam4`). The firmware uses beam 4. The WAVs are in `pieasr/tests/data/` (16 kHz mono int16, about 1.8 MB in total).
- **Upstream's stream check doesn't fit our board.** `firmwares/live_transcriber/debug/tests/stream_check.py` talks over a vendor USB link on the **HS port**, plus the LCD. The Stamp has neither wired up.
- **Feed API.** `components/asr_service` can be driven without a mic: `asr::configure()` → `asr::run()` (never returns) → `asr::feed_begin()` / `feed()` / `feed_end()`. `asr::stats()` and `asr::recent_chunks()` give the timings.
- **Board assumptions to patch:**
  - `components/p4sdcard/src/card.cpp` hard-codes `host.slot = SDMMC_HOST_SLOT_0`. Its `Config` defaults to slot 0 pins 39–44, powered from on-chip LDO channel 4.
  - `model_loader.cpp` calls `sd.open()` with that default `Config`.
  - `audio_ring.cpp` `audio_open()` opens `p4mic`, the EV board's ES8311 codec over I2C. That will fail on the Stamp.
- **The Model file.** `kroko-en-q24-v1.bin`, 26,651,392 bytes, CRC-32 `bd3ff13c`, SHA-256 `52673e74be9b44948640c6652ce8fd5b2b1b1faa4a66f3f8e43105405a38ce9f`. Hugging Face `BoumedineBillal/esp32-pie-asr-kroko-en`, revision `d97c28a8`. It must be in the card's top folder.

## 1. Hardware

**microSD breakout:** use a **passive** 3.3 V one, with no level shifter and no regulator (e.g. Adafruit 4682, SparkFun BOB-00544). The common 5 V "SPI microSD module" (with a 74LVC125 buffer) **won't work**: its buffers are one-way, and in SD-bus mode the CMD and D0–D3 lines carry data both ways.

Proposed pins, from the free set G2–G8, G10, G12–G23, G39. Check them against the Stamp pad map before soldering:

| SD signal | Stamp pad | Pull-up |
|---|---|---|
| CLK | G12 | none |
| CMD | G13 | 10 kΩ to 3.3 V |
| D0 | G14 | 10 kΩ to 3.3 V |
| D1 | G15 | 10 kΩ to 3.3 V |
| D2 | G16 | 10 kΩ to 3.3 V |
| D3 | G17 | 10 kΩ to 3.3 V |
| VDD | 3.3V | 10 µF + 100 nF at the card |
| GND | GND | |

Skip any pull-up the breakout already has. Keep the wires under 10 cm and of similar length. If 40 MHz reads fail, drop to 20 MHz.

That leaves G18–G23 and G2–G8 for the mic (I2S), button and LED later.

## 2. The card

Format it FAT32. Get the Model either way:
- Run upstream's `models/download.py --card <mount point>` (read the script first).
- Or download `kroko-en-q24-v1.bin` from the Hugging Face repo at revision `d97c28a8`, then check it: `sha256sum kroko-en-q24-v1.bin` must print the SHA-256 above.

Copy the file to the card's top folder.

## 3. Patch the clone (spike branch, not our fork yet)

```bash
cd ~/spikes/esp32-pie-asr && git switch -c spike-b-m5stamp
```

1. **`p4sdcard`:**
   - Add `int slot = 0;` to `Config` and use `host.slot = c.slot`.
   - In `model_loader.cpp`, open with `slot = 1`, `ldo_channel = -1` (the card runs from the Stamp's 3.3 V) and the pins above.
   - The pin fields are only applied under `CONFIG_SOC_SDMMC_USE_GPIO_MATRIX`. Check that the P4 defines it; if not, set `slot.clk`/`cmd`/`d0..d3` for slot 1 anyway.
2. **`audio_ring.cpp`:** make `audio_open()` return `true` without opening `p4mic`. Clips enter through `feed()`, which pushes straight into the ring. This is a spike-only stub.
3. **New app `~/spikes/esp32-pie-asr/firmwares/spike_b/`** (based on `live_transcriber`, without UI, LCD or debug link):
   - Embed the 8 WAVs with `EMBED_FILES`; 1.8 MB fits in flash.
   - In `app_main`: `asr::configure()` with the Model file, size and CRC above, plus `beam = 4`. Start `asr::run()` on its own task.
   - Wait for `IDLE`, then print the load time and `asr::stats()` memory.
   - For each clip: `feed_begin()`, `feed()` in 16000-sample (1 s) blocks, `feed_end()`. Then print the transcript text, the encoder CRC and the per-chunk timings.
   - Print everything on the USB-Serial-JTAG console (`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y`).
   - To verify while coding: where upstream computes the encoder CRC that `stream_check` reports. Look in `components/debug/pclink/asr_commands.cpp` and `audio_feed.cpp`, and copy that logic.
4. **Build:** v3 chip: `sdkconfig.defaults` only. v1 chip: `SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.v1"` from Spike A. Then check the effective `sdkconfig` exactly as in Spike A step 4.

## 4. Run and capture

```bash
get_idf6
idf.py -p /dev/ttyACM0 flash monitor | tee logs/spike_b.txt
```

Compare each clip with `golden.json` → `beam4` text and `crc`.

## Pass criteria

| Check | Pass |
|---|---|
| SD mount | 4-bit at 40 MHz. 20 MHz or 1-bit is a conditional pass; record it. |
| Model load (Booting time) | CRC `bd3ff13c` verified, in **< 10 s** |
| Golden clips | **8/8** with `crc` and `beam4` text equal to `golden.json` |
| Speed | mean **< 1100 ms** per 1.28 s chunk, max < 1280 ms |
| Memory | PSRAM free and internal RAM free reported. Internal RAM free must be > 0 with margin; compare with upstream's 73 KB. |

If anything fails, record the cause before choosing a fallback (ADR 0002):
- CRC or text mismatch → the cause is numerics: rounding kernels or the PIE build. Spike A should have caught this, so investigate why it didn't.
- Speed fails with all outputs correct → the cause is the clock (360 vs 400 MHz) or PSRAM speed (200 vs 250 MHz).
- Load time fails → the cause is SD wiring or speed.

## Record (in `spike-b-results.md`)

- SD bus width and clock achieved, plus the card's make and size.
- Model load time.
- One line per clip: same/DIFF, chunks, ms per chunk (features, encoder, search), CRC, text.
- Mean, median and max chunk time; x real time.
- PSRAM and internal RAM free, before and after.
- Verdict, and the cause if it failed.
- The patches as a diff (`git diff 68fcf81 > spike-b.patch`). They are the starting point for our fork.
