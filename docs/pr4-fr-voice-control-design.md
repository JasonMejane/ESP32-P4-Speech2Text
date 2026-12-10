# PR 4 design: French voice_control, "Voice control" tile disabled ("English only")

Base: upstream/main `813ea1b` (PR 1-3 merged). Spec (Billal, issue #1): in the French build only "Live transcription" works; the "Voice control" tile is shown disabled with "English only". English builds unchanged.

## Findings (refs on 813ea1b)
- Home: `firmwares/voice_control/main/ui/screen_home.cpp:42-78`, two hand-drawn tiles; footer English numbers (:75-77).
- Buttons: `ui/ui.cpp:63-69` `make(..., bool enabled = true)`, tiles at :121-122, taps :319-320. `p4lcd_ui.hpp:144-146` `Button::enabled` (faded, `hit()` false); fade `ui_widgets.cpp:33-36` `mix(t.bg, c, 0.45f)`.
- Phrase lists: `app_main.cpp:17-23,33-43` embeds default + 6 English demo lists; `model_loader.cpp:176-177` tokenises and writes them to card. Unconfigured list = empty (`phrases.cpp:70-76`).
- `PIEASR_LANG_FR` is PUBLIC from `pieasr` (`pieasr/CMakeLists.txt:63-64`); `voice_control/main/app.hpp:12-14` has `#error "voice_control is English only"`.
- Mirror from live_transcriber (PR 1): `app.hpp:15-29` (model/size/CRC/`phrases_fr.txt`), `main/CMakeLists.txt:11-15`, `screen_about.cpp:14-22` MODEL, `screen_live.cpp:39-44` HINT_LISTENING, `phrases/fr/default.txt`.
- English-only strings: `screen_live.cpp:198`, `screen_about.cpp:44-45`, home footer.

## Change set
1. `app.hpp`: drop `#error`, copy live_transcriber `#if PIEASR_LANG_FR` blocks.
2. `main/CMakeLists.txt`: `phrases/fr/default.txt` when fr; keep embedding demo files.
3. New `voice_control/phrases/fr/default.txt` (= live_transcriber's).
4. `app_main.cpp`: skip demo lists in French (Q C).
5. `ui.cpp:122`: tile `enabled = !PIEASR_LANG_FR`.
6. `screen_home.cpp`: faded disabled tile, "English only" (Q E); footer per language (Q D).
7. `screen_about.cpp`, `screen_live.cpp`: MODEL / HINT_LISTENING like live_transcriber.
8. CI/release: `firmware.yml` `build-fr` matrix both firmwares; `release.yml` French step builds voice_control (`voice_control_fr.bin`); `web/manifest_fr.json`, `web/index.html` text (Q A).
9. README French section.
10. `host.yml` unchanged.

## Tests (mirror rule)
- Only new CI coverage: `build-fr` matrix over both firmwares (mirrors `build`).
- No host/board test counterparts (voice_rules tests are English demos; board scripts not in CI, PR 1 added none).
- Local: podman `espressif/idf:v6.1`, build voice_control en (release+debug, unchanged) and fr (release+debug); `strings` check fr binary embeds `kroko-fr-q24-v1.bin`; `idf.py size`; actionlint.

## Risks
- No hardware here: ask Billal for a flash test.
- Silent `#if` (undefined -> 0 -> English): verify via `strings`.
- Release asset rename `live_transcriber_fr` -> `voice_control_fr` (v1.1 links stay).

## Decisions
Jason, 2026-12-10:
- A: French release/web ship `voice_control_fr` (replaces `live_transcriber_fr`).
- B (default): `build-fr` matrix builds both firmwares.
- C: skip the 6 English demo lists in French.
- D: French numbers = FLEURS 13.11 %, 26.66 MB (as live_transcriber, PR 1).
- E: tile faded 45 %, description -> "English only", tags faded, touch ignored.
- F (default): debug link `screen demos` unchanged.

## State
- Branch `french-voice-control` off upstream/main `813ea1b`, worktree `../pieasr-worktrees/french-voice-control`.
