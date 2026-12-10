Part of #1: `voice_control` in French, as you described it there: only "Live transcription" works, and the "Voice control" tile is shown disabled with "English only".

## What it does

- `voice_control` builds with `PIEASR_LANG=fr` (the `#error` is gone), the same way as `live_transcriber` in #2:
  - model file `kroko-fr-q24-v1.bin`, pinned size and CRC, and the card phrase file `phrases_fr.txt` (`app.hpp`);
  - `phrases/fr/default.txt` (the same as `live_transcriber`'s) embedded in place of `phrases/default.txt`;
  - listening hint "speak French", and the French size and WER on the About screen. `screen_live.cpp` and `screen_about.cpp` are now the same as `live_transcriber`'s.
- Home in French:
  - the "Voice control" tile is a disabled button: it takes no touch, and it's faded into the background like a disabled button (0.45), tags included. Its line reads "English only";
  - the footer gives the French numbers (FLEURS French 13.11 % WER, 26.66 MB), and keeps "0.70x real time".
- The six demo phrase lists aren't set in French, so they aren't written to the card. The demo files stay embedded, so the CMake file only swaps the default list. The debug link's `screen demos` still opens the demos page.
- English builds: same texts, same lists, same screens.
- CI: the `build-fr` matrix in firmware.yml now covers both firmwares, release and debug.
- Release and web: the French release builds `voice_control` (`voice_control_fr.bin`, `manifest_fr.json`), and the French "Use it" text on the page now talks about the home page and the disabled tile.
- README: the French section now covers both firmwares.

## Tested

- Firmware builds with ESP-IDF v6.1, no warnings:
  - `voice_control` en (release and debug) and fr (release and debug);
  - `live_transcriber` fr (release and debug).
- `voice_control` fr release is 0xe9f90 bytes, with 38 % of the app partition free.
- English is unchanged except for `screen_home.cpp`. Compared with `main` (debug info stripped), every other object is identical, including the rest of `main`. `screen_home.cpp` gets the fade code, which leaves the colours unchanged when the tile is enabled. The English binary grows by 496 bytes.
- The French binary references `kroko-fr-q24-v1.bin`, `phrases_fr.txt` and "English only", and it has no demo list file names.
- The release.yml steps were replayed locally (English, then French in `build_fr` in the same folder): `site/` and the two release files come out as expected.
- actionlint: no findings on firmware.yml and release.yml.
- Not tested on hardware: I don't have the board.

## Open points

- Could you flash the French build on your P4X? The things to check are the faded tile, that a tap on it does nothing, and French transcription from the home page.
- The French release asset is renamed from `live_transcriber_fr-<tag>.bin` to `voice_control_fr-<tag>.bin`, and the page flashes `voice_control_fr.bin`. The v1.1 release keeps its `live_transcriber_fr` asset, so its links still work.
- If you'd prefer the English binary byte-identical, I can put the fade under `#if PIEASR_LANG_FR` in `draw_home` instead.
- The French footer reuses "0.70x real time", which was measured in English, not in French. The French model has the same shape, with weights 5,760 bytes larger. Could you time it on your P4X along with the flash test? Otherwise I can drop the figure for French.
- The board test scripts in `firmwares/voice_control/debug/tests` are English only: `shots.py` taps the "Voice control" tile, and `demo_check.py` expects 7 lists. They fail on a French debug build. They aren't in CI, so I left them as they are.
- On a French debug build, the debug link commands (`screen demo`, `demos`, `vacuum`, `rules`, `say`) can still open the demo pages. Those pages are empty and harmless, and release builds have no debug link.
