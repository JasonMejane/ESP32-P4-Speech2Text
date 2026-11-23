# Board checklist, step 3: the microphone and the Model

Firmware: `firmware/`, default build (the Model). The Model comes from the microSD card; the MS3625 feeds it through I2S. Status: **written, not built yet** (no toolchain on the dev PC).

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

Card: FAT32, `kroko-en-q24-v1.bin` in its top folder (spec, section 7: 26,651,392 bytes, CRC-32 `bd3ff13c`).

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
| `l`, room silent | RMS under −60 dBFS, 0 clipped | |
| `l`, speaking at 30 cm, normal voice | peak about −12 to −3 dBFS, 0 clipped | |
| `l`, clap at 10 cm | clipped > 0 is fine; peak near 0 dBFS | |
| No card (reboot without it) | `ASR no microSD card`, `the Model failed: Error until reboot`; red blinking | |
| Card without the file | `the microSD card has no file of 26651392 bytes`; Error | |

Tune the gain: `MIC_GAIN` in `firmware/components/microphone/include/mic_samples.hpp` (1–256, ×4 = +12 dB), and its host test `the_gain_is_twelve_db`. Speech peaks near 0 dBFS or clipping while speaking: lower it. Peaks under −20 dBFS: raise it. A level stuck at −120 dBFS (no signal): check the wiring and L/R; also whether BCLK (1.024 MHz) is below the MS3625's minimum SCK (check the datasheet). If so, sample at 32 or 48 kHz and decimate to 16 kHz.
