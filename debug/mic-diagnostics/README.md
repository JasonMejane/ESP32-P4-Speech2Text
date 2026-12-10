# Microphone diagnostics

Temporary firmware instrumentation and PC scripts I used on 2026-11-28 to diagnose the MS3625 I2S microphone's level and noise. They're kept out of the firmware; restore them when the microphone needs measuring again.

- `diag.patch`: the firmware changes (raw 24-bit statistics on `l`, a 3 s raw + PCM dump on `r`, an I2S rate override). Touches `firmware/main` only.
- `scripts/`: PC side.

## Restore

From the repo root:

```bash
git apply debug/mic-diagnostics/diag.patch
cd firmware
idf.py -B build-diag16 build                                    # 16 kHz, as shipped
idf.py -B build-diag32 -DMIC_DIAG_SAMPLE_RATE=32000 build       # 32 kHz I2S (BCLK 2.048 MHz)
idf.py -B build-diag16 -p /dev/ttyACM0 flash
```

Use a separate build directory per rate, because the CMake cache keeps `MIC_DIAG_SAMPLE_RATE`. The boot log shows the rate: `MS3625: ..., gain x4, DIAG rate 16000 Hz`.

## Remove

```bash
git apply -R debug/mic-diagnostics/diag.patch
rm -rf firmware/build-diag16 firmware/build-diag32
```

Afterwards, `grep -rn DIAG firmware/main` should print nothing.

## Console keys

**`l`**: the usual level line, then one more, covering the raw samples since the previous `l`:

```
mic raw: n=<samples> mean=<mean> min=<min> max=<max> big=<count |x| > 2^22> words=<last 4 raw 32-bit slots, hex> ac_rms=<dBFS> clipped_delta=<clipped since the previous l>
```

Values are the raw 24-bit samples (slot >> 8), before the DC blocker and the gain. `ac_rms` is the standard deviation against full scale 2^23, so the DC offset is excluded.

**`r`**: captures 3 s of raw slots and the pipeline's PCM into PSRAM (the samples the start-up discard drops are not captured), then prints them, 2 lines per app loop:

```
DUMP started                      (or DUMP busy)
DUMP BEGIN rate=<Hz> n=<samples>
DUMP R <base64>                   raw 32-bit slots, little-endian, 512 bytes per line
DUMP P <base64>                   pipeline PCM, int16 little-endian
DUMP END
```

## Scripts

The serial scripts need pyserial, so run them with the IDF python (`. ~/esp/esp-idf-v6.1/export.sh`, then `python`). The decoder needs numpy (matplotlib is optional) and runs on the system `/usr/bin/python3`. The default port is `/dev/ttyACM0`. Close `idf.py monitor` first.

| Script | Run | Does |
|---|---|---|
| `boot.py` | `python boot.py [port]` | Resets the board, prints 15 s of boot log. |
| `capture.py` | `python capture.py [port]` | Resets, prints 40 s, sends `l` at 30 s and `f` at 34 s. |
| `mic.py` | `python mic.py [port]` | Resets, prints 36 s, sends `l` on a schedule marked `### <s> <label>`: silent 13, 14 s; speech 20, 23 s; clap 29, 33 s. |
| `dump_capture.py` | `python dump_capture.py <label> <delay_s> [--port P] [--out DIR] [--decoder PY]` | No reset. Waits, sends `r`, saves `DIR/dump_<label>.log` (default `./out`), then runs `dump_to_wav.py` into `DIR/<label>/`. |
| `dump_to_wav.py` | `/usr/bin/python3 -I dump_to_wav.py <log> [out_dir]` | Decodes a dump: stats (alignment, low byte, bit histogram, clipping), `raw.wav` (top 16 bits), `pcm.wav`, `plot.png`. Default `./out`. |

## Findings, 2026-11-28

- Sample alignment is correct: the slot's low byte is always `00`, no bit errors.
- The MS3625 has a large sub-Hz drift, up to ±1.4M raw (about −15 dBFS), and a burst of about 1 s at start-up.
- 32 kHz (BCLK 2.048 MHz) was noisier than 16 kHz, so I kept 16 kHz.
- Fix (in `components/microphone`, `MicPipeline`): a 60 Hz DC blocker before the gain, and a 1 s start-up discard (500 ms still left 34 clipped samples at boot).
- After the fix, at gain x4: silence about −45 to −50 dBFS with a 3D printer nearby; speech at 30 cm peaks about −13 dBFS; claps at 10 cm clip.
