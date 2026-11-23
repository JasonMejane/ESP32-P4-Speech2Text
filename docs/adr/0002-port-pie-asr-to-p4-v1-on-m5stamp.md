---
status: accepted
---
# Run esp32-pie-asr on the M5Stamp P4 despite its v3 requirement

The hardware is always off-the-shelf, and the M5Stamp P4 (ESP32-P4NRW32, 32 MB PSRAM) is the chosen board. Its chip is likely revision v1.x at 360 MHz, while esp32-pie-asr states it requires v3. Reading the code suggests a v1 rebuild is feasible: every PIE instruction it uses exists on v1, and IDF selects the v1 encoding via `ESP32P4_SELECTS_REV_LESS_V3`. The risks are rounding-mode behaviour in `elementwise.S`, `depthwise.S` and `output.S`, and a thin real-time margin (estimated 0.78–0.86 RTF). This stayed "proposed" until a spike on real hardware passed all 22 kernel tests, matched the 8 golden clips, and ran under 1.1 s per 1.28 s chunk. Both passed on our v1.3 chip ([Spike A](../spikes/spike-a-results.md), [Spike B](../spikes/spike-b-results.md): 8/8 clips, 942 ms per chunk, 0.736 RTF). Accepted on 2026-11-22 with the SD bus at 20 MHz instead of 40, since the Model still loads in 6.5 s.
