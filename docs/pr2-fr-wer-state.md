# PR 2 (French WER): state

Milestone 1, 2026-12-08; fix round 1 done 2026-12-08 (see "Fix round 1"); final milestone (fix round 2 + MLS test scored once) done 2026-12-08 (see "Final milestone"). Design: [spikes/spike-d-fr-wer-harness.md](spikes/spike-d-fr-wer-harness.md). Rules: [handoff-fr.md](handoff-fr.md).

## Where

- Fork branch `french-wer`, off `upstream/main` `1687a66`, worktree `../pieasr-worktrees/french-wer`. One commit (`077d24b`, fix round 1 and final milestone amended in; message "French WER: MLS loader, --norm fr, bootstrap confidence intervals, MLS French test results"), author jmejane, not pushed.
- Tests (ours, not in the PR: upstream has no Python tests for `tools/eval`): `tools/fr-wer-tests/` here. They import the worktree's `tools/eval` (override: `PIEASR_EVAL=<path to tools/eval>`).
- Python venv: `pieasr-worktrees/venv-fr-wer` (numpy, soundfile, pyarrow, scipy (unused), whisper-normalizer **1.0.0**, coverage, radon, cmake 4.x wheel; host has gcc but no system cmake).
- Logs: `pieasr-worktrees/logs/` (`en-gate.log`, `fr-dev.log`, LibriSpeech downloads).

## What the branch changes (upstream files)

- `tools/eval/wer.py`: `--norm fr` = `fr_whole` then split: NFC, lower, œ→oe, æ→ae, `’ ʼ ‘ ´ \`` → `'`; hyphen kept only between letters, apostrophe kept between letters or after an elision word (one letter, `…qu`, `aujourd`), so a quote `'bonjour'` → `bonjour` while `l' homme` = `l'homme`; everything else not a letter/digit → space; accents and digits kept. `fr` then splits hyphens and after elision apostrophes only (`l'` `homme`, `aujourd'` `hui`, `presqu'` `île`, `chef` `d'` `oeuvre`); other intra-word apostrophes stay whole (`grand'mère`, `entr'acte`; spaced `grand' mère` → `grand mère` like any closing quote). Hyphen/apostrophe kept between word chars, digits included (`3-4` whole in `fr_whole`, split by `fr`). With `fr`, an extra line: WER with elisions and hyphens whole (`fr_whole`, MLS's own words, whitespace-only), WER without accents, CER (characters of the normalized words joined by spaces). `--ci`: 95 % percentile bootstrap, B=1000, `random.Random(0)`, clips resampled, and speakers resampled (speaker = id's first field split on `-`/`_`, true for LibriSpeech and MLS); for each pair of runs, paired CI of the WER difference. CI lines (per run and paired) give the speaker count; under 10 speakers they add "too few: unreliable" ("1 speaker" singular). Default output (no `--ci`, EN norms) byte-identical to upstream (tested). Install hint pinned to `whisper-normalizer==1.0.0` (see EN gate).
- `tools/eval/get_mls.py` (new, SPDX: Billal's line + `2026 Jason Mejane`): HF `facebook/multilingual_librispeech` rev `2e83e61823b4c47dcbcb1980bb88601274127609`, `<lang>/<split>-00000-of-00001.parquet`, `--split dev|test`, `--limit N`, `--parquet <local file>`, writes `<id>.f32` + `refs.json` into `data/mls-<lang>-<split>`. Opus decodes at 16 kHz with libsndfile 1.2.2 (asserts 16 kHz, no resampler needed).
- `tools/eval/run_wer.sh`: `PIEASR_LANG=fr` → build `build/host-fr` with `-DPIEASR_LANG=fr`, model `models/kroko-fr-q24-v1.bin`, `NORM=fr`; always passes `--ci`; warns on stderr when NORM doesn't fit the language (fr with whisper/plain, en with fr); defaults unchanged.
- `README.md`: French MLS **test** table (WER, clip and speaker CIs, MLS's own words, without accents, CER; 2426 clips, 10.1 h, 18 speakers), reproduce commands on test, normalization convention, few-speakers caveat, Opus-not-FLAC note, reproduce commands, MLS credit (CC BY 4.0, Pratap et al. 2020, HF Opus copy). Dev numbers only in the PR description (upstream's EN section has no dev numbers). The README credits block is also touched on `french-golden` (other agent): expect a trivial conflict between the two PRs.
- `benchmarks/wer/mls-french-test_{greedy,beam4}.tsv` (new): per-clip hyps, same name/format as the EN TSVs (copies of `build/wer/mls-french-test_{int,int+beam4}.tsv`), 1.3 MB.

## Tests

`cd tools/fr-wer-tests && ../../../pieasr-worktrees/venv-fr-wer/bin/python -m unittest` → 56 tests OK (1 skipped without `data/mls-french-dev` + its runs: idempotence on all dev refs/hyps) (`test_wer.py`, `test_get_mls.py`, `test_run_wer.py`: run_wer.sh with a fake `cmake` on PATH that stops it after the warning). Coverage (`coverage run --include='*/tools/eval/*' -m unittest`): wer.py 99 %, get_mls.py 96 %, total 98 %. EN gate log: `logs/en-gate.log` (regenerated with the final code).

## EN regression gate

Upstream's scorer itself gives 4.244 / 10.183 % with whisper-normalizer 1.0.1 (latest; changes `'s` handling). With **1.0.0** (also 0.1.8, 0.1.12): exact match. `wer.py --ci` on `benchmarks/wer/*.tsv`:

| | WER | 95 % CI clips | 95 % CI speakers |
|---|---|---|---|
| test-clean greedy | 4.524 % | 4.27–4.78 | 4.00–5.09 (40) |
| test-clean beam4 | **4.339 %** | 4.09–4.59 | 3.84–4.89 |
| test-other greedy | 10.892 % | 10.47–11.34 | 9.29–12.82 (33) |
| test-other beam4 | **10.260 %** | 9.85–10.67 | 8.78–12.07 |

Paired greedy − beam4: test-clean +0.185 % [0.11, 0.26] (clips), [0.11, 0.26] (speakers); test-other +0.632 % [0.50, 0.76], [0.46, 0.83]. Beam4 better, significant.

## French, MLS dev (FR model, host build)

Full dev split, 2416 clips, 10.07 h, 18 speakers, `--norm fr`, B=1000 seed 0. Never ran on test.

| | WER | 95 % CI clips | 95 % CI speakers | WER whole words (whitespace-only) | WER no accents | CER | wall time (24 jobs) |
|---|---|---|---|---|---|---|---|
| greedy (`int`) | 10.115 % (9325 / 92191) | 9.81–10.44 | 8.75–11.73 | 10.859 % (9281 / 85468) | 9.832 % | 3.951 % | 14:56 |
| beam4 (`int+beam4`) | **9.847 %** (9078 / 92191) | 9.53–10.15 | 8.54–11.39 | 10.585 % (9047 / 85468) | 9.573 % | 3.824 % | 15:04 |

Final code (after the grand'mère fix: +0.005 pt, was 10.110 / 9.842 %). Paired greedy − beam4: +0.268 % [0.19, 0.35] (clips), [0.19, 0.37] (18 speakers): beam4 significantly better. Whole words (computed ad hoc with `wer.ci`, not printed by wer.py): greedy CI 10.53–11.21 (clips), 9.44–12.52 (speakers); beam4 10.26–10.91, 9.22–12.16; paired +0.274 % [0.19, 0.35], [0.19, 0.38]. Main figures unchanged by the quote fix (no trailing-apostrophe tokens in dev refs/hyps); whole-word figures match the reviewer's (10.585 / 10.859).
Speaker CIs: only 18 speakers, cluster bootstrap with few clusters tends to be too narrow; caveat in README. Smoke (first 50 clips, beam4): 11.375 %, 84 s (only 3 xargs batches of 20).
- Hyps: cased, punctuated, `’` apostrophes, digits in 6 / 2416 (0.25 %, under the spike's 0.5 % threshold: no number conversion), `<unk>` twice (counted as an error word "unk"; upstream EN TSVs also have `<unk>`, scored the same way).
- Normalizer designed on MLS dev refs (char inventory: lower case, `'`, `-`, accents, œ 58×, æ 1×, no digits) and dev hyps only; error pairs looked at are genuine (pêcheur/pécheur, vizir/visir, names).
- Outputs: `french-wer/build/wer/mls-french-dev_{int,int+beam4}.tsv` (+ `.err` CRCs); `logs/fr-dev.log` = inference runs and wall times only (its WER lines come from an older wer.py, superseded); `logs/fr-dev-paired.log` = scores with the final code (both runs, `--ci`, paired, whole-word CIs).

## Fix round 1 (2026-12-08)

PR text draft: [pr2-fr-wer-pr-description.md](pr2-fr-wer-pr-description.md).

Adversarial review findings, fixes approved by Jason, TDD (tests written first, seen failing):

1. Normalization convention stated in wer.py docstring and README; whitespace-only figure added (`fr_whole`, printed on the `fr` extra line, in README as "MLS's own words"). `--norm plain` doesn't fit (upper case A-Z only: drops accents).
2. Bootstrap math tests: `reference_ci` (independent re-implementation in the test, same seed) on random data (clips, speakers, B=200, negative diffs); worked binomial examples at B=20000 (20 one-word clips half wrong → 30–70 %; same as 20 speakers × 2 clips → 30–70 % speakers vs 35–65 % clips; paired diff ±); main output with 20 speakers checked against the reference (clip and speaker bounds differ at seed 0: 35–65 vs 25–70).
   Mutation results (each run on a copy of tools/eval, `PIEASR_EVAL`): min/max → 5 tests fail; 50 % interval → 5; halved resample size → 5; per-run speaker CI resampling clips → 1 (`test_ci_values_clips_and_speakers`); paired speaker CI resampling clips → 1 (same test); `ci` ignoring groups → 4. All killed.
3. Speaker count on per-run and paired CI lines; `, too few: unreliable` under 10 speakers; README caveat for 18.
4. Quotes: `'bonjour'` → `bonjour`; `l'homme`, `l' homme`, `jusqu' ici`, `aujourd'hui` / `aujourd' hui` unchanged (idempotence kept by `aujourd` in the elision lookbehinds). Test `test_drops_quote_apostrophes` now expects `bonjour`.
5. run_wer.sh warning on mismatched NORM (also fr + plain, which drops accents).
6. README: Opus-not-FLAC note, MLS credit line.
7. get_mls.py: second `SPDX-FileCopyrightText: 2026 Jason Mejane` line (upstream files all have a single holder line; one line per holder is the SPDX/REUSE convention).

Checks: default output (no `--ci`) of wer.py byte-identical to upstream's (`cmp`) on test-clean and test-other, `--norm whisper` and `plain`; EN 4.339 / 10.260 % with whisper-normalizer 1.0.0. Cyclomatic complexity ≥4 (radon): `wer.main` 21 (upstream's 19), `wer.ci` 6, `wer.paired` 5, `get_mls.main` 7 (upstream style: one long main, not split).

## Final milestone (2026-12-08)

Fix round 2 (approved by Jason, tests first, seen failing): 9/10 speaker threshold boundary test; non-elision apostrophes (`grand'mère`, `entr'acte`) kept whole by `fr` → `fr` and `fr_whole` idempotent on all 7248 MLS dev refs+hyps (8 `fr` failures before, all `grand'`/`entr'`) and on all 7278 test refs+hyps; elision compounds tested (presqu'île, lorsqu'il, chef-d'œuvre, donne-m'en, c'est-à-dire); "1 speaker"; docstring/comment: hyphen and apostrophe kept between letters or digits (`3-4`); PR text "English defaults unchanged apart from the CI lines". Checks after: 56 tests OK, coverage 98 %, EN default output `cmp`-identical to upstream (test-clean/test-other, whisper/plain), EN 4.339 / 10.260 % (whisper-normalizer 1.0.0).

### French, MLS **test** (scored once, normalizer frozen before)

`get_mls.py --split test` (same revision): 2426 clips, 10.07 h, 18 speakers. `PIEASR_LANG=fr run_wer.sh`, 24 jobs. Refs: same char inventory as dev (lower case, `'`, `-`, accents, œ; no digits). Hyps: digits in 5 (greedy) / 4 (beam4) clips, `<unk>` 2 / 4.

| | WER | 95 % CI clips | 95 % CI speakers | whole words | no accents | CER | wall time |
|---|---|---|---|---|---|---|---|
| greedy (`int`) | 8.591 % (8624 / 100379) | 8.33–8.89 | 7.65–9.72 | 9.144 % (CI 8.85–9.46, 8.21–10.26) | 8.357 % | 3.463 % | 15:21 |
| beam4 (`int+beam4`) | **8.443 %** (8475 / 100379) | 8.17–8.73 | 7.48–9.56 | 8.981 % (CI 8.69–9.29, 8.02–10.10) | 8.211 % | 3.367 % | 15:30 |

Paired greedy − beam4: +0.148 % [0.08, 0.22] (clips), [0.06, 0.24] (18 speakers): CI excludes 0, beam4 better. Whole words: +0.163 % [0.09, 0.24], [0.08, 0.25]. Test WER is lower than dev (8.4 vs 9.8 %): different books/speakers; no normalizer problem seen on test. Logs: `logs/fr-test.log` (runs, times), `logs/fr-test-paired.log` (scores, paired, whole-word CIs), `logs/mls-test-download.log`.

## Commands

```sh
W=../pieasr-worktrees; cd $W/french-wer
export PATH=$W/venv-fr-wer/bin:$PATH
python models/download.py --lang fr; python models/download.py
python tools/eval/get_mls.py --split dev            # or --parquet $W/dl-mls/dev.parquet; --split test
PIEASR_LANG=fr bash tools/eval/run_wer.sh data/mls-french-dev int+beam4
PIEASR_LANG=fr bash tools/eval/run_wer.sh data/mls-french-dev int
python tools/eval/wer.py --norm fr --ci --refs data/mls-french-dev/refs.json build/wer/mls-french-dev_int.tsv build/wer/mls-french-dev_int+beam4.tsv
python tools/eval/get_librispeech.py --set test-clean   # and test-other, for the EN gate
python tools/eval/wer.py --ci --refs data/test-clean/refs.json benchmarks/wer/test-clean_greedy.tsv benchmarks/wer/test-clean_beam4.tsv
```

## Licences

- MLS: CC BY 4.0 (OpenSLR 94, HF card `cc-by-4.0`, not gated). Attribution needed in README credits (Pratap et al. 2020).
- whisper-normalizer MIT; soundfile BSD-3; pyarrow Apache-2.0; numpy BSD.

## Open questions (for Jason)

- Pin `whisper-normalizer==1.0.0` in upstream's install hint: kept in the PR (it is what reproduces his README); drop if he prefers another fix.
- `aujourd'hui`, `quelqu'un`, `jusqu'à` split like elisions (no exception list): simple and symmetric; affects word counts slightly.
- `run_wer.sh` now always prints CIs (EN too): extra lines only.
- Speaker = id prefix: works for LibriSpeech/MLS; Common Voice will need a speakers file (client_id, kept local).
- Next: Jason reviews and pushes PR 2; then Common Voice FR (separate PR).

## Disk

All under `../pieasr-worktrees/` (gitignored in the fork): `french-wer/data/` 4.6 GB (mls-french-dev 2.2 GB, mls-french-dev50 45 MB, test-clean 1.2 GB, test-other 1.2 GB), `french-wer/models` 51 MB (EN + FR), `dl-mls/dev.parquet` 150 MB, `venv-fr-wer` 481 MB, `french-wer/build` 10 MB; final milestone added `french-wer/data/mls-french-test` 2.2 GB (~157 MB parquet streamed, not kept) and 1.3 MB of TSVs in the commit. Downloaded: ~346 + ~328 MB LibriSpeech tarballs (streamed, not kept), 157 MB MLS parquet, 2 × 26.7 MB models. No background processes left.
