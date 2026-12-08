Part of #1. French WER (Common Voice FR incl. Quebec, MLS FR) will come in a separate PR.

## What it does

The language is chosen at compile time, as discussed in #1:

- `PIEASR_LANG` (`en` by default, or `fr`), in both `pieasr/CMakeLists.txt` and `pieasr/host/CMakeLists.txt`. An unknown or empty value stops the build. With no option set, everything builds as today: the English compile lines are unchanged.
- French activation tables in `pieasr/src/math/tables/fr/`, byte-identical to `engine_files/` on `esp32-pie-asr-kroko-fr` at revision `661c3606`.
- `live_transcriber` French build (`idf.py -B build_fr -D SDKCONFIG=build_fr/sdkconfig -D PIEASR_LANG=fr build`):
  - model file `kroko-fr-q24-v1.bin`, pinned size and CRC (26,657,152 bytes, `2fa451ef`);
  - `phrases/fr/default.txt`, comments only, with a note that French phrases need `’`, since the model has no ASCII `'`;
  - its own card phrase file, `phrases_fr.txt`, so a card used by an English build doesn't feed English phrases to the French model;
  - listening hint "speak French", and the French size and WER on the About screen.
- `voice_control` stays English only: building it with `PIEASR_LANG=fr` stops with an `#error`.
- Phrase capitalisation (`phrase_text.c`) and rewrite lower-casing (`rewrite.cpp`) now handle Latin-1 accented letters, œ/Œ and ÿ/Ÿ. Note that this also applies to English builds: a phrase starting with an accented letter now gets its capitalised form too.
- `models/download.py --lang fr`, with the French repo, revision, size, CRC and SHA-256 pinned. Without `--lang` it behaves as today.
- Web page: an English / Français selector, English by default. It switches the install manifest (`manifest_fr.json`), the model download, and the intro and "Use it" texts.
- CI: new jobs next to the existing ones, which are unchanged: `tests-fr` (host.yml), `build-fr` (firmware.yml, release and debug). release.yml also builds `live_transcriber` in French, puts it in `site/` with `manifest_fr.json`, and attaches `live_transcriber_fr-<tag>.bin` to the release.

## Tested

- Host, English: 4/4 tests including golden. Host, French: 3/3. Golden is English only, so it isn't registered for French.
- French host transcription on FLEURS fr clips gives correct French text.
- Firmware builds with ESP-IDF v6.1: `live_transcriber` en and fr, release and debug configs; `voice_control` en builds, and fr stops on the `#error`.
- The release.yml French steps were replayed locally: `site/` and the release files come out as expected.
- actionlint: no findings.
- Not tested on hardware: I don't have the board. A flash test of the French build would be welcome.

## Open points

- Voice control tile and French golden test (my 2 questions on #1): I went with the simple route. The French release flashes `live_transcriber`, so `voice_control` and its home screen are unchanged, and there is no French golden test. Happy to add either (`voice_control` in French with the tile disabled, or a golden test on a few FLEURS fr clips) if you want them.
- French WER scoring needs a French normalizer (`’` and `'` handled the same way), so `run_wer.sh` isn't changed here; it comes with the WER PR.
