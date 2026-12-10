# Spike B results: SD card, Model load, golden clips

Procedure: [spike-b-sd-and-golden-clips.md](spike-b-sd-and-golden-clips.md). Go/no-go input for [ADR 0002](../adr/0002-port-pie-asr-to-p4-v1-on-m5stamp.md); also validates [ADR 0003](../adr/0003-sd-on-sdmmc-slot1-gpio-matrix.md).

Run on 2026-11-22. Verdict: conditional pass. Everything passes except the SD clock, which runs at 20 MHz instead of 40, the most this card accepts. 40 MHz is untested.

Boot log: chip v1.3, 360 MHz, 32 MB PSRAM at 200 MHz.

## 1. SD card

| Item | Value | Pass |
|---|---|---|
| Card | `SU02G`, 2,032,664,576 bytes (SDSC, 2 GB) | |
| Bus width and clock | 4-bit, asked 40 MHz, running 20 MHz, CLK drive strength 0 | conditional |
| DET (G19) with the card in | 1 | information only |

## 2. Model load

| Item | Value | Pass |
|---|---|---|
| Model load time | 6507 ms (4.1 MB/s), CRC verified | yes, < 10 s |
| Repeats | 10 more resets: 6504–6514 ms, no read error | |
| Model init | 1306 ms | |
| Ready | 7885 ms after `app_main`; about 9 s from chip reset, adding the 1.1 s before it | yes |

## 3. Golden clips: 8/8

| Clip | same/DIFF | Chunks | ms per chunk (features, encoder, search) | CRC | Golden CRC |
|---|---|---|---|---|---|
| 1272-128104-0000 | same | 5 | 953.2 (15.6, 770.4, 165.6) | `d67c9326` | `d67c9326` |
| 1272-128104-0001 | same | 4 | 940.2 (16.0, 769.2, 153.2) | `c15fc1e5` | `c15fc1e5` |
| 1272-128104-0003 | same | 8 | 948.2 (16.4, 771.8, 158.4) | `77719982` | `77719982` |
| 1272-128104-0005 | same | 8 | 938.4 (14.9, 771.6, 150.4) | `8e640670` | `8e640670` |
| 1272-128104-0006 | same | 5 | 941.0 (15.0, 770.8, 153.4) | `0bae9590` | `0bae9590` |
| 1272-128104-0007 | same | 8 | 942.5 (15.4, 771.9, 153.6) | `089093c6` | `089093c6` |
| 1272-128104-0008 | same | 5 | 934.0 (13.6, 770.6, 148.4) | `bc3e000b` | `bc3e000b` |
| 1272-128104-0010 | same | 5 | 940.8 (15.0, 770.4, 153.8) | `ab66d70e` | `ab66d70e` |

```
SPIKE same 1272-128104-0000: 5 chunks, 953.2 ms per chunk (features 15.6, encoder 770.4, search 165.6), crc d67c9326 (golden d67c9326): Mr. Quilter is the apostle of the middle classes, and we are glad to welcome his gospel.
SPIKE same 1272-128104-0001: 4 chunks, 940.2 ms per chunk (features 16.0, encoder 769.2, search 153.2), crc c15fc1e5 (golden c15fc1e5): nor is Mr. Quilter's manner less interesting than his matter.
SPIKE same 1272-128104-0003: 8 chunks, 948.2 ms per chunk (features 16.4, encoder 771.8, search 158.4), crc 77719982 (golden 77719982): He has grave doubts, whether Sir Frederick Layton's work is really Greek after all, and can discover in it but little of rocky Ithaca.
SPIKE same 1272-128104-0005: 8 chunks, 938.4 ms per chunk (features 14.9, encoder 771.6, search 150.4), crc 8e640670 (golden 8e640670): It is obviously unnecessary for us to point out how luminous these criticisms are, how delicate an expression.
SPIKE same 1272-128104-0006: 5 chunks, 941.0 ms per chunk (features 15.0, encoder 770.8, search 153.4), crc 0bae9590 (golden 0bae9590): Under general principles of art, Mr. Quilter writes with equal lucidity
SPIKE same 1272-128104-0007: 8 chunks, 942.5 ms per chunk (features 15.4, encoder 771.9, search 153.6), crc 089093c6 (golden 089093c6): Painting, he tells us, is of a different quality to mathematics, and finish in art is adding more fact.
SPIKE same 1272-128104-0008: 5 chunks, 934.0 ms per chunk (features 13.6, encoder 770.6, search 148.4), crc bc3e000b (golden bc3e000b): As for etchings, there are of two kinds, British and foreign.
SPIKE same 1272-128104-0010: 5 chunks, 940.8 ms per chunk (features 15.0, encoder 770.4, search 153.8), crc ab66d70e (golden ab66d70e): near the fire, and the ornaments Fred brought home from India on the mental board.
```

## 4. Speed and memory

| Item | Value | Pass / reference |
|---|---|---|
| Mean chunk | 942.0 ms (48 chunks) | yes, < 1100 (upstream, v3 at 400 MHz: 895.8) |
| Median chunk | 949 ms | |
| Max chunk | 971 ms | yes, < 1280 |
| x real time | 0.736 | |
| PSRAM free, before / after | 2,260,308 / 2,248,012 | upstream ≈ 700 KB (with its screen) |
| Internal RAM free, before / after | 181,139 / 181,123 (largest 81,920) | upstream ≈ 73 KB (with its screen). No mic, USB or LED here |

## 5. The 4-bit fault

With the default CLK drive, the first four runs mounted in 4-bit, then failed the first large read with a CRC error (`0x109`). 1-bit had no errors up to 20 MHz.

- Bit-banged 4-bit reads showed D0–D3 wired correctly, but shifted together by 1–4 positions after an error: the card saw extra clock edges. Slowing the clock to about 10 kHz did not help.
- Correct reads (8 sectors x 6) by CLK drive strength: 0 → 48/48, 1 → 36/48, 2 (default) → 36/48, 3 → 0/48.
- Likely cause: ringing or crosstalk on CLK, or ground bounce. Not seen on a scope.
- A failed read left the card mid-transfer, holding D0–D3 low through chip resets. CMD12 freed it.

Fix in the spike firmware: CLK drive 0, CMD12 before each mount, and the next SD setting when a read fails (before, only when a mount failed). All 11 loads since then are clean. Drive 0 at 40 MHz is untested. The fallback path and CMD12 have not been exercised by a failure in this firmware.

Not explained: the DET level changes seen during diagnosis.

Sparks were seen while measuring VDD–GND during diagnosis. VDD–GND then read 774 / 340 (no short) and the breakout 3.38 V. Reported gone by the end of 2026-11-22; the cause was not identified.

## 6. Conclusion

The Model runs correctly and in real time on a v1.3 chip, and loads from slot 1 through the GPIO matrix in time. Nothing found here argues against ADR 0002 or 0003. For a lasting fix, consider a 22–47 Ω resistor in series with CLK near the Stamp, and shorter CLK and GND wires.
