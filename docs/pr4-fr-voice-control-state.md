# PR 4 state: French voice_control, "Voice control" tile disabled ("English only")

2026-12-10. Design: [pr4-fr-voice-control-design.md](pr4-fr-voice-control-design.md). PR text:
[pr4-fr-voice-control-pr-description.md](pr4-fr-voice-control-pr-description.md).

## Branch

- Worktree `../pieasr-worktrees/french-voice-control`, branch `french-voice-control` = 1 commit `c834dd8` on
  upstream/main `813ea1b`, author jmejane, plain message. Subject: "French voice_control: Voice control tile
  disabled (English only), French release flashes voice_control".
- Since `2d0a971` (previous single commit): only a one-line wording fix in a `firmware.yml` comment ("the French
  builds"). actionlint clean.
- Backup `french-voice-control-presquash` = `026a274` (tree of `2d0a971`, without the `firmware.yml` wording fix).
  Not pushed, remotes untouched.

## Review round 1 (done)

- 2 reviewers, no critical or major code issues.
- Fixes: `firmware.yml` comment wording (above). PR text: footer also shows "0.70x real time"; open points added
  for that figure (measured in English, not French; French weights +5,760 B, same shape; ask Billal to time it or
  drop it for fr) and for the English-only board test scripts (`debug/tests/shots.py`, `demo_check.py`, not in CI)
  plus debug link commands still opening the empty demo pages in fr debug builds.
- Kept unchanged: `app_main.cpp` "26.65 MB" comment, to match PR 1's live_transcriber.

## Change set (13 files, +101 -45), as the design

1. `voice_control/main/app.hpp`: `#error` dropped; model/size/CRC and `phrases_fr.txt` under `#if PIEASR_LANG_FR`
   (copy of live_transcriber's).
2. `main/CMakeLists.txt`: `phrases/fr/default.txt` when `PIEASR_LANG=fr` (same as live_transcriber); demo files still
   embedded.
3. New `voice_control/phrases/fr/default.txt` = live_transcriber's.
4. `app_main.cpp`: demo lists (1..6) set only `#if !PIEASR_LANG_FR` (Q C).
5. `ui.cpp`: `DEMOS_ON` constant (`#if PIEASR_LANG_FR` false), passed as `enabled` to `B_TILE_DEMOS`.
6. `screen_home.cpp`: `DEMOS_LINE` ("English only" in fr) and `FOOT` (fr: "13.11 % WER on FLEURS French, 0.70x real
   time, 26.66 MB ...") per language; `tile_color()` fades frame, panel, icon, tint, name, line and tags with
   `mix(theme->bg, c, 0.45f)` when the button is disabled (Q E).
7. `screen_about.cpp`, `screen_live.cpp`: MODEL / HINT_LISTENING blocks; both files now byte-identical to
   live_transcriber's.
8. `firmware.yml` `build-fr`: matrix `firmware: [voice_control, live_transcriber]` x release/debug.
   `release.yml`: French step builds `firmwares/voice_control`, ships `site/voice_control_fr.bin` and release asset
   `voice_control_fr-<tag>.bin`. `web/manifest_fr.json` -> `voice_control_fr.bin`; `web/index.html` French "Use it"
   text (home page, Voice control tile disabled).
9. README French section: both firmwares, tile disabled, demo lists not written, `cd firmwares/voice_control`.
10. `host.yml` unchanged. Debug link `screen demos` unchanged (Q F).

## Deviations from the design

- Item 5: `enabled = !PIEASR_LANG_FR` does not compile in English (macro undefined outside `#if`), so a
  `#if`-selected `static constexpr bool DEMOS_ON` in `ui.cpp`. `screen_home.cpp` reads `buttons[id].enabled`.
- English binary not byte-identical (see below): the fade code is generic (runtime `on`), +544 B in
  `screen_home.cpp.obj`. Pixels unchanged in English (`tile_color(c, true)` returns `c`). Could be made
  byte-identical with `#if` in `draw_home`; not done (uglier). Jason/Billal to decide.
- Footer keeps "0.70x real time" for French (same model shape; not measured for fr).

## Verification (podman `docker.io/espressif/idf:v6.1`, `-e IDF_TARGET=esp32p4`)

Command per build: `idf.py -B <dir> -D SDKCONFIG=<dir>/sdkconfig [-D PIEASR_LANG=fr] -D SDKCONFIG_DEFAULTS=<CI value>
build && idf.py ... size`. All builds exit 0, no compiler warnings (only `esp_idf_size` "cannot assign memory region
sram_seg"). Smallest app partition 0x177000.

| build | bin size | free |
|---|---|---|
| voice_control en release, 813ea1b | 0xeabb0 | 37 % |
| voice_control en release, branch | 0xeada0 (+496 B) | 37 % |
| voice_control en debug, 813ea1b | 0xfa560 | 33 % |
| voice_control en debug, branch | 0xfa750 (+496 B) | 33 % |
| voice_control fr release | 0xe9f90 | 38 % (0x8d070) |
| voice_control fr debug | 0xf9940 | 33 % |
| live_transcriber fr release | 0xd1d50 | 44 % (= PR 1 value) |
| live_transcriber fr debug | 0xe1110 | 40 % |

`idf.py size` voice_control fr release: Flash 845,880 B (.text 508,312, .rodata 337,000), DIRAM 341,120 / 524,288
(65.06 %), total image 957,918 B. English branch: total image 961,526 B (base 961,034).

English unchanged check (release, same worktree path, debug info stripped with objcopy, text+rodata):
- All 1096 component objects identical except `main`'s; of those, `app_main`, `screen_about`, `screen_live`,
  `screen_phrases`, `ui` stripped objects are identical to 813ea1b (sha and size); only `screen_home` differs
  (4258 -> 4802 B text+rodata, the fade code). Raw object hashes differ only by debug line info.
- `PIEASR_LANG_FR=1`: 77 compile_commands entries in fr (incl. `voice_control/main/app_main.cpp`), 0 in en.
- fr build.ninja embeds `phrases/fr/default.txt`.

`strings` on the binaries:
- voice_control fr release and debug: `kroko-fr-q24-v1.bin`, `phrases_fr.txt`, `English only`,
  `13.11 % WER on FLEURS French`, `FLEURS French test`, `speak French into`, `No French phrases yet`; no
  `vacuum_phrases.txt` (demo list files not referenced).
- voice_control en release: `kroko-en-q24-v1.bin`, `4.34 % WER on LibriSpeech`, `speak English into`,
  `vacuum_phrases.txt`.

actionlint 1.7.12 (podman `docker.io/rhysd/actionlint`, image removed afterwards): `firmware.yml`, `release.yml`: 0
findings. `host.yml` (unchanged): 2 pre-existing shellcheck SC2086 info findings (lines 58, 76).

release.yml replay (in the container, voice_control dir, ref `v0.0-replay`): `idf.py build && idf.py merge-bin`, then
`idf.py -B build_fr -D PIEASR_LANG=fr build && idf.py -B build_fr merge-bin` (the project `sdkconfig` shared by both
steps: fine, same defaults), then the two `run` steps: `site/` = index.html, manifest.json, manifest_fr.json
(`"version": "v0.0-replay"`, part `voice_control_fr.bin`), voice_control.bin (1,027,488 B), voice_control_fr.bin
(1,023,888 B); release files `voice_control-v0.0-replay.bin` (embeds kroko-en) and `voice_control_fr-v0.0-replay.bin`
(embeds kroko-fr). Not replayed: gh-release and Pages actions.

## Not verified

- Hardware: no board. Tile look (fade), touch ignored on the tile, French transcription on the chip: ask Billal for a
  flash test on his P4X.
- CI on GitHub (runs when Jason pushes).
- clang-format: upstream files are not clang-format clean with clang-format 23, so formatting follows the surrounding
  code by hand.

## Cleanup / leftovers

- Removed (`git clean -fdX firmwares/`, ~2.7 GB): voice_control `build`, `build_fr` (replay), `build_base_rel`,
  `build_en_rel`, `build_en_dbg`, `build_fr_rel`, `build_fr_dbg`, `managed_components`, `dependencies.lock`,
  `sdkconfig`; live_transcriber `build_fr_rel`, `build_fr_dbg`, `managed_components`, `dependencies.lock`.
- Removed: `/tmp/pr4-venv` (clang-format), podman image `rhysd/actionlint`.
- Kept: `/tmp/pr4-out/*.log` (build logs, 1.6 MB), `/tmp/pr4-scripts/` (build.sh, cmp_objs.sh, release_replay.sh);
  podman image `docker.io/espressif/idf:v6.1` (8.58 GB, as before).
- No containers or background processes left.
