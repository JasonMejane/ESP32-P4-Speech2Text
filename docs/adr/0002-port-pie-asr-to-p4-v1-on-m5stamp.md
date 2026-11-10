---
status: proposed
---
# Run esp32-pie-asr on the M5Stamp P4 despite its v3 requirement

The hardware is always off-the-shelf, and the M5Stamp P4 (ESP32-P4NRW32, 32 MB PSRAM) is the chosen board. Its chip is likely revision v1.x at 360 MHz, while esp32-pie-asr states it requires v3. Reading the code suggests a v1 rebuild is feasible: every PIE instruction it uses exists on v1, and IDF selects the v1 encoding via `ESP32P4_SELECTS_REV_LESS_V3`. The risks are rounding-mode behaviour in `elementwise.S`, `depthwise.S` and `output.S`, and a thin real-time margin (estimated 0.78–0.86 RTF). This stays "proposed" until a spike on real hardware passes all 22 kernel tests, matches the 8 golden clips, and runs under 1.1 s per 1.28 s chunk. On failure, the fallback (rewrite the rounding kernels, or switch to a v3 board) is chosen from the failure cause.
