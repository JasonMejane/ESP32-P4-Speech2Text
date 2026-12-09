Part of #1: the French golden test you asked for there.

## What it does

The same test as the English golden test, on French clips:

- `pieasr/tests/data_fr/`: 8 clips from the FLEURS French dev split (`fr_fr`), 16 kHz mono 16-bit wav like `tests/data`, 6.0 to 9.4 s each (English: 4.8 to 9.9 s), with `golden.json` (encoder CRC, greedy and beam-4 texts) and `refs.json` (FLEURS's normalized transcription).
- `pieasr/host/CMakeLists.txt`: the `golden` test reads `tests/data` for `PIEASR_LANG=en` and `tests/data_fr` for `fr`, so it now runs for French too when `PIEASR_WEIGHTS` is set. `test_golden.c` is unchanged.
- `host.yml`: a `golden-fr` job next to `golden` (French model cached, `download.py --lang fr`, `ctest -R golden`). The other jobs are unchanged.
- README credits: FLEURS (CC BY 4.0), next to the LibriSpeech line.

Clip choice: the first FLEURS sentences by id with a recording of 10 s or less (first such recording by file name), one recording per sentence, skipping sentences with proper names, acronyms or foreign words (ids 1510, 1513, 1515, 1516, 1518, 1523, 1529, 1531, 1533, 1534). Sentence ids 1511, 1519, 1521, 1526, 1528, 1530, 1536, 1537. The dev split, not test: the README's 13.11 % WER is measured on FLEURS test. Clip names are the FLEURS file names. FLEURS stores float wavs; I converted them to 16-bit PCM.

Golden values: generated on the host with `kroko-fr-q24-v1.bin` (rev `661c3606`) and the French tables, by `test_golden` itself (chip configuration: int path, int16 activations). `transcribe int` and `int+beam4` give the same CRCs and texts. Like the English ones, they lock the host results; they don't prove the chip gives the same bits.

## Tested

- Host, English, with weights: 4/4. The English build is identical before and after (objects, executables, compile commands, ctest list, same build folder), and the English golden output is the same.
- Host, French, with weights: 4/4, golden 8 clips, 0 differences. Without weights: 3 tests, for both languages.
- Sanity check: the French clips and model on the English tables build give 10 differences, so the test catches a table mismatch.
- `golden-fr` not run on GitHub Actions yet (it will run on this PR).

## Open points

- `stream_check.py` and the board tests still use the English clips only. I left them alone.
