# Board checklist, step 3: the microphone and the Model

Firmware: `firmware/`, default build (the Model). The Model comes from the microSD card; the MS3625 feeds it through I2S. Status: **built (ESP-IDF v6.1), not yet run on the board.**

## Wiring (both cables unplugged)

Step 2's button and LED stay. Add:

| MS3625 | Stamp |
|---|---|
| VDD | 3.3V |
| GND | GND |
| SCK | **G12** |
| WS | **G10** |
| SD | **G8** |
| L/R | GND (left slot) |

microSD breakout (ADR 0003, as Spike B): CLK G23, CMD G21, D0 G22, D1 G18, D2 G17, D3 G20, VCC 3.3V, GND. Its 47 kΩ pull-ups on CMD and D0–D3; 10 µF + 100 nF at the card.

Card: FAT32, `kroko-en-q24-v1.bin` in its top folder (`scripts/fetch-model.sh`; spec, section 7: 26,651,392 bytes, CRC-32 `bd3ff13c`).

**Never plug both cables.**

## Run

```bash
get_idf6 && cd firmware && idf.py -p /dev/ttyACM0 flash monitor
```

USB-C only. Without the Host the device ends in Error (red, blinking) once the Model is loaded: expected here. A Press needs the Host: step 4.

## Check

| Check | Pass | Result |
|---|---|---|
| SD | `ASR SD mounted: slot 1, 4-bit, asked 20000 kHz` | |
| Model read | `ASR model read from the microSD card`, about 6.5 s | |
| Model ready | `ASR model ready`, then `Model loaded` under 10 s after boot | |
| Microphone | `MS3625: BCLK G12, WS G10, SD G8, gain x4` | |
| `l`, room silent | RMS under −60 dBFS, no `clipping`, clipped count unchanged | |
| `l`, speaking at 30 cm, normal voice | peak about −12 to −3 dBFS, no `clipping`, clipped count unchanged | |
| `l`, clap at 10 cm | `clipping` and a growing count are fine; peak near 0 dBFS | |
| No card (reboot without it) | `ASR no microSD card`, `the Model failed: Error until reboot`; red blinking | |
| Card without the file | `the microSD card has no file of 26651392 bytes`; Error | |

`l` prints `mic: RMS … dBFS (last 50 ms), peak … dBFS (held 1 s)[, clipping], N samples clipped since boot`: `clipping` = a clip in the last 1 s; N counts since boot, so compare two reads. Before the mic runs (ASR not Idle/Listening/Finishing) it prints `mic: no level yet (the microphone runs only once the Model is loaded)`.

Tune the gain: `MIC_GAIN` in `firmware/components/microphone/include/mic_samples.hpp` only (1–256, ×4 = +12 dB); the host tests follow it. Speech peaks near 0 dBFS or clipping while speaking: lower it. Peaks under −20 dBFS: raise it. A level stuck at RMS −120 dBFS, peak −180 dBFS (no signal): check the wiring and L/R; also whether BCLK (1.024 MHz) is below the MS3625's minimum SCK (check the datasheet). If so, sample at 32 or 48 kHz and decimate to 16 kHz.
