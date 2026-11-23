# Spike B: SD card, Model load time, and the golden clips on the M5Stamp P4

Goal: check that the full Model loads from our SD wiring, that it reproduces esp32-pie-asr's reference outputs bit for bit, and that it runs in real time on our chip. Second go/no-go input for [ADR 0002](../adr/0002-port-pie-asr-to-p4-v1-on-m5stamp.md). Also validates [ADR 0003](../adr/0003-sd-on-sdmmc-slot1-gpio-matrix.md).

Prerequisite: [Spike A](spike-a-chip-and-kernels.md) passed ([results](spike-a-results.md): chip v1.3, so the v1 build applies). Reuse its scratch clone, `~/spikes/esp32-pie-asr`.

**Status (2026-11-22):** done. [Results](spike-b-results.md): conditional pass (SD at 20 MHz, the card's limit).

## The scratch clone

`~/spikes/esp32-pie-asr` is a plain clone of upstream (`BoumedineBillal/esp32-pie-asr`), **not our fork**. Pushing from it is turned off:

```bash
git remote set-url --push origin DISABLED-not-our-repo
```

Commits stay local. The patches come into this repo as `spike-b.patch` (see Record). Our own fork comes after the ADR 0002 decision.

Local branch `spike-b-m5stamp`, on top of `68fcf81`:

| Commit | Content |
|---|---|
| `a6f0ea8` | Spike A's `pieasr/tests/target/sdkconfig.v1` |
| `761b140` | Spike B: the step 3 patches and `firmwares/spike_b/` |
| `5dcb3b7` | New SD pins (G17–G23), DET log line, CLK drive 0, CMD12 before mounting, fallback on a failed read, 2026-11-22 |

The clone has no global git identity on this machine, so its local `user.name` and `user.email` were copied from this repo.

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
| CLK | G23 | none |
| CMD | G21 | 47 kΩ, on the breakout |
| D0 | G22 | 47 kΩ, on the breakout |
| D1 | G18 | 47 kΩ, on the breakout |
| D2 | G17 | 47 kΩ, on the breakout |
| D3 | G20 | 47 kΩ, on the breakout |
| DET | G19 | none |
| VDD | 3.3V | 10 µF + 100 nF at the card |
| GND | GND | |

DET is the breakout's card-detect switch. The firmware turns on the internal pull-up, logs the level, and never uses it to allow or block the mount: its polarity depends on the breakout, and IDF's own card detect is active low. The spike runs the same with DET unconnected.

Before powering on, check with a multimeter: no short between 3.3V and GND, and each signal has continuity to the right pad.

The breakout has 47 kΩ pull-ups on CMD and D0–D3, so no external ones are added. The SD specification allows 10–100 kΩ, and the firmware also turns on the chip's internal pull-ups in parallel. If the card isn't detected or 4-bit fails, adding 10 kΩ on those lines is one thing to try. Keep the wires under 10 cm and of similar length. If 40 MHz reads fail, drop to 20 MHz.

That leaves G2–G8, G10, G12–G16 and G39 for the mic (I2S), button and LED later.

## 2. The card (prepared by hand, 2026-11-22; the firmware checks the CRC)

Format it FAT32. Get the Model either way:
- Run upstream's `models/download.py --card <mount point>` (read the script first).
- Or download `kroko-en-q24-v1.bin` from the Hugging Face repo at revision `d97c28a8`, then check it: `sha256sum kroko-en-q24-v1.bin` must print the SHA-256 above.

Copy the file to the card's top folder.

## 3. Patch the clone (done: `761b140`, then `5dcb3b7`)

This section records what was done, including where it differs from the original plan.

1. **`p4sdcard`:**
   - `Config` gets `int slot = 0;`, and `card.cpp` uses `host.slot = c.slot`.
   - The P4 defines `CONFIG_SOC_SDMMC_USE_GPIO_MATRIX` (`=y` in the effective sdkconfig), so the pin fields are applied. `card.cpp` now stops with an `#error` on a target without it, rather than silently skipping the pins.
   - The internal pull-ups are turned on (`SDMMC_SLOT_FLAG_INTERNAL_PULLUP`). They add to the breakout's 47 kΩ ones and don't replace them.
2. **`model_loader.cpp`:** opens slot 1 with `ldo_channel = -1` and the pins of step 1. It logs DET (`ASR SD DET (G19) reads N`) before mounting; `asr_service` gets `esp_driver_gpio` in its `PRIV_REQUIRES` for that. CLK uses drive strength 0 and a CMD12 is sent before each mount (why: [results](spike-b-results.md), section 5). If a mount **or the Model read** fails, it tries the next setting: **4-bit 40 MHz → 4-bit 20 MHz → 4-bit 10 MHz → 1-bit 20 MHz**. It logs the setting that mounted, the clock actually reached, and the card's name and size:
   ```
   ASR SD mounted: slot 1, 4-bit, asked 40000 kHz, running 40000 kHz, CLK drive 0; card "XXXXX", NNN bytes
   ```
3. **`audio_ring.cpp`:** `audio_open()` returns `true` without opening `p4mic`. This is a spike-only stub.
4. **App `firmwares/spike_b/`:**
   - It embeds the 8 WAVs (`EMBED_FILES`). `main/golden.inc` holds each clip's `crc` and `beam4`, generated from `golden.json`, so the **board does the comparison itself** and prints `same`/`DIFF`.
   - **Change from the plan:** the plan started `asr::run()` on its own task. Instead, `asr::run()` runs on the main task, which has a 32 KB stack, as in `live_transcriber`. The clips go in through the service's `Hooks` (`next_command` / `command`), one clip per command. This means `feed()` runs on the ASR main task, the same way upstream's PC link drives `stream_check`. The timings are comparable with the reference, and there is no second 32 KB stack in internal RAM.
   - Per clip: `feed_begin()`, `feed()` in 16000-sample blocks, `feed_end()`. The encoder CRC is `asr::session_crc()`, the same value `pclink/audio_feed.cpp` reports. The text is the transcript's words, joined the way that file joins them.
   - **No phrase bias:** `phrases_file = nullptr` and `default_phrases = ""`. The firmware neither reads nor writes a phrase file on the card. The assumption is that `golden.json` (the engine's host build) was produced without phrases.
   - **App partition:** the image is about 2.2 MB, which doesn't fit the stock 1.5 MB partition. `partitions.csv` gives the app 6 MB.
   - `sdkconfig.defaults` is `live_transcriber`'s, plus `CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y` and the custom partition table. `sdkconfig.v1` is a copy of Spike A's.
5. **Build:**
   ```bash
   get_idf6
   cd ~/spikes/esp32-pie-asr/firmwares/spike_b
   rm -f sdkconfig
   idf.py -D IDF_TARGET=esp32p4 -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.v1" build
   grep -E "REV_LESS_V3|SPIRAM_SPEED_|CPU_FREQ_MHZ=|L2_CACHE_(256KB|LINE_128B)|CONSOLE_USB_SERIAL_JTAG=|SOC_SDMMC_USE_GPIO_MATRIX" sdkconfig
   ```
   Checked on 2026-11-22, after the pin change: `REV_LESS_V3=y`, `SPIRAM_SPEED_200M=y`, `CPU_FREQ_MHZ=360`, both L2 options `=y`, `CONSOLE_USB_SERIAL_JTAG=y`, `SOC_SDMMC_USE_GPIO_MATRIX=y`. The disassembly of `libasr_service.a` shows the new pins. All 8 entries of `golden.inc` match `golden.json`. The image is `0x2314e0` bytes, which leaves 63 % of the app partition free.

## 4. Run and capture

```bash
get_idf6
cd ~/spikes/esp32-pie-asr/firmwares/spike_b && mkdir -p logs
idf.py -p /dev/ttyACM0 flash monitor | tee logs/spike_b.txt   # wait for "SPIKE done", then Ctrl+]
grep -a "SPIKE\|ASR" logs/spike_b.txt | tr -d '\r'
```

From a shell without a terminal (e.g. when Claude runs it), give the monitor one with `script`:

```bash
timeout 300 script -qefc "idf.py -p /dev/ttyACM0 flash monitor" logs/spike_b.txt
```

What the log shows:
- `ASR SD DET (G19) reads N`: the card-detect level. For information only.
- `ASR SD mounted: ...`: the bus width and clock reached, and the card.
- `ASR model read from the microSD card (...): N bytes in T ms`: the load time. The CRC was checked, otherwise this line doesn't appear. `ASR model ready: init ... ms` follows it.
- `SPIKE ready N ms after boot` and `SPIKE mem before the clips: ...`.
- One `SPIKE same|DIFF <clip>: ...` line per clip, with its CRC and golden CRC, the text, and `SPIKE   chunk` lines. A `DIFF` on the text also prints the golden `beam4`.
- `SPIKE chunks: ... mean / median / max ... x real time`, `SPIKE mem after the clips`, `SPIKE golden n/8; speed pass|FAIL`, then `SPIKE done`.
- If there's no card or no model: `ASR SD open failed at ...` for each setting tried, then `SPIKE FAIL: waiting for the model: <reason>`.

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
- The DET level with the card in, as logged.
- The patches as a diff: `git -C ~/spikes/esp32-pie-asr diff 68fcf81 spike-b-m5stamp > docs/spikes/spike-b.patch`. Generated on 2026-11-22; regenerate it if the clone changes. They include Spike A's `sdkconfig.v1`, and they are the starting point for our fork.
