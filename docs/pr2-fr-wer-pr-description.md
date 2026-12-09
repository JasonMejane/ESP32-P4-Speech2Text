Part of #1. French WER on Multilingual LibriSpeech (MLS) French. Common Voice FR (incl. Quebec) will come in a separate PR.

## What it does

- `tools/eval/get_mls.py` (new): downloads an MLS split from Hugging Face (`facebook/multilingual_librispeech`, pinned revision) and writes `<id>.f32` + `refs.json`, the same layout as `get_librispeech.py`. Options: `--lang` (french by default), `--split dev|test`, `--limit N`, `--parquet` for an already downloaded file. Note: this is Hugging Face's Opus copy of MLS, not the OpenSLR FLAC, so numbers may differ a little from ones measured on the FLAC.
- `tools/eval/wer.py`:
  - `--norm fr`, the French normalization: NFC, lower case, œ/æ as oe/ae, the apostrophe variants (`’`, `ʼ`, ...) made one, elisions and hyphenated words split (`l'homme` as `l'` `homme`, `dit-il` as `dit` `il`; `grand'mère` and `entr'acte` stay whole), punctuation and quotes removed, accents kept. With `fr`, an extra line gives the WER with MLS's own words (elisions and hyphenated words kept whole, split on spaces only), the WER without accents, and the CER.
  - `--ci`: 95 % percentile bootstrap intervals (1000 resamples, fixed seed), over the clips and over the speakers (the clip id's first field, true for LibriSpeech and MLS), and for each pair of runs the interval of their WER difference on the same clips. The lines give the number of speakers and flag fewer than 10 as unreliable.
  - Without `--ci`, the English output is byte-identical to today's (checked on test-clean and test-other, whisper and plain).
- `tools/eval/run_wer.sh`: `PIEASR_LANG=fr` builds the French host build (`build/host-fr`), uses `kroko-fr-q24-v1.bin` and `--norm fr`. It now always passes `--ci`, and warns if `NORM` doesn't match the language. English defaults unchanged apart from the CI lines.
- README: the French MLS test table, the normalization used, the reproduce commands, and the MLS credit (CC BY 4.0, Pratap et al., 2020).

## Results

MLS French test, all 2426 clips (10.1 h, 18 speakers), host build (bit-exact with the chip):

| | WER | 95 % CI clips | 95 % CI speakers | MLS's own words | without accents | CER |
|---|---|---|---|---|---|---|
| greedy | 8.59 % | 8.33 to 8.89 | 7.65 to 9.72 | 9.14 % | 8.36 % | 3.46 % |
| beam 4 | **8.44 %** | 8.17 to 8.73 | 7.48 to 9.56 | 8.98 % | 8.21 % | 3.37 % |

Beam 4 is better by 0.15 point (95 % CI 0.08 to 0.22 over clips, 0.06 to 0.24 over speakers). With only 18 speakers, the speaker interval is probably too narrow, so I'd read it as a rough indication. The per-clip outputs are in `benchmarks/wer/mls-french-test_{greedy,beam4}.tsv`, like the English ones.

I designed the normalizer on dev only, then scored test once, with no change after. Dev, for reference (2416 clips, 10.1 h, 18 speakers): greedy 10.12 % (9.81 to 10.44 clips, 8.75 to 11.73 speakers), beam 4 9.85 % (9.53 to 10.15, 8.54 to 11.39); MLS's own words 10.86 / 10.59 %; beam 4 better by 0.27 point (0.19 to 0.35 clips, 0.19 to 0.37 speakers).

English, with `--ci` on your `benchmarks/wer` TSVs: test-clean beam 4 4.34 % (4.09 to 4.59 clips, 3.84 to 4.89 over 40 speakers), test-other 10.26 % (9.85 to 10.67, 8.78 to 12.07 over 33 speakers).

## whisper-normalizer version

While checking that the scorer still gives your 4.34 / 10.26 %, I found that whisper-normalizer 1.0.1 (the current latest) gives 4.24 / 10.18 % on the same TSVs: it handles `'s` differently. 1.0.0 (and 0.1.8, 0.1.12) reproduce your numbers exactly. So I pinned `whisper-normalizer==1.0.0` in the install hint. Feel free to change that if you prefer another fix.

## Tested

- Unit tests for the normalizer, the scoring, the bootstrap intervals (against an independent re-implementation and worked binomial examples), `get_mls.py` (on a small generated parquet) and the `run_wer.sh` warning. They're on my side, since `tools/eval` has no tests in the repo; happy to add them if you want.
- English regression: 4.34 / 10.26 % exact with whisper-normalizer 1.0.0, default output byte-identical.
- French runs above, greedy and beam 4, dev then test once.

## Open points

- `aujourd'hui`, `quelqu'un`, `jusqu'à` are split like elisions (no exception list). Simple and the same on both sides, but it changes word counts a little.
- Speaker = the clip id's first field. Fine for LibriSpeech and MLS; Common Voice will need a speakers file.
