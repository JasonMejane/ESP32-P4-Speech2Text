# Spike C: activation tables in the model file

Read-only investigation, 2026-11-30. Goal: prepare the upstream PR "load activation tables from the KRK1 file" so one
firmware can switch language (tracking: BoumedineBillal/esp32-pie-asr#1). **Status: waiting for the upstream format.
Do not implement before the French KRK1 and its tables are published.**

Paths below: `E/` = `third_party/esp32-pie-asr/` (fork, branch m5stamp). local tooling = local, gitignored tool
(user's own) that already builds KRK1 files and tables for EN and FR.

## 1. What the "activation tables" are

Two different things share the name; only the first is per-model.

**A. Calibration tables (per model, compiled in): the subject of issue #1.** `E/pieasr/src/math/tables/`,
declared in `tables.h:8-36`. Generated data (header comment of each .c: "max |x| over 128 FLEURS clips, float model").
Upstream's generator is not in the repo; the local tooling regenerates them (`tables.py`,
`tools/calibrate.c`, `docs/format.md:73-85`).

| file | symbol | type | entries | rodata (rv32, approx.) | read by the int path |
|---|---|---|---|---|---|
| `scales.c` | `pq_scales[274]` | `{const char *name; float ax, ay;}` (max \|in\|, max \|out\| per 2/4-bit matrix, name = weight name) | 274 | 3.3 KB + 15.6 KB names | all 274 |
| `act.c` | `pq_act[714]` + `pq_act_max(name)` (linear strcmp scan, `act.c:724-737`, 0 if unknown) | `{const char *name; float amax;}`, names `s<stack>.l<layer>.<point>`, `fe.*`, `enc.*` | 714 | 5.7 KB + 8.0 KB names | 272 (x0..x8, mid, out, aw.q/k/pq/sc, cv1/cv2.dw) |
| `actch.c` | `pq_actch[88]` -> 88 `static const float chN[n]` | `{const char *name; int n; const float *amax;}` per-channel max | 88 arrays, 18,984 floats | 75.9 KB + 2.1 KB | 49 arrays, 6,624 floats (na.vt, sa1.v, sa2.v, fe.pw1) |
| `levels.c` | `pq_levels2[4]`, `pq_levels4[16]` | float | 20 | 80 B | Lloyd-Max Gaussian levels: **model-independent, stay compiled** |

Total compiled per-model data ~110 KB flash; the part actually read is 274x2 + 272 + 6,624 = 7,444 f32 = 29.8 KB.
Per-model **and** per-language: calibrated on the quantized model's own float run, on FLEURS clips of the language
(local tooling `docs/experiments.md:7`); a FR file with the EN tables gives wrong scales (clipping / lost precision),
no error.

Consumers (all at `pieasr_init` time, by name; never in the per-chunk hot path):
- `E/pieasr/src/model.c:57-72` `LIN()`: `pq_scales` scan -> `pq_lin_t.ax/ay` (`model_internal.h:27`; missing = 0,
  silent).
- `E/pieasr/src/model.c:266-293`: `pq_actch` "s%d.l%d.{na.vt,sa1.v,sa2.v}" -> alloc'd per-channel int8 scales
  (`nl_s/nl_is`, `val_s/val_is`); missing -> `pieasr_init` returns -9.
- `E/pieasr/src/weights/weights_prepare.c:161-175` `pq_prepare_dense`: `pq_actch "fe.pw1"` (384) folded into pw2's
  columns + `pw1_is`; missing -> -9.
- `E/pieasr/src/weights/weights_prepare_int.c:92-98` (aw.q/k/pq/sc), `:172` (cvN.dw), `:249-252` (x0..x8, mid, out)
  via `pq_act_max`.

**B. Int16 activation LUTs (derived, already runtime).** `E/pieasr/src/kernels/kernels.h:65-80` (`PQ_TAB_N` 1024
entries u32, `pq_tab_eval`), built by `pq_tab_build[_k]` (`kernels/linear_int.c:15-20`) from A's scales in
`weights_prepare_int.c:160,206-207,297,355`, stored in alloc'd per-layer buffers, consumed by the PIE kernels
(`kernels/pie/output.S`, `macros.inc:77`). Nothing to change: they follow A automatically. Also `pq_fm_tables_init`
(`math/fastmath.c:9`, model-independent exp/tanh tables, static global).

## 2. KRK1 as parsed today

Parser: `E/pieasr/src/weights/weights_file.{h,c}` (only this; `components/asr_service/model_loader.cpp` only reads
bytes + checks CRC). Full layout documented in the local tooling's `docs/format.md:1-58` (round-trip verified byte for byte).

- Header 64 B, LE: `"KRK1"`, u32 version, u32 entry count, u32 table offset (64), u32 data offset, u32 file size,
  bytes 24..63 zero. Engine checks (`weights_file.c:68-84`): size >= 64, magic, **1 <= version <= 2**, file size
  field <= buffer. Data offset unused.
- Entry table: 128 B packed (`weights_file.h:15-23`): name char[88], kind u8 (1 CQ, 2 F16, 3 Q8, 4 TOKENS), bits/dtype,
  ndim, flags, shape u32[4], off_a, off_b, f32 scale, i32 zero point, u32 group. **Sorted by name**: lookup is a
  bisection with strncmp (`weights_file.c:86-102`).
- Data regions 64-byte aligned, used in place (and Q8 slack regions overwritten in place when
  `pieasr_opt_inplace`, `model_loader.cpp:92`).
- No CRC, no checksum, no bounds check of offsets in the file. Integrity = firmware-pinned size + CRC-32
  (`model_loader.cpp:248`, `:298`; values pinned in our `firmware/main/asr_setup.cpp:11-13,57-60`).
- Extensibility: entries are looked up by name; **unknown names and unknown kinds are ignored** (only `need()` aborts
  on wrong kind, `weights_file.c:104-112`). So new entries are forward compatible for old engines, as long as the
  table stays sorted. A version bump to 3 makes old engines **refuse** the file (`h[1] > 2`).
- Tokens: `tokens` entry, engine reads at most `PIEASR_VOCAB + 2` = 652 (`model.c:327-334`, `model.h:18`). FR
  `tokens.txt` has 653 lines (`#0 #1 #2`; EN has `#0 #1`): likely harmless (disambiguation symbol), to confirm.

## 3. The seam

Single seam: the lookups by name in section 1A. Introduce a calibration source chosen once in `pieasr_init`, right
after `pq_weights_open` (`model.c:84`), before the first `LIN()` (`model.c:141`):
- `pq_act_max(name)` -> `pq_act_max(m, name)` (all call sites have `m`); same for a `pq_actch_find(m, name, n)` and
  `pq_scale_find(m, name, &ax, &ay)` replacing the three inline loops (`model.c:60-65`, `model.c:280-284`,
  `weights_prepare.c:163-167`).
- Implementations: (1) from KRK1 entries, (2) the compiled tables (fallback for v2 files, host tests, golden).
- Memory: values are read only during init and converted into derived alloc'd data (`ax/ay`, scale arrays, LUTs).
  Read them in place from the PSRAM blob (f32, 64-aligned); no copy, no internal RAM, **no hot-path or performance
  impact**. In-place Q8 prep only writes Q8 slack regions, so calib regions stay intact.
- `const` tables -> pointers into the blob (`const float *`); `pq_actch_t`-like view structs can stay.
- Bit-exactness: store raw f32 (the C literals are `%.9g` = exact f32). F16 would change golden CRCs.
- Flash: compiled tables could be dropped from the firmware (~110 KB) if upstream agrees to require them in the file;
  keep them for the host build either way.
- Language switch at runtime is **not** possible with the current init: `pieasr_init` allocates through the callback
  with no free, plus static globals (`pq_avq`, `pq_dwq` at `model.c:90-120`, `pq_fm_tab_*`, `pq_par_init` worker).
  -> switch = choose file + reboot (simplest), or a later `pieasr_deinit`/arena (separate PR).
- Our firmware side (not upstream): `asr::Config` holds one `model_file/bytes/crc` (`asr_service.hpp:34-36`),
  `find_candidates` matches exact size (`model_loader.cpp:183-200`). Needs a list of known models (name, size, CRC,
  language) + a language setting. `PIEASR_VOCAB` is compile-time: FR must keep 650 outputs.

## 4. Open questions for upstream

1. Section in KRK1 or a separate file? If in KRK1: new kind (e.g. 5 = F32) or reuse an existing one?
2. Granularity: one entry per value/array (names like `calib.act.s0.l0.x0`) or a few packed entries (names blob +
   floats, like `tokens`)?
3. Version bump (3) so old firmware refuses FR files, or stay at 2 and rely on "entry present"?
4. All 714 act / 88 actch entries, or only those the int path reads (272 / 49)?
5. Will the EN file be republished with its tables (one code path), or must v2-without-tables fall back to compiled?
6. f32 exact values (bit-exact with current golden)? Any margin applied (local tooling found margin 1.0 best on dev)?
7. Calibration set for FR (FLEURS fr_fr?), and is the generator script going to be published?
8. FR tokens: 650 outputs + `#0 #1 #2`: fine with `PIEASR_VOCAB + 2`?
9. Integrity: add a CRC/hash in the header (bytes 24..63 free), or keep firmware-pinned CRC?
10. Licence of FR Kroko (Banafo non-commercial clause?) (already in #1).

## 5. Candidate designs

| | A. KRK1 entries (per name, kind F32) | B. KRK1 packed entries (3-4 blobs) | C. Sidecar file `<model>.tables` |
|---|---|---|---|
| engine code | smallest: reuse `pq_weights_find` | small parser per blob | new file format + loader |
| file overhead | ~595 entries x 128 B + 64 B align ~ 110 KB (0.4 %) | ~30-50 KB | ~30 KB, separate |
| pairing model<->tables | guaranteed (one file, one CRC) | guaranteed | can mismatch silently; needs its own id/CRC |
| old firmware | ignores entries (v2) or refuses (v3) | same | uses compiled tables silently: wrong for FR |
| HF/SD workflow | one file | one file | two files, two downloads, two CRCs |
| local tooling writer | trivial (`krk1.py` entries) | moderate | new writer |

**Recommendation (pending his format):** A, or B if he prefers compactness: tables inside the KRK1, raw f32, sorted
names under a `calib.` prefix, version bump to 3 so mismatched old firmware refuses rather than miscomputes;
compiled tables kept as fallback for v2 files. Reject C (silent mismatch risk, two files on SD).

## 6. Tests (TDD)

Existing:
- Upstream host build `E/pieasr/host/CMakeLists.txt:64-75`: `test_search`, `test_phrases`, `test_math`, and
  `test_golden` (only with `-DPIEASR_WEIGHTS=<file>`; 8 clips' encoder CRC + greedy/beam texts,
  `E/pieasr/tests/data/golden.json`). CI `E/.github/workflows/host.yml` (golden job downloads the weights).
- **No unit test of `weights_file.c`** or of the table lookups.
- Our repo `tests/host/` uses fakes of `asr::` (`tests/host/CMakeLists.txt:34`); nothing on the loader.
- Local tooling: `tests/test_krk1.py` (round trip), `tests/test_tables.py`.

To add (tests first):
1. `E/pieasr/tests/host/test_weights_file.c`: synthetic in-memory KRK1 (header + few entries): version 1/2/3
   accepted, 4 rejected; unknown kind ignored; calib lookup hit/miss; sorted find with `calib.` names.
2. Calibration source test: file values override compiled; missing entry in a v3 file -> init error (not silent 0);
   v2 file -> compiled fallback.
3. Golden equivalence: EN file + its compiled tables written into it (local tooling) must reproduce `golden.json`
   CRCs bit for bit; then FR golden once upstream publishes clips/refs.
4. Our firmware: extract model selection (known models list, language setting) into a pure unit, host-tested.
