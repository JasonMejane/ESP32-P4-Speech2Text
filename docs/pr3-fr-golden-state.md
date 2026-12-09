# PR 3: French golden test, state (2026-12-08)

Billal asked on #1 for the French golden test. PR text: [pr3-fr-golden-pr-description.md](pr3-fr-golden-pr-description.md).

## Branch

- Fork submodule `third_party/esp32-pie-asr`, branch `french-golden` off `upstream/main` `1687a66` (PR 1 merged as `12a6aa4`).
- Worktree: `../pieasr-worktrees/french-golden`.
- 1 commit `8b703a1` (fix round 1 amend of `8e3b728`) "French golden test: 8 FLEURS clips (tests/data_fr, host CMake, CI)", author jmejane, plain message. **Not pushed.**
- Files: `pieasr/tests/data_fr/` (8 wav, golden.json, refs.json), `pieasr/host/CMakeLists.txt` (`golden` var set next to `tables`; test registered whenever `PIEASR_WEIGHTS` is set), `.github/workflows/host.yml` (`golden-fr` job after `golden`), README credits (FLEURS line).

## How the EN test works (mirrored)

- `tests/data`: 8 LibriSpeech wavs (16 kHz mono PCM16, 44-byte header), 4.8-9.9 s; `golden.json` {id: crc, greedy, beam4} (indent 1, LF); `refs.json` {id: dataset text} (unused by tests; `board.py` points at the folder).
- `test_golden <weights> <dir>`: int path, `PIEASR_I16_ALL`, q8=2; CRC-32 over each chunk's encoder output, greedy + beam-4 texts. No generator tool upstream; values bootstrapped from `test_golden` output.
- CI `golden`: cache `models/kroko-en-q24-v1.bin`, `download.py`, ctest `-R golden`.
- EN clip ids `1272-128104-*` look like LibriSpeech **dev-clean**, first 8 utterances <= 10 s (0002/0004/0009 skipped).

## Clips (FLEURS fr_fr dev split, HF `google/fleurs` rev `70bb2e84b976b7e960aa89f1c648e09c59f894dd`)

- Licence: dataset card metadata `license: cc-by-4.0`, card text "Creative Commons license (CC-BY)" (Google, the publisher). Recorded in README Credits like LibriSpeech.
- Split: dev (`dev.tsv`, `audio/dev.tar.gz`), fix round 1 (Jason): test split is the 13.11 % WER set. Round 0 used test (sentences 1661-1677), replaced.
- Rule: sort dev.tsv by (sentence id, file name); first recording <= 10 s per sentence; skip sentences with proper names / foreign words / acronyms: 1510 ONU, 1513 Argentine, 1515 PEC Martelly, 1516 Holocauste nazis, 1518 Hong Kong Manille Philippines, 1523 All Blacks, 1529 Ring Jamie Siminoff, 1531 Afrique océan Indien, 1533 APS, 1534 Tombouctou. Kept 1521 ("sur Terre": common noun, judgment call). Kept sentence ids 1511, 1519, 1521, 1526, 1528, 1530, 1536, 1537.
- Clips (id, s): 6873185443459606163 7.80, 13973273485732773625 8.52, 12003500929711524882 6.00, 15299722811208708941 9.42, 16947476887667765210 6.30, 1208718371230058980 8.82, 1284616974191518194 7.56, 11260516818449932039 8.88. Range 6.0-9.4 s.
- Ids = FLEURS file names. Float32 wav -> PCM16 via soundfile (peaks 0.055-0.423, no clipping).
- refs.json = FLEURS `transcription` (normalized, lower case, no punctuation; LibriSpeech's refs are its normalized form too).

## Golden values

- Built `build/host-fr` (`-DPIEASR_LANG=fr -DPIEASR_WEIGHTS=models/kroko-fr-q24-v1.bin`), ran `test_golden` with an empty golden.json, parsed its output into golden.json (UTF-8, not \u escapes: the C parser only handles `\"` and `\\`).
- Cross-check (dev clips): `transcribe int` / `int+beam4` on the same PCM as f32: same 8 CRCs and texts.
- 1/8 clips greedy != beam4 (16947476887667765210; EN: 5/8). Texts have recognition errors ("satelliste", "sématique", "matériel entier mettent"): it's a lock, not a quality claim.

## Results

- Fix round 1 (dev clips, README wrap), rerun:
  - EN (weights): ctest 4/4, golden PASS 8/0, `test_golden` output byte-identical to the upstream build (`build/base-en`). `tests/data`, `src` unchanged vs upstream/main.
  - FR (weights): ctest 4/4, golden PASS 8 clips 0 differences (~18 s).
  - Without weights: 3/3 tests for en and fr.
  - FR dev clips+model with EN tables: 10 differences (the test catches a table mismatch).
- Round 0 (unchanged since): same build dir, old vs new CMakeLists: all EN `.o`, executables, compile_commands, ctest registration identical.
- host.yml parses (pyyaml): jobs tests, tests-fr, voice-rules, golden, golden-fr. actionlint not available locally. Not run on GitHub.

## Commands

```sh
W=../pieasr-worktrees/french-golden
cd $W && python3 models/download.py --lang fr && python3 models/download.py
cmake -S pieasr/host -B build/host-fr -DPIEASR_LANG=fr -DPIEASR_WEIGHTS=$PWD/models/kroko-fr-q24-v1.bin
cmake --build build/host-fr -j && ctest --test-dir build/host-fr --output-on-failure
cmake -S pieasr/host -B build/host-en -DPIEASR_WEIGHTS=$PWD/models/kroko-en-q24-v1.bin
cmake --build build/host-en -j && ctest --test-dir build/host-en --output-on-failure
```

cmake came from `/tmp/pieasr-golden-venv` (pip cmake, numpy, soundfile, pyyaml; deleted after fix round 1, recreate with `python3 -m venv` + pip); host has gcc, no cmake.

## Push (Jason)

```sh
cd <repo>/third_party/esp32-pie-asr
git push -u origin french-golden
gh pr create -R BoumedineBillal/esp32-pie-asr --base main --head JasonMejane:french-golden \
  --title "French golden test: 8 FLEURS clips" --body-file ../../docs/pr3-fr-golden-pr-description.md
```

## Open questions

- Name-skipping is a judgment step (10 sentences skipped, 1521 "Terre" kept); documented above.
- refs.json: normalized `transcription` chosen over `raw_transcription`.
- `stream_check.py` / board tests stay EN only (`board.DATA` = `tests/data`).

## Leftovers

- `/tmp/pieasr-golden-venv`, `/tmp/fleurs-fr-dl`, `/tmp/fleurs-fr-scripts`: deleted after fix round 1. Scripts were: extract (stream `audio/<split>.tar.gz` at rev `70bb2e84`, keep wanted names), float wav -> PCM_16 (soundfile), refs/empty golden.json from tsv `transcription`, parse `test_golden` output into golden.json (`json.dump(indent=1, ensure_ascii=False)` + LF).
- Worktree gitignored dirs: `build/` (base-en, host-en, host-fr, cmp, nw-en, nw-fr), `models/*.bin` (copies).
- No background processes or containers.
