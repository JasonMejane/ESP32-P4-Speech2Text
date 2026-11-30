# Spike D: French WER harness (design only)

Status: investigation, 2026-11-30. No code, no downloads. For the upstream PR tracked in [esp32-pie-asr#1](https://github.com/BoumedineBillal/esp32-pie-asr/issues/1) ("French WER evaluation on Common Voice FR / MLS FR").
Paths below are relative to the submodule `third_party/esp32-pie-asr`; `tools/eval/` and `benchmarks/` are identical on `origin/main` (`68fcf81`) and `m5stamp`.

## 1. How upstream makes its WER numbers

| Step | Where | What |
|---|---|---|
| Get data | `tools/eval/get_librispeech.py:22,46-68` | streams the OpenSLR 12 tarball (`r|gz`), writes `<id>.f32` (16 kHz mono float32 LE, asserts sr=16000) + `refs.json` `{id: text}` from `*.trans.txt` |
| Decode | `tools/eval/run_wer.sh:14-23` | builds `pieasr/host` target `transcribe`, runs `ls *.f32 \| xargs -P $JOBS -n 20 transcribe $MODEL $MODE`, strips dir, sorts → `build/wer/<set>_<mode>.tsv`; encoder CRCs on stderr → `.err` |
| Host vs device | `README.md` ("Bit-exact"), `docs/design.md` "Bit-exact with the PC" | **host only.** Host build is bit-exact with the chip (detmath, `-ffp-contract=off`, C refs of PIE kernels), checked on board by `stream_check`/`phrases_check`. So "PC WER = chip WER" |
| Modes | `pieasr/host/transcribe.c:4-9,66-73` | `int` = chip integer config, greedy; `int+beam4` = beam search, 4 hyps, committed as on chip (`transcribe.c:141-153`). Published: `int` (greedy) and `int+beam4` |
| Audio end | `transcribe.c:125-127` | last chunk padded with log(1e-10) features; no extra silence (README notes 2 s silence was added only for the sherpa-onnx baseline) |
| Detok | `transcribe.c:164-170` | U+2581 → space; text buffer 4096 B (`:135`), fine for FR |
| Scoring | `tools/eval/wer.py:20-22,25-28,31-37,68-71` | own Levenshtein (no jiwer); **corpus WER = Σ edits / Σ ref words** over ids present in both; reports missing clips; pairwise diff of runs |
| Normalization | `tools/eval/wer.py:10-13,51` | `--norm whisper` (default; `whisper_normalizer.english.EnglishTextNormalizer`, MIT) or `plain` (upper, `-`→space, `[^A-Z' ]`→space, strip `'`). Both English-only |
| Output | `benchmarks/wer/test-{clean,other}_{greedy,beam4}.tsv` | `<id>.f32<TAB><cpu seconds> s<TAB><hyp text>`; **hyps only, no refs, no WER in file**; headline WER in `README.md:23,39-59` |
| CI | `.github/workflows/host.yml` | C ctest only (unit + golden 8 clips). No Python tests, no WER in CI |

Facts from the committed TSVs: 0/2620 test-clean hyps contain a digit (EN model spells numbers). Host CPU time ≈ 0.8× audio duration per clip (test-clean beam4: 4.46 CPU-h for 5.4 h audio).

Hard-coded EN assumptions to watch: `PIEASR_VOCAB 650` (`pieasr/include/pieasr/model.h:18`), default `MODEL` path (`run_wer.sh:14`), English normalizers. If the FR model has another vocab size, `transcribe` won't run until upstream generalizes it (their FR conversion work, not ours).

## 2. French specifics

### Normalization (proposed `--norm fr`, applied identically to ref and hyp)

Refs differ by set: MLS FR is lower-case, no punctuation, keeps `'` and `-`, writes `soeur` (not `sœur`), numbers spelled out (seen on HF first rows). CV FR is sentence-cased, punctuated, French typography (« », NBSP/U+202F before `;:!?`), `’`, ligatures `œ`.

Rules, in order:
1. Unicode NFC (CV text may mix NFC/NFD; keep accents composed).
2. Lower-case (Python `str.lower`, handles É→é).
3. Ligatures: `œ`→`oe`, `æ`→`ae` (MLS uses `oe`; otherwise every `sœur` is an error).
4. Apostrophes: `’ ʼ ‘ ´ \``→`'`. **Elisions**: split after the apostrophe, keep it on the left token (`l'homme` → `l'` `homme`; `aujourd'hui` exception list or keep as one word?). Alternative: keep `l'homme` as one token (MLS-like). Choice changes WER level, not ranking → decide on dev, freeze (Q1).
5. Hyphens/dashes (`- ‐ – —`) → space (`dit-elle`, `est-ce`); matches upstream `plain` and Whisper basic.
6. All other punctuation and symbols (Unicode P*/S* except kept `'`), incl. « » … → space; all whitespace incl. NBSP/U+202F → single space.
7. **Accents kept** (à/a, où/ou are different words). Report accent-insensitive WER only as a secondary diagnostic, if at all (Q2).
8. Numbers: no conversion. CV sentences are written without digits by collection policy, MLS refs are spelled out, EN model never emits digits. Count hyps with digits and report the count; if >0.5 % of FR hyps have digits, revisit (Q3). Avoid text2num-style libraries unless needed.
9. Optional: CER alongside WER (cheap, robust to elision choice).

Why not Whisper `BasicTextNormalizer` (MIT, used for non-EN in the Whisper paper): it maps every P/S/M char to space (so `l'homme`→`l homme`) and does not map `œ`→`oe`; usable as a cross-check column, not as primary.

### Splits and protocol

- Tuning = only normalizer rules (and any decode knob like beam width) → on **dev** (MLS FR dev 2,416 utt / 10.07 h; CV FR dev). **Test scored once**, after the normalizer is frozen (commit hash recorded in output).
- Use **full test sets** (no subset needed for compute): MLS FR test 2,426 utt / 10.07 h ≈ 8 CPU-h → ~20 min on 24 cores per mode; CV FR test ~16.2k clips (v25 figure; avg 5.0 s ≈ 22 h) ≈ 18 CPU-h → ~45 min on 24 cores per mode. Both modes (greedy, beam4) as upstream.
- Pin versions: CV 27.0 (latest on MDC, 2026-09-17) or whatever upstream prefers; CV test.tsv membership changes across releases → results only comparable within one version.
- Report: corpus WER (Σ errors / Σ ref words) as upstream, N utts, N words, missing clips, # hyps with digits.

### Confidence intervals

- 95 % percentile bootstrap, B=1000, fixed seed, resampling **utterances** and recomputing Σerr/Σwords (not mean of per-utt WER).
- Utterances of one speaker are correlated (MLS test has few speakers; CV many) → also report **speaker-cluster bootstrap** (resample speakers). Speaker ids: MLS `speaker_id`; CV `client_id` (kept local, never committed).
- Greedy vs beam4: **paired** bootstrap on the per-utt error difference (Bisani & Ney 2004); say "on par" unless the CI of the difference excludes 0.
- Can be retrofitted on the existing EN TSVs (gives CIs for 4.34 / 10.26 %).

## 3. Datasets: licence and access (checked 2026-11-30)

| | Common Voice FR | MLS FR |
|---|---|---|
| Version | Scripted Speech **27.0 – French** (MDC id `cmu5kub4600pkmh078n7n5ogl`, published 2026-09-17); prior 25.0 (`cmn5zugst00w3nv07upovf2bg`, cv-corpus-25.0-2026-03-09: 864,728 clips, 1,209.71 h, 21,003 speakers, test 16,201 clips) | MLS (Pratap et al. 2020, arXiv 2012.03411), French: dev 2,416 / test 2,426 utt, 10.07 h each |
| Licence | **CC0-1.0** (MDC catalog metadata, via MDC API/MCP `fetch`) | **CC BY 4.0** (OpenSLR 94; HF card `cc-by-4.0`) → attribution required |
| Access | MDC only since Oct 2025: account (18+), accept dataset terms in the web UI before download; API beta, 7 downloads/day/org, presigned URLs. HF `mozilla-foundation/common_voice_*` no longer the source | open, not gated (HF API `gated: False`) |
| Extra terms | Download agreement (MDC UI strings): "You agree that you will not re-host or re-share this dataset"; "You agree not to attempt to determine the identity of speakers in the Common Voice dataset". MDC ToS §2(b)(viii) no re-identification; §2(b)(ix)(B) + App. 1 item 8 no mirror/redistribute "except as expressly permitted under the applicable Data Consumer License"; §3(c) rights = the dataset's licence. Per-dataset restriction text for FR 27.0 not readable without login → **confirm on the page when downloading** | none beyond CC BY 4.0 |
| Size | **30.65 GB single tarball** (MP3, all splits; no per-split download). MDC curator subsets (fr-FR 175 MB, fr-CA 305 MB, v26) are accent-filtered validated subsets, **not** the test split → don't use | HF `facebook/multilingual_librispeech` rev `2e83e618…`: `french/test-00000-of-00001.parquet` **157.6 MB**, `french/dev-…` 157.2 MB. OpenSLR 94: `mls_french.tar.gz` 61 GB (FLAC), `mls_french_opus.tar.gz` 16 GB (all splits) |
| Audio | MP3 (historically 48 kHz) → decode + resample to 16 kHz needed | HF audio is **Opus** (`file: …opus`) → decode + resample if not 16 kHz. Lossy vs the 61 GB FLAC; possible small offset vs FLAC-based papers (unknown, not measured) |

Implications:
- `get_commonvoice.py` must **not** download: it takes the user's already-downloaded tarball (`--tar`), streams it, keeps only `test.tsv`/`dev.tsv` clips. Stays inside MDC terms (no scripted access outside provided means).
- Committing results: upstream commits hyps keyed by clip id. CV: hyps are model output, not dataset content, and clip filenames carry no client_id; still, a conservative reading of "not re-share" → commit hyps + aggregate only, never refs/audio/client_id (Q4). MLS: hyps fine, add CC BY attribution line in README credits.
- Python deps: numpy, soundfile (BSD-3; needs libsndfile ≥1.1 for MP3, ≥1.0.29 for Opus), pyarrow (Apache-2.0) for parquet, resampler `scipy.signal.resample_poly` (BSD) preferred over `soxr` (LGPL-2.1+). Resampler pinned and named in output (affects WER slightly).

## 4. Harness design (upstream PR, fresh branch off upstream `main`)

Reuse: `run_wer.sh` is already set-agnostic (needs `*.f32` + `refs.json`); use `MODEL=models/kroko-fr-….bin NORM=fr`. Keep upstream style (single-file scripts, argparse, stdlib-first).

Files to add/change:
| File | Role |
|---|---|
| `tools/eval/get_mls.py` | `--lang french --split dev\|test [--out data/mls-fr-test] [--limit N]`; fetches pinned HF parquet (revision sha), decodes Opus, resamples to 16 k, writes `<id>.f32`, `refs.json`, `speakers.json` |
| `tools/eval/get_commonvoice.py` | `--tar <local MDC tarball> --split dev\|test [--out data/cv-fr-test] [--limit N]`; reads `<split>.tsv` (`path`, `sentence`, `client_id`), decodes MP3, resamples, writes same 3 files. Two passes or tsv-first (tsv position in tar unknown) |
| `tools/eval/normalize_fr.py` | pure `normalize_fr(text) -> list[str]` (rules §2) |
| `tools/eval/bootstrap.py` | pure: `wer_ci(errs, words, B, seed, clusters=None)`, `paired_ci(...)` |
| `tools/eval/wer.py` | add `--norm fr`, `--ci [--speakers speakers.json]`, `--json out.json`; refactor edits/counting into a callable `score(refs, run, words)` for tests. Default output unchanged for EN |
| `tools/eval/run_wer.sh` | pass `--ci` when `$SET/speakers.json` exists; otherwise unchanged |
| `tools/eval/tests/test_*.py` | stdlib `unittest`; optional CI job in `host.yml` (no data, no model) (Q6) |
| `benchmarks/wer/{mls-fr,cv-fr}-test_{greedy,beam4}.tsv` | same format as EN; plus a small `summary` (WER, CI, N, version, normalizer commit) |
| `README.md` | FR row(s), dataset credits (MLS CC BY 4.0; CV CC0 via MDC, version) |

### TDD plan (tests first)
1. `normalize_fr`: table tests: case (`É`→`é`), ligature (`sœur`=`soeur`), `’`→`'`, elision split, hyphen split, « » and NBSP/U+202F before `?`, NFD input = NFC input, accents kept (`où`≠`ou`), digits untouched, empty/whitespace-only → `[]`, idempotence (`n(join(n(x))) == n(x)`).
2. `edits`/`score`: known Levenshtein cases (sub/ins/del, empty ref, empty hyp), corpus aggregation Σ/Σ ≠ mean of ratios, missing-clip reporting, ids from `<id>.f32` paths. Regression: `--norm plain/whisper` results on a tiny fixture equal current output.
3. `bootstrap`: deterministic with seed; all-zero errors → CI [0,0]; identical runs → paired diff CI [0,0]; cluster bootstrap with one cluster per utt == utterance bootstrap; CI contains point estimate.
4. Loaders: synthetic fixtures built in the test (tiny tar with a TSV + generated MP3/WAV; tiny parquet via pyarrow) → correct `refs.json`, 16 kHz float32, `--limit`. No real data in tests.
Coverage ≥90 % on the pure modules (coverage.py, local).

### Doable now, before the FR model
- All of §4 TDD items (pure code).
- CIs for existing EN results: `wer.py --ci` on committed `benchmarks/wer/*.tsv` (needs LibriSpeech refs: `get_librispeech.py`, 346 MB) → checks the scorer reproduces 4.34 / 10.26 % exactly (regression gate), paired greedy vs beam4.
- Plumbing smoke on French audio with the EN model: `get_mls.py --split dev --limit 50`, `run_wer.sh` → WER meaningless (~EN on FR), but proves decode/resample/IO end to end.
- Normalizer design on **dev refs only** (MLS dev, CV dev) to see what characters occur; no test peeking.

## 5. Open questions

For Jason:
- Q1 Elision tokenization: split (`l'` `homme`) or keep (`l'homme`)? Proposal: split, document; report CER too.
- Q2 Accent-insensitive WER as extra column: yes/no? Proposal: no (keep it lean), CER covers it partly.
- Q4 CV hyps in a public repo: OK under MDC "not re-share"? Proposal: commit hyps only; or only aggregates for CV.
- Q5 CV is 30.65 GB to download for ~1 GB used: accept, or MLS only first and CV later?
- Q7 Code style: upstream style (long single-file scripts) vs our <20-line functions rule. Proposal: follow upstream in their repo, small pure functions where tests need them.

For the upstream author:
- Q3 Does the FR model output digits, case, punctuation? Its tokenizer vocab size (`PIEASR_VOCAB 650` is compile-time)?
- Q6 Python unit tests + a CI job in `host.yml`: welcome? Extra deps (pyarrow, scipy) acceptable in `tools/eval` only?
- Q8 Which CV version to pin (27.0 now)? MLS via HF Opus parquet OK, or FLAC wanted?
- Q9 Baseline: Kroko FR as released (sherpa-onnx) WER on the same sets, as for EN, so the 2/4-bit cost is shown? Who runs it?
- Q10 FR model licence (Banafo non-commercial clause?) — already in issue #1; affects publishing numbers only marginally but matters for the model card.
- Q11 Normalizer: OK to add `--norm fr` as new default for FR, keep `whisper` for EN?

## Sources
- MDC catalog (licence, size, date): `https://mozilladatacollective.com/api/datasets?q=Common%20Voice%20Scripted%20Speech%20French`, MCP `fetch` `cmu5kub4600pkmh078n7n5ogl`; agreement strings from the dataset page HTML; [MDC Terms](https://mozilladatacollective.com/terms); [MDC llms.txt](https://mozilladatacollective.com/llms.txt) (API limits, terms acceptance in web UI); CV 25.0 FR datasheet figures via [MDC page](https://datacollective.mozillafoundation.org/datasets/cmn5zugst00w3nv07upovf2bg) (search snippet, page needs JS).
- [OpenSLR 94 (MLS)](https://www.openslr.org/94/): CC BY 4.0, archive sizes, citation.
- [HF facebook/multilingual_librispeech](https://huggingface.co/datasets/facebook/multilingual_librispeech): licence, split sizes; HF API (gated false, revision `2e83e61823b4c47dcbcb1980bb88601274127609`, file sizes); datasets-server first-rows (transcript style, `.opus`).
- PyPI JSON: whisper-normalizer MIT, soundfile BSD-3, pyarrow Apache-2.0, soxr LGPL-2.1+, jiwer Apache-2.0.

## Decisions (Jason, 2026-11-30)

- Datasets: MLS FR first, Common Voice FR later.
- Elisions: split (`l'` `homme`).
- Accent-insensitive WER: yes, as an extra column.
- Code style in the upstream repo: follow upstream's style.
- Questions for upstream: wait until the French model is published; kept in `docs/upstream-questions-fr.md`.
