# Handoff: French support (paused 2026-11-30)

Start here to resume French support. Outside v0 scope (`spec-v0.md:21` says no French); update the spec when it becomes a version.

## Agreed plan with upstream (Billal, Hugging Face discussion)

Tracking issue: [BoumedineBillal/esp32-pie-asr#1](https://github.com/BoumedineBillal/esp32-pie-asr/issues/1), "French Kroko support", opened by Jason.

1. **Billal:** converts French Kroko to KRK1, publishes it on Hugging Face with its activation tables. His quantization pipeline stays private.
2. **Jason, PR 1:** firmware loads the activation tables from the model file (one firmware, several languages). **Wait for step 1**, to follow his format.
3. **Jason, PR 2 (separate):** French WER on MLS FR, then Common Voice FR.

## State

- Step 1 not done yet: nothing published at pause time. Check issue #1 and his Hugging Face account first.
- Spike C (activation tables, KRK1 format, seam, candidate designs, tests): [spikes/spike-c-activation-tables.md](spikes/spike-c-activation-tables.md). Recommended design, pending his format: f32 `calib.*` entries in the KRK1 file, version 3, compiled tables kept as fallback.
- Spike D (French WER harness design, dataset licences, protocol): [spikes/spike-d-fr-wer-harness.md](spikes/spike-d-fr-wer-harness.md). Jason's decisions are at its end.
- Questions for Billal: [upstream-questions-fr.md](upstream-questions-fr.md). **Post only after step 1**, dropping those his release answers.
- Local tooling (not published) already writes KRK1 and has French tables. Use it only to check his format.

## Next steps

- **Now, not blocked (proposed, not started, needs Jason's go):** WER PR 2 groundwork on a new fork branch off upstream `main` (never `m5stamp`):
  - French normalizer, scorer with bootstrap confidence intervals, MLS FR loader; tests first.
  - Confidence intervals on the EN results; check the scorer reproduces 4.34 % / 10.26 %.
  - Smoke run on ~50 MLS dev clips with the EN model.
  - Adversarial review afterwards.
- **After step 1:** re-check the questions file, post the remaining questions on #1, then PR 1 (activation tables loader), tests first.
- **Our firmware, later:** it pins one model file, size and CRC (`asr_setup.cpp:11-13`); it needs a list of known models and a language setting. Switching language needs a reboot (`pieasr_init` can't run twice).
