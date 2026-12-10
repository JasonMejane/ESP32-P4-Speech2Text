# Board checklist, step 3: the microphone and the Model

Firmware: `firmware/`, default build (the Model). The Model comes from the microSD card, and the MS3625 feeds it through I2S. Passed on the board on 2026-11-28 with D0 on G16; I skipped one check (card without the file).

## Wiring (both cables unplugged)

Step 2's button and LED stay. Add:

| MS3625 | Stamp |
|---|---|
| VDD | 3.3V |
| GND | GND |
| SCK | G12 |
| WS | G10 |
| SD | G8 |
| L/R | GND (left slot) |

microSD breakout (ADR 0003, as in Spike B): CLK G23, CMD G21, D0 G16, D1 G18, D2 G17, D3 G20, VCC 3.3V, GND. It uses its own 47 kΩ pull-ups on CMD and D0–D3, with 10 µF + 100 nF at the card.

Card: FAT32, `kroko-en-q24-v1.bin` in its top folder (`scripts/fetch-model.sh`; spec, section 7: 26,651,392 bytes, CRC-32 `bd3ff13c`).

**Never plug both cables.**

## Run

```bash
source ~/esp/esp-idf-v6.1/export.sh && cd firmware && idf.py -p /dev/ttyACM0 flash monitor
```

USB-C only. Without the Host, the device ends in Error (red, blinking) once the Model is loaded and the mic is ready; that's expected here. A Press needs the Host, which comes in step 4.

## Check

| Check | Pass | Result |
|---|---|---|
| SD | `ASR SD mounted: slot 1, 4-bit, asked 20000 kHz` | pass: running 20000 kHz, card "SU02G" |
| Model read | `ASR model read from the microSD card`, about 6.5 s | pass: 6.48 s (4.1 MB/s) |
| Model ready | `ASR model ready`, then `Model loaded` under 10 s after boot; `mic ready (start-up discard done)` about 1 s later, then Ready (Error without the Host), not before | pass: `Model loaded` 8.7 s, `mic ready` 9.8 s, then Error |
| Microphone | `MS3625: BCLK G12, WS G10, SD G8, gain x4` | pass |
| `l`, room silent | RMS under −60 dBFS, no `clipping`, clipped count unchanged | pass for this room: −49 dBFS with a 3D printer nearby; 0 clipped at boot |
| `l`, speaking at 30 cm, normal voice | peak about −12 to −3 dBFS, no `clipping`, clipped count unchanged | pass: peaks −13.2 / −14.4 dBFS, no clipping; gain kept ×4 |
| `l`, clap at 10 cm | `clipping` and a growing count are fine; peak near 0 dBFS | pass: 0 dBFS, clipping |
| No card (reboot without it) | `ASR no microSD card`, `the Model failed: Error until reboot`; red blinking | pass (log); LED unpowered on USB-C alone: red blinking checked in step 4 |
| Card without the file | `the microSD card has no file of 26651392 bytes`; Error | skipped (user decision) |

One case isn't checked on the board: a microphone that isn't ready 5 s after `Model loaded` logs `the microphone never became ready: Error until reboot` and stays in Error until reboot. Wiring can't provoke it (the ESP32 drives the I2S clocks), so it's covered by the host tests instead.

`l` prints `mic: RMS … dBFS (last 50 ms), peak … dBFS (held 1 s)[, clipping], N samples clipped since boot`. `clipping` means a clip in the last 1 s; N counts since boot, so compare two reads. Until `mic ready` (the Model loading, then the 1 s start-up discard), it prints `mic: not ready (no level yet)`.

To tune the gain, change `MIC_GAIN` in `firmware/components/microphone/include/mic_samples.hpp` and nowhere else (1–256, ×4 = +12 dB); the host tests follow it. Lower it if speech peaks near 0 dBFS or clips; raise it if peaks stay under −20 dBFS. If the level is stuck at RMS −120 dBFS, peak −180 dBFS (no signal), check the wiring and L/R. Stay at 16 kHz: 32 kHz (BCLK 2.048 MHz) was noisier on this board. For deeper diagnosis, see `debug/mic-diagnostics/`.
