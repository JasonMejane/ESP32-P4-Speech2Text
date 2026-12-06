# PR 1 design: compile-time French build (esp32-pie-asr)

Draft, 2026-12-06. Read-only investigation, no code written. Supersedes spike C's runtime-tables design (rejected by
upstream on issue #1: language chosen at compile time).

Base: `upstream/main` = `68fcf81` (BoumedineBillal/esp32-pie-asr). Paths below are relative to that tree.
French assets: HF `BoumedineBillal/esp32-pie-asr-kroko-fr`, single upload commit
`661c360625091bc72d7bf3749c860d96b3d5cb9c` (2026-12-03). Licence CC-BY-SA 4.0 (model; Kroko-FR community, Banafo).
Table `.c` files carry `SPDX Apache-2.0`, author Boumedine Billal.

| FR asset | value |
|---|---|
| `kroko-fr-q24-v1.bin` | 26,657,152 B, CRC-32 `2fa451ef` (config.json; not re-computed), SHA-256 `3d0465368a670bb6f6a7555aa374d54935d82aeac2fc7f334e1a4bc995dfe9f6` (matches HF LFS) |
| `act.c` / `actch.c` / `scales.c` sha256 | `3fe57bee…` / `47ea1faf…` / `6630b9cc…` |
| EN for comparison | 26,651,392 B, CRC `bd3ff13c`, rev `d97c28a8e35790899e391cce9399829f319dd034` |

FR tables checked: same symbol names, same order, same counts (274 / 714 / 88), same `pq_act_max` code; only the
numbers differ. True drop-in. (`act.c` contains the `pq_act_max` function, so it is duplicated per language.)

## 0. Implementation rules and split (2026-12-06, after Jason's comment on #1)

Overrides the sections below where they differ.

- Rules: commits by the repo's git user, plain messages in his style, never pushed. His conventions exactly
  (style, layout, comment density). English default: no option = today's build and compile lines.
- Tests: a French test only where an English counterpart exists. No `test_tables`, no validation ctest, **no French
  golden** (pending Billal, Q-B2). So: only French cases in `test_phrases.c` (capitalisation).
- voice_control: untouched (pending Q-B1). `run_pc.sh` stays English.
- Mismatch guard: the pinned size/CRC on the SD path only; no new USB/host checks.
- Phrases: `phrases/fr/default.txt` comments only (Q-J1). About: per-language numbers (Q-B4). Capitalisation
  Unicode-aware in PR 1 (Q-B7).
- Split, two worktrees off `upstream/main` 68fcf81, branch `french-build`:
  - engine/app agent: `PIEASR_LANG` in both pieasr CMake files, `tables/fr/`, capitalisation (`phrase_text.c`,
    `rewrite.cpp`), live_transcriber (app.hpp, main CMake, phrases/fr, hint, About), scripts (download.py,
    pclink.py, run_wer.sh, make_reference.sh, run_pc.sh), README.md, models/README.md.
  - web/CI agent: `web/`, `.github/workflows/`.
- Commits: engine switch + tables; capitalisation; live_transcriber; scripts; docs.

## 1. Inventory of language-dependent spots (upstream/main)

### Listed by Billal (verified)

| spot | line(s) now | content |
|---|---|---|
| `firmwares/live_transcriber/main/app.hpp` | 15-17 | `MODEL_FILE`, **also `MODEL_BYTES` 26651392, `MODEL_CRC` 0xbd3ff13c** (he named only :15) |
| `models/download.py` | 21-26 (+ docstring :6) | REPO, REVISION, FILE, **also BYTES, CRC, SHA256** |
| `components/debug/pclink/python/pclink.py` | 24 (used :108 `ensure_model`) | EN model path |
| `tools/eval/run_wer.sh` | 8, 14 (+ :17-18 builds `build/host`; :25 `NORM` default `whisper` = English normalizer) | default `MODEL=` |
| `firmwares/live_transcriber/debug/tests/phrases/make_reference.sh` | 8, 12 (+ :14-15 `build/host`; :13 LIST) | default `MODEL=` |
| `web/index.html` | 42, 52, 70, 72, 92-93, 111, 116, 122-131 | lead text, size, file name, HF link, JS REPO/REV/file |
| `README.md` | 6, 9, 15, 23, 42-57, 97-134 (Run it), 161-165 (Reproduce), 178-189 | EN model, LibriSpeech, build/run commands |
| `models/README.md` | 3-12 | EN file table |
| `firmwares/live_transcriber/phrases/default.txt` | 5-18 | English list, embedded via `main/CMakeLists.txt:13` `EMBED_TXTFILES "../phrases/default.txt"` |
| `firmwares/live_transcriber/main/ui/screen_live.cpp` | 198 | "Listening: speak English into the board's microphone." |
| voice_control "Voice control" tile | see section 5 | **not in live_transcriber** |

### Missed by the list

| spot | line(s) | why it matters |
|---|---|---|
| `pieasr/CMakeLists.txt` | 31-33 | table sources (EN) |
| `pieasr/host/CMakeLists.txt` | 14, 41-43, 74-75 | table sources; golden test data dir `tests/data` (EN LibriSpeech) |
| `pieasr/src/math/tables/{act,actch,scales}.c` | all | EN calibration (levels.c and tables.h are language-free) |
| `pieasr/tests/data/{golden.json,refs.json,*.wav}` | | golden CRCs/texts depend on EN model **and** EN tables |
| `.github/workflows/host.yml` | 34-50 | golden job: EN model cache/download/path |
| `.github/workflows/firmware.yml` | 11-30 | EN builds only |
| `.github/workflows/release.yml` | 25-41 | voice_control EN only, `manifest.json` only |
| `web/manifest.json` | 9 | `voice_control.bin` |
| `firmwares/live_transcriber/main/ui/screen_about.cpp` | 44-45 | "26.65 MB", "LibriSpeech test-clean: 4.34 %" (FR: 26.66 MB, FLEURS 13.11 %) |
| `firmwares/live_transcriber/main/ui/screen_live.cpp` | 154, 156, 160 | "25.4 MB" (Billal: unchanged, ok: both 25.42 MiB); :160 uses `app::MODEL_FILE` (follows automatically) |
| `firmwares/live_transcriber/main/app.hpp` | 19 | `PHRASES_FILE = "phrases.txt"`: written to the card only when absent, so a card already used by an EN build keeps English phrases under a FR build |
| `firmwares/voice_control/main/app.hpp` | 15-17 | same EN pins (voice_control stays EN; depends on Q-B1) |
| `firmwares/voice_control/main/ui/screen_live.cpp` | 154-160, 198 | same hint (copy of live_transcriber's) |
| `firmwares/voice_control/main/ui/screen_home.cpp` | 76 | footer "4.34 % WER on LibriSpeech" |
| `firmwares/voice_control/debug/tests/demos/run_pc.sh` | 11, 17, 20-21 | EN MODEL, shared `build/host` (EN-only, but a stale FR `build/host` cache would break it) |
| `firmwares/live_transcriber/debug/tests/phrases/{set.json,make_clips.py,reference_*.tsv}` | | English board/PC test set (Piper EN voices): stays EN-only |
| `tools/eval/wer.py` | 11, 26, 51 | normalizers `whisper` (EN) / `plain`; HF `language_fields.txt` says FR uses `basic`: PR 2 territory |
| `pieasr/src/search/phrase_text.c` | 245-253 | phrase capitalization ASCII-only (`a..z`): FR phrase starting with `é` gets no capitalized variant. `language_fields.txt` flags it as `TOKEN_CASE = unicode` (his path `decode/phrase_text.c:246-253` is stale) |
| `components/asr_service/rewrite.cpp` | 39 | ASCII-only lower-casing when matching rewrites (`É` vs `é`): minor FR quality issue |
| `pieasr/include/pieasr/model.h:18`, `weights_prepare.c:140` | | `PIEASR_VOCAB 650`, literal 650: **same for FR**, no change. FR tokens.txt has 653 lines; engine reads `PIEASR_VOCAB+2` = 652 (`model.c:330`), drops `#2`: harmless per Billal |

Checked, no change needed: `tables.h` counts, `levels.c`, kernels, `tests/target` (kernel tests, no tables used),
`test_search/test_phrases/test_math` (synthetic data), Kconfig files (only debug link), `sdkconfig.*`, p4lcd font,
`transcript.cpp:191` (bytes >= 0x80 already word characters), `docs/design.md` (no EN-specific statements found).

### What catches a mismatched model (Billal: "the engine already checks the blob at boot")

Not quite: the engine does not know the language.
- `pieasr_init` / `weights_file.c:68-84`: only KRK1 magic, version 1-2, size field. An FR blob with EN tables (or the
  reverse) inits fine and transcribes badly, silently.
- **SD path, firmware**: `asr_service/model_loader.cpp:183-246` picks files by exact `model_bytes` then checks
  `model_crc` (pinned in `app.hpp`). EN and FR sizes differ, so the wrong-language file is not even a candidate:
  "No model on the microSD card: copy kroko-fr-q24-v1.bin". **This is the real guard; it holds if app.hpp pins
  follow the language.**
- **USB debug path** (`pclink/model_over_usb.cpp:29-50` -> `model_loader.cpp:277-296`): checks only the
  transfer CRC sent by the PC, not the pinned CRC. An EN board accepts FR weights (and vice versa) over USB. Debug
  builds only.
- **Host** (`transcribe`, `test_golden`, `run_wer.sh`, `make_reference.sh`, `run_pc.sh`): no check at all. Shared
  `build/host` dir + sticky CMake cache = easy silent mismatch.

## 2. Build option mechanism

### Recommendation: one CMake cache variable `PIEASR_LANG` (`en` default, `fr`)

- Host: `cmake -S pieasr/host -B build/host-fr -DPIEASR_LANG=fr`.
- Firmware: `idf.py -B build_fr -D PIEASR_LANG=fr build` (idf.py forwards `-D` to the CMake cache; CI already uses
  `idf.py -D SDKCONFIG_DEFAULTS=...`).
- Engine sources: `pieasr/CMakeLists.txt` and `pieasr/host/CMakeLists.txt` pick the table set from `PIEASR_LANG`,
  reject unknown values with `FATAL_ERROR`.
- C/C++ app code: the `pieasr` component adds `PIEASR_LANG_FR=1` as a **PUBLIC** compile definition, only when
  `fr`. It reaches `asr_service` (REQUIRES pieasr, public) and the apps' `main` (PRIV_REQUIRES asr_service)
  transitively. English compile lines stay identical to today.
- App CMake (embedded phrases): `main/CMakeLists.txt` reads `${PIEASR_LANG}` (global cache) to choose the file.
- Scripts: env `PIEASR_LANG` (not `LANG`, which is the locale), default `en`.

Why (vs a Kconfig `choice`):
1. Billal's own words: "build option `PIEASR_LANG`", "build `live_transcriber` with `PIEASR_LANG=fr`".
2. One name, one mechanism for both CMake files he requires; the host build has no Kconfig, so Kconfig would mean two
   mechanisms anyway.
3. Matches the host's existing style (`PIEASR_WEIGHTS` cache var, `host/CMakeLists.txt:14`).
4. Kconfig values persist in `firmwares/<fw>/sdkconfig` (shared by build dirs unless `-D SDKCONFIG=`), so a
   language switch would need sdkconfig deletion; a `-B build_fr` dir isolates the CMake var cleanly.
Cost: not visible in menuconfig; sticky per build dir (documented: one build dir per language).

Kconfig alternative (if Billal prefers it): `pieasr/Kconfig` `choice PIEASR_LANG`, `sdkconfig.fr` overlay like
`sdkconfig.debug`, `if(CONFIG_PIEASR_LANG_FR)` in component CMake (same pattern as `main/CMakeLists.txt:8`), plus a
separate cache var for the host. Not recommended.

To verify during implementation (unknown now, no ESP-IDF here):
- ESP-IDF v6.1 early component-requirements expansion runs component CMakeLists in script mode, where the cache var
  is absent: the component file must treat unset as `en` and avoid `set(... CACHE ...)`. Verify with a real build.
- That the PUBLIC definition does reach `main` in both firmwares (expected from REQUIRES graph; check compile_commands).
- Whether ESP-IDF v6.1 defaults to the classic build system (cmakev2 changes unknown).

## 3. PR 1 design

### Engine tables

- New: `pieasr/src/math/tables/fr/{act.c,actch.c,scales.c}` = HF files verbatim (from `engine_files/...` at rev
  `661c3606`). EN files stay where they are (zero diff for EN).
  - Option B (ask Billal): symmetric `tables/en/` + `tables/fr/` (git mv EN). Cleaner, touches EN paths.
- `pieasr/CMakeLists.txt`: before `idf_component_register`, `set(PIEASR_TABLES src/math/tables)` or
  `src/math/tables/fr`; SRCS lists `${PIEASR_TABLES}/scales.c` etc.; validation; PUBLIC def when fr.
- `pieasr/host/CMakeLists.txt`: `set(PIEASR_LANG en CACHE STRING ...)` + `set_property(CACHE PIEASR_LANG PROPERTY
  STRINGS en fr)`, same selection, validation, golden data dir per language.
- Shared `pieasr/lang.cmake` included by both (validation + table dir in one place)? Upstream already duplicates the
  SRCS list between the two files, so duplication fits his style. Ask (Q-B5); default: no shared file.
- Possible refactor (propose only, needs approval): move `pq_act_max` out of `act.c` to a language-free file, so
  generated per-language files hold data only.

### Firmware: live_transcriber

- `main/app.hpp`: `#if defined(PIEASR_LANG_FR)` block: `MODEL_FILE "kroko-fr-q24-v1.bin"`, `MODEL_BYTES 26657152`,
  `MODEL_CRC 0x2fa451ef`, `LANGUAGE "French"`; else today's EN values + `LANGUAGE "English"`.
  (`PHRASES_FILE` per language: Q-B3.)
- `main/ui/screen_live.cpp:198`: hint built from `app::LANGUAGE` ("Listening: speak French into the board's
  microphone."). UI stays English.
- `main/CMakeLists.txt:13`: `EMBED_TXTFILES` = `../phrases/default.txt` or `../phrases/fr/default.txt`. Same basename,
  so the symbol `_binary_default_txt_start` (`app_main.cpp:16`) is unchanged: no C++ change.
- New `phrases/fr/default.txt`: French list or comments only (Q-J1).
- `main/ui/screen_about.cpp:44-45`: model facts per language? (Q-B4.)

### Firmware: voice_control

Depends on Q-B1 (see section 5). Either it refuses `PIEASR_LANG=fr` (`FATAL_ERROR` in its `main/CMakeLists.txt`), or
it builds FR with the demos tile disabled ("English only") plus the same app.hpp/hint/phrases changes as above.

### Python / shell

- `models/download.py`: `MODELS = {"en": {...today...}, "fr": {repo, revision 661c3606…, file, bytes, crc, sha256}}`,
  `--lang {en,fr}` default `en`; the functions take the entry instead of module constants. No-arg behaviour unchanged.
- `pclink.py:24`: `MODEL` from env `PIEASR_LANG` (default en) -> `models/kroko-<lang>-q24-v1.bin`. Optional
  hardening (Q-B6): firmware checks the pinned CRC on the USB path too.
- `run_wer.sh`, `make_reference.sh` (and `run_pc.sh`, EN-only): `PIEASR_LANG=${PIEASR_LANG:-en}`; MODEL default from
  it; host dir `build/host` for en (unchanged), `build/host-fr` for fr; always configure with `-DPIEASR_LANG=...` so a
  stale cache cannot mismatch. `NORM` default for fr: leave to PR 2 (Q-B7). `make_reference.sh` FR: the phrases test
  set is English, so FR is meaningless there (Q-B8).

### Web and release

- `web/index.html`: EN / Français selector (two buttons above "Install", EN selected). One JS table
  `{en: {manifest, repo, rev, file, size}, fr: {...}}`; switching updates: `<esp-web-install-button manifest>`,
  model link + click handler (REPO/REV/file), the `<code>` file names (step 1, troubleshooting), size text, "Use it"
  paragraph (FR: live_transcriber opens straight on Live, speak French, no Voice control), footer HF link. Page text
  stays English. Unknown: whether esp-web-tools re-reads a changed `manifest` attribute (verify; else re-create the
  element).
- New `web/manifest_fr.json`: copy of `manifest.json`, part `live_transcriber_fr.bin`.
- `release.yml` (must change; EN steps kept byte-identical, FR steps appended in the same job because Pages takes one
  artifact): esp-idf-ci-action on `firmwares/live_transcriber` with
  `idf.py -D PIEASR_LANG=fr build && idf.py merge-bin`; copy `build/merged-binary.bin` to
  `site/live_transcriber_fr.bin`; `sed` version into `site/manifest_fr.json`; attach
  `live_transcriber_fr-<tag>.bin` to the release. Cannot run in PR CI (tag-only): test by a tag on the fork (Jason
  pushes; fork Pages setup unknown).

### Tests (TDD order)

1. **Host, no model needed (always runs):** new `pieasr/tests/host/test_tables.c`: CRC/fingerprint of
   `pq_scales`, `pq_act`, `pq_actch` floats equals the expected value for the built language (`#ifdef
   PIEASR_LANG_FR`), plus a known entry (`pq_act_max("enc.ds")` = 2.07376719 for FR). Proves each CMake config
   picks its files. Red first: FR config expects FR values before the FR files are wired.
2. **Option validation:** ctest that configures `pieasr/host` with `-DPIEASR_LANG=xx` in a temp dir, `WILL_FAIL`.
3. **FR golden (needs FR model):** `pieasr/tests/data_fr/` (golden.json, refs.json, a few FR clips);
   `host/CMakeLists.txt` passes `tests/data` (en) or `tests/data_fr` (fr) to `test_golden`. Values generated on the
   host with the FR model: a regression lock, not proof of chip bit-exactness. Clip source and licence: Q-B2.
4. **EN unchanged:** existing ctest + EN golden pass untouched; compare EN `libpieasr.a` object hashes before/after
   (timestamps make merged binaries differ). State it in the PR body.
5. Python: upstream has no Python tests; FR download is exercised by the CI golden-fr job. Adding pytest: Q-B9.
6. Firmware: CI builds; board check of FR live_transcriber by Jason (hardware availability: Q-J2).

### CI additions (existing jobs untouched)

- `host.yml`: new jobs `tests-fr` (configure `-DPIEASR_LANG=fr`, ctest) and `golden-fr` (cache
  `models/kroko-fr-q24-v1.bin`, `python3 models/download.py --lang fr`, ctest -R golden).
- `firmware.yml`: new job `build-fr`: live_transcriber x {release, debug} with `-D PIEASR_LANG=fr`
  (+ voice_control if Q-B1 says FR builds).
- `release.yml`: FR steps appended (above).
- New jobs in the same files vs new files (`host-fr.yml`...): Q-B10; default same files.

### Commit split (on a branch off `upstream/main`, never `m5stamp`; upstream's commit conventions, author jmejane; Jason pushes)

1. `pieasr: PIEASR_LANG build option, French tables` (both CMake files, `tables/fr/`, test_tables, validation test).
2. `pieasr: French golden test` (`tests/data_fr`, host CMake data dir) + `host.yml` FR jobs.
3. `models: download.py --lang fr` + pclink, run_wer.sh, make_reference.sh, run_pc.sh defaults.
4. `live_transcriber: French build` (app.hpp, hint, phrases/fr, About?) + `firmware.yml` FR job.
5. `voice_control: ...` per Q-B1.
6. `web: English / Français selector, manifest_fr.json` + `release.yml` FR steps.
7. `docs: French build` (README Run it / Reproduce / Credits, models/README).

## 4. Risks

- Silent mismatch on host and over USB (section 1): mitigated by scripts deriving MODEL and build dir from one
  `PIEASR_LANG`; USB pinned-CRC check proposed.
- Card phrases: EN `phrases.txt` already on a card wins over the FR embedded list.
- ESP-IDF script-mode / PUBLIC-define propagation: unverified until a build.
- Release flow untestable in PR CI.
- FR golden is self-generated: catches regressions only.
- `act.c` comment says "128 FLEURS clips"; `language_fields.txt` says calibration used 3193 clips: comment may be
  stale in FR files (cosmetic; his files, keep verbatim unless he says).
- FR model CRC `2fa451ef` taken from config.json, not recomputed here (download.py will check it).

## 5. voice_control "disabled tile"

The home screen with tiles exists **only in voice_control** (`firmwares/voice_control/main/ui/screen_home.cpp:42-78`).
live_transcriber has no home screen (starts on `LIVE`, `ui.cpp:30`), and Billal's release plan flashes
live_transcriber for French. So the tile requirement only applies if voice_control is built in French (Q-B1).

If needed:
- `app.hpp`: `constexpr bool DEMOS = true/false` by `PIEASR_LANG_FR`.
- `ui.cpp:151` (`on_screen`, `case HOME`): `B_TILE_DEMOS` active only if `app::DEMOS` (inactive button = no touch,
  so `ui.cpp:320` is unreachable).
- `screen_home.cpp:55-73`: for the demos tile when disabled: frame without press accent, icon and texts in
  `theme->faint`, tags replaced by one pill "English only".
- Plus voice_control's own `app.hpp` pins, `screen_live.cpp:198` hint, `phrases/default.txt` (FR) and footer :76.

## 6. Open questions

For Billal:
- Q-B1: The disabled "Voice control" tile is in voice_control, but the FR release flashes live_transcriber (no home
  screen). Should voice_control build in French (tile disabled), or refuse `PIEASR_LANG=fr`?
- Q-B2: FR golden test: wanted? Which clips (FLEURS fr_fr, licence to confirm; Common Voice CC0; MLS CC-BY 4.0)? OK
  to generate golden_fr.json on the host?
- Q-B3: Phrases file on the card for FR: separate name (`phrases_fr.txt`) so an EN card's list is not reused?
- Q-B4: About screen (and voice_control footer) quote 26.65 MB / LibriSpeech 4.34 %: per language (FR 26.66 MB,
  FLEURS 13.11 %), or leave?
- Q-B5: FR tables in `tables/fr/` beside EN, or `tables/en/` + `tables/fr/`? Shared `lang.cmake` or duplicated
  logic? CMake var vs Kconfig (recommend CMake var)?
- Q-B6: Firmware: check the pinned CRC on the USB load path too?
- Q-B7: `TOKEN_CASE = unicode` (phrase_text.c capitalization) and FR WER normalizer: in PR 1, or later PRs?
- Q-B8: `make_reference.sh` / phrases board test in French: out of scope (EN test set)?
- Q-B9: Python tests (pytest) for download.py welcome?
- Q-B10: French CI jobs inside host.yml/firmware.yml, or separate workflow files? release.yml must change: OK to
  append FR steps to the existing job?
- Q-B11: Web page lead text ("Live English speech recognition"): mention French?
- Q-B12: Host guard against mismatched tables/model (e.g. `transcribe` warns if blob size is not the language's)?

For Jason:
- Q-J1: French `phrases/fr/default.txt`: write a French list (how the FR model writes numbers/acronyms is unknown;
  check on host first), or ship comments only?
- Q-J2: Can you run the FR live_transcriber on an ESP32-P4X EV board (Billal's target), or only on our board?
- Q-J3: Branch name on the fork for PR 1 (e.g. `fr-build` off `upstream/main`)?

## Local state left by this investigation

- Remote `upstream` added to `third_party/esp32-pie-asr` (fetched only).
- Detached worktree `/tmp/pieasr-upstream` at `upstream/main`: remove with
  `git -C third_party/esp32-pie-asr worktree remove /tmp/pieasr-upstream`.
- Downloaded HF files (config.json, language_fields.txt, FR tables): `/tmp/hf-fr-dl/` (delete when done).

## State (2026-12-06, engine/app part)

Worktree `pieasr-worktrees/french-build`, branch `french-build` off `upstream/main` 68fcf81. Not pushed.

Commits:
- `1d9ef9a` pieasr: PIEASR_LANG build option, the French activation tables
- `f063bd5` Phrases and rewrites: accented capitals (French)
- `6fdff39` live_transcriber: the French build (model file, phrase list, hint, About)
- `eb8e196` Scripts: the French model (download.py --lang fr, PIEASR_LANG=fr)
- `d6be215` README: the French build

Verified:
- FR tables = HF rev 661c3606 byte for byte (sha256 re-downloaded). FR model CRC 2fa451ef recomputed by download.py.
- Host EN (default): objects and executables identical to upstream (clean rebuild, same dir; only `libpieasr.a`
  ar timestamps differ before the capitalisation commit); ctest 4/4 incl. golden, output = baseline + 2 new lines.
- Host FR: ctest 3/3 (golden skipped: English clips). FLEURS FR dev, 20 clips via `PIEASR_LANG=fr run_wer.sh`:
  French text, 15.2 % WER (plain normalizer, small sample). `PIEASR_LANG=de` -> FATAL_ERROR (host and idf.py).
- Firmware (podman `docker.io/espressif/idf:v6.1`): live_transcriber EN 0xd1de0 B (upstream 0xd1d20; +192 B from
  the capitalisation code), FR (`-B build_fr -D PIEASR_LANG=fr`) 0xd1ca0 B, no warnings. EN compile lines identical
  to upstream (1080 entries). `PIEASR_LANG_FR=1` reaches pieasr, asr_service and live_transcriber main; FR embeds
  `phrases/fr/default.txt`. ESP-IDF early-expansion pass: fine (unset treated as en).

Deviations from the sections above:
- No test_tables / validation ctest / FR golden (rule: mirror EN tests only). Only FR cases in `test_phrases.c`.
- Host golden test registered only for `PIEASR_LANG=en` (its clips are English), else FR config + weights fails.
- Scripts (run_wer.sh, make_reference.sh, pclink.py): reverted to upstream in review round 1.
- `run_pc.sh` (voice_control) untouched: EN-only, uses `build/host`, which the scripts never set to fr.
- download.py: see review round 1 below.
- Hint and About text: `#if PIEASR_LANG_FR` constants in screen_live.cpp / screen_about.cpp (no `LANGUAGE` in app.hpp).
- Capitalisation covers a-z, U+00E0-U+00FE (not U+00F7) and U+0153; rewrite lower-casing the reverse. Not full Unicode.

Review round 1 fixes (fixup commits, autosquash pending; not rebased, not pushed):
- `b88968d` -> eb8e196: make_reference.sh, pclink.py, run_wer.sh back to upstream (French WER = later PR);
  download.py: upstream constants kept verbatim + `FR` dict, `--lang {en,fr}`, main() does `globals().update(FR)`
  (and the FR revision when `--revision` is left at its default). eb8e196's subject still says "PIEASR_LANG=fr":
  reword at autosquash.
- `7f6c690` -> d6be215: README drops the run_wer example; one build folder per language (CMake cache);
  `phrases_fr.txt`.
- `efca26e`, `4711d27` -> 6fdff39: live_transcriber `PHRASES_FILE` = `phrases_fr.txt` under `#if PIEASR_LANG_FR`;
  fr/default.txt notes the apostrophe ’ (U+2019).
- `5c61e8c`, `7ad8942` -> 1d9ef9a: voice_control app.hpp `#error "voice_control is English only"`;
  `if(NOT DEFINED PIEASR_LANG OR ...)` (empty -> FATAL_ERROR like host); comment covers UI texts; host
  `set_property(... STRINGS)` dropped.
- `0308641` -> f063bd5: ÿ (c3 bf) <-> Ÿ (c5 b8) in capitalize() and rewrite lower() (now takes the next byte);
  test_phrases.c case extended.
Verified after fixes: host EN compile_commands = baseline, objects = baseline except phrase_text.o/test_phrases.o,
ctest 4/4 with golden; host FR 3/3; `-DPIEASR_LANG=` and `=de` -> FATAL_ERROR. download.py: no args = upstream
(EN "there and right"), `--lang fr` verifies the local FR file and copies/reads back. Firmware: live_transcriber EN
0xd1e30, FR 0xd1d50, 0 warnings, EN has no PIEASR_LANG_FR; voice_control EN builds (0xeabb0), FR fails on the
#error.

Open: FR golden (Q-B2), French WER scripts (PR 2), USB/host mismatch checks (out of scope).

Leftovers: podman image `docker.io/espressif/idf:v6.1` (8.58 GB, id 1001c0c42918); `/tmp/pieasr-cmake-venv` (cmake +
clang-format, 105 MB); `/tmp/pieasr-base` (baseline hashes); worktree build dirs (gitignored): `build/` (host-base,
host-fr, wer, fw logs), `firmwares/live_transcriber/{build,build_fr,managed_components,sdkconfig,dependencies.lock}`.
No containers or background processes left.
