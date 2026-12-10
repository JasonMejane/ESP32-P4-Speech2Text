# Questions for upstream: French support

To post on [issue #1](https://github.com/BoumedineBillal/esp32-pie-asr/issues/1) **once Billal has published the French KRK1 model and its activation tables**. Before posting, re-check each question against what he published and drop the ones his release answers.

Background is in [spike C](spikes/spike-c-activation-tables.md) (activation tables) and [spike D](spikes/spike-d-fr-wer-harness.md) (French WER).

## Model and tokens

1. Does the French model output digits, case, punctuation?
2. Vocabulary: `PIEASR_VOCAB` is 650 at compile time (`model.h:18`) and the French `tokens.txt` has 653 lines. Are these 650 outputs plus `#0 #1 #2`, so `PIEASR_VOCAB + 2` works as is, or must the engine take the vocabulary size at runtime?
3. Licence of the French Kroko source model: does Banafo's non-commercial clause apply, as it does for EN? (already asked in #1)

## Activation tables in the model file

4. A new section in the KRK1 file, or a separate file? If in KRK1: a new entry kind (e.g. 5 = F32), or reuse an existing one?
5. Granularity: one entry per value/array (e.g. `calib.act.s0.l0.x0`) or a few packed entries (a names blob plus floats, like `tokens`)?
6. Bump the format to version 3 so old firmware refuses French files, or stay at 2 and check whether the entries are present?
7. All 714 act / 88 actch entries, or only the ones the int path reads (272 / 49)?
8. Will the EN file be republished with its tables (one code path), or must v2 files without tables fall back to the compiled tables?
9. Exact f32 values, so the golden test stays bit-exact? Any margin applied?
10. Calibration set for French (FLEURS fr_fr?)?
11. Integrity: a CRC/hash in the header (bytes 24..63 are free), or keep the firmware-pinned CRC?

## French WER PR

12. Python unit tests and a CI job in `host.yml`: welcome? Extra dependencies (pyarrow, scipy) acceptable if limited to the eval tools?
13. Which Common Voice version to pin (27.0 now)? MLS from the Hugging Face parquet (Opus audio) OK, or FLAC required?
14. Baseline: WER of Kroko FR as released (sherpa-onnx) on the same sets, as done for EN, to show what the quantization costs? Who runs it?
15. OK to add `--norm fr` to `wer.py` as the French normalizer, keeping `whisper` for EN?
