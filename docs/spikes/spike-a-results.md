# Spike A results: chip revision and PIE kernels

Procedure: [spike-a-chip-and-kernels.md](spike-a-chip-and-kernels.md). Go/no-go input for [ADR 0002](../adr/0002-port-pie-asr-to-p4-v1-on-m5stamp.md).

Date started: 2026-11-09
Date completed: 2026-11-09
Verdict: **pass**

## 1. Chip

| Item | Value | Source |
| --- | --- | --- |
| Chip revision | **v1.3** | `esptool --chip esp32p4 chip-id`, confirmed in boot log |
| Flash size | **16 MB** | `esptool --chip esp32p4 flash-id` |
| PSRAM size | **32 MB** | boot log: `Found 32MB PSRAM device`, `Adding pool of 32768K of PSRAM memory to heap allocator` |
| CPU frequency | **360 MHz** | boot log: `cpu freq: 360000000 Hz` |

v1.3 is a **v1.x** chip, so the v1 overrides in step 3 apply and the repo's
stock `sdkconfig.defaults` is not sufficient on its own. This matches the
expectation recorded in ADR 0002.

## 2. Effective sdkconfig (step 4)

```
CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y
CONFIG_SPIRAM_SPEED_200M=y
# CONFIG_SPIRAM_SPEED_80M is not set
# CONFIG_SPIRAM_SPEED_20M is not set
CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ=360
CONFIG_CACHE_L2_CACHE_256KB=y
CONFIG_CACHE_L2_CACHE_LINE_128B=y
```

Matches expected: `REV_LESS_V3=y`, `SPIRAM_SPEED_200M=y`, `CPU_FREQ_MHZ=360`, both L2 cache options `=y`. Nothing dropped.

## 3. Kernel run (step 5)

Pinned commit: `68fcf8152f1ae33d60168dcefc464c58bd0366fe` (esp32-pie-asr).

```
mul16: 0 wrong, lane_q8: 0 wrong (of 10240); lane_or16: 0 wrong of 256
mul_q8: 0 wrong, dwcomb16: 0 wrong, out_tab16 identity: 0 wrong (of 9216); cycles per 16: 18, 177
out_act8: 0 wrong in 40 tests of 512 values; 123 cycles per 16 values (table)
sumsq16: 0 wrong, scale_bypass16: 0 wrong of 16384; C 512: 704, 2968 cycles
out_add16: 0 wrong in 245 tests; 125 cycles per 16 values
fwht: 0 wrong values, 0 wrong max of 24 tests; G 128: i16 945, i32 921 cycles
out_tab16: 0 wrong of 4096; 53 cycles per 16 values
q8_shift: 0 wrong of 10752
tile16_n: 0 wrong of 8192
per frame (G 128): pq_tile16 169 cycles, pq_tile16_n 190 cycles
decode2: 0 wrong of 2048
decode4: 0 wrong of 2048
tile16 G 16: 0 wrong of 112 (acc[0] -18494)
tile16 G 32: 0 wrong of 112 (acc[0] 37021)
tile16 G 64: 0 wrong of 112 (acc[0] -9896)
tile16 G 128: 0 wrong of 112 (acc[0] 2064512)
dw16: 0 wrong of 112
per 2048 weights: decode2 850 cycles, decode2 interleaved 863, decode4 1682; tile16 per frame (G 128) 168 (12.2 MAC/cycle)
per 128 inputs: fwht 2026 cycles, max+round 3236 cycles
kernels done
```

`grep -aoE "[0-9]+ wrong" logs/run.txt | grep -vc "^0 wrong"` → `0` (every `wrong` count across all 17 test lines is 0).

## Pass criteria check

- `kernels done` appeared in the log. ✓
- Every `<n> wrong` count is 0 (verified by the grep above). ✓
- Boot log shows 32 MB of PSRAM. ✓

All three criteria met → **pass**.

## Findings

None. All 22 PIE kernel tests pass with 0 wrong values on this v1.3 chip under the v1 overrides (`REV_LESS_V3=y`, `SPIRAM_SPEED_200M=y`, `CPU_FREQ_MHZ=360`). The rounding-mode risk flagged in ADR 0002 for `elementwise.S`, `depthwise.S`, and `output.S` did not materialize — `out_act8`, `out_add16`, `out_tab16`, and `dw16` (depthwise) all report 0 wrong.

This clears the chip/kernel go-no-go gate for ADR 0002. The real-time-margin question (0.78–0.86 RTF estimate) is still open and is Spike B's concern, not this spike's.
