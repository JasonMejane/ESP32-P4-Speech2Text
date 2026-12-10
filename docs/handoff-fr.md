# Handoff: French support (updated 2026-12-10)

Start here to resume French support. It's outside the v0 scope (`spec-v0.md:21` says no French), so update the spec when it becomes a version.

**Rule for upstream (esp32-pie-asr) commits:** follow upstream's commit conventions (author jmejane, a single plain commit). Jason always pushes.

**Rules for upstream (esp32-pie-asr) code.** In that repo they override our global CLAUDE.md:
- Follow his repo's conventions: same code style, same test style, same comment style and density (not less, not more).
- Add a French test only where an English counterpart exists to mirror. No other new tests.
- Before Jason pushes: squash the PR branch into a single commit (squash-merge may be disabled upstream).

## Agreed plan with upstream (Billal, Hugging Face discussion)

Tracking issue: [BoumedineBillal/esp32-pie-asr#1](https://github.com/BoumedineBillal/esp32-pie-asr/issues/1), "French Kroko support", opened by Jason.

1. **Billal:** converts French Kroko to KRK1, publishes it on Hugging Face with its activation tables. His quantization pipeline stays private.
2. **Jason, PR 1:** firmware loads the activation tables from the model file (one firmware, several languages). **Wait for step 1**, to follow his format.
3. **Jason, PR 2 (separate):** French WER on MLS FR, then Common Voice FR.

## State (2026-12-10)

- PR 2 and PR 3 merged upstream (#3, #4); upstream/main now `813ea1b`. Their worktrees and local branches are removed.
- PR 4, voice_control in French, is ready to push. Branch `french-voice-control`, commit `c834dd8` on `813ea1b`, worktree `../pieasr-worktrees/french-voice-control`, backup `french-voice-control-presquash` (`026a274`, without the last comment fix). 1 review round, no critical or major issues; not tested on hardware. Design and decisions: [pr4-fr-voice-control-design.md](pr4-fr-voice-control-design.md), state: [pr4-fr-voice-control-state.md](pr4-fr-voice-control-state.md), PR text: [pr4-fr-voice-control-pr-description.md](pr4-fr-voice-control-pr-description.md). Jason pushes:
  ```sh
  cd ../pieasr-worktrees/french-voice-control
  git push -u origin french-voice-control
  gh pr create -R BoumedineBillal/esp32-pie-asr --base main --head JasonMejane:french-voice-control \
    --title "French voice_control: Voice control tile disabled (English only)" \
    --body-file <repo>/docs/pr4-fr-voice-control-pr-description.md
  ```
- Next: Common Voice FR incl. Quebec (separate WER PR; MDC download, speakers file needed for speaker CIs).
- Leftovers for Jason: delete the merged fork branches `origin/french-wer`, `origin/french-golden`, `origin/french-build`. Local `french-build` worktree and branches removed 2026-12-10 (the external drive is the same disk as the repo, now mounted by its serial). `../pieasr-worktrees/venv-fr-wer` (481 MB) kept for Common Voice FR. Keep podman `docker.io/espressif/idf:v6.1` (8.6 GB) until PR 4 is merged.

## State (2026-12-08)

- **PR 1 merged** upstream ([#2](https://github.com/BoumedineBillal/esp32-pie-asr/pull/2), merge `12a6aa4`; upstream/main now `1687a66`). Billal tested it on his P4X (release, flash page, FR on board, EN unchanged). The rest continues in #1: voice_control in French, French golden test, French normalizer/WER.
- Ready to push (fork branches off upstream/main `1687a66`, worktrees in `../pieasr-worktrees/`; 2 review rounds each; Jason pushes):
  - PR 2 French WER, branch `french-wer`, commit `077d24b`: MLS FR test beam4 8.44 % [8.17, 8.73] (clips), greedy 8.59 %. State: [pr2-fr-wer-state.md](pr2-fr-wer-state.md), PR text: [pr2-fr-wer-pr-description.md](pr2-fr-wer-pr-description.md). Unit tests live in our repo: `tools/fr-wer-tests/`.
  - PR 3 French golden test, branch `french-golden`, commit `8b703a1` (8 FLEURS dev clips). State: [pr3-fr-golden-state.md](pr3-fr-golden-state.md), PR text: [pr3-fr-golden-pr-description.md](pr3-fr-golden-pr-description.md).
  - PR 2 and PR 3 both edit the README credits, so whichever merges second needs a trivial rebase.
- Next: PR 4, voice_control in French (tile disabled, "English only"), which we assume is wanted. Then Common Voice FR incl. Quebec (separate WER PR; MDC download, speakers file needed for speaker CIs).
- Leftovers for Jason: fork `main` still at `68fcf81` (sync: `gh repo sync JasonMejane/esp32-pie-asr`); fork branch `origin/french-build` can be deleted; local `french-build`, `french-build-presquash` and the `french-build` worktree on the external drive (prune when the drive is mounted).

## State (2026-12-06)

- Billal answered on #1 (2026-12): French model on HF `BoumedineBillal/esp32-pie-asr-kroko-fr` rev `661c3606`; compile-time language switch (`PIEASR_LANG`), not tables in KRK1 (spike C design dropped). Licence: his card says CC-BY-SA 4.0; our check: source `.onnx` same non-commercial situation as EN (unresolved, Jason chose to follow his repo).
- PR 1 done locally: fork branch `french-build` = 1 squashed commit `fd31754` on upstream/main `68fcf81`, worktree on the external drive (`pieasr-worktrees/french-build`; listed prunable when that drive is unmounted, don't prune), backup `french-build-presquash`. Design and state: [pr1-fr-build-design.md](pr1-fr-build-design.md); PR text: [pr1-fr-pr-description.md](pr1-fr-pr-description.md). 2 review rounds done. Not pushed (Jason pushes). Not tested on hardware.
- Asked Billal on #1 about the voice_control tile vs a live_transcriber-only French release, and about a French golden test. No answer yet.
- **Decision (Jason, 2026-12-08): don't wait; open PR 1 with the defaults** (French builds only `live_transcriber`, release/web flash it for French, `voice_control` untouched, no French golden test). Billal decides in review; either can be a follow-up commit. Steps:
  1. Only if Billal asks in review: apply his answers (Voice control tile, French golden test) on `french-build`, with the same rules (his conventions, tests only mirroring English ones), plus a review.
  2. Only if the branch changes: squash again into one commit: `git reset --soft upstream/main && git commit -m "French build: PIEASR_LANG=fr (tables, live_transcriber, scripts, web, CI)"`. Check: author jmejane, plain message.
  3. [pr1-fr-pr-description.md](pr1-fr-pr-description.md) Open points: updated 2026-12-08 (states the choice, offers the alternatives).
  4. Fetch `upstream`; if `main` moved, rebase `french-build` on it and rerun the host tests and firmware builds. Checked 2026-12-08: `main` still `68fcf81`, no rebase needed.
  5. Jason pushes and opens the PR:
     ```sh
     cd <repo>/third_party/esp32-pie-asr
     git push -u origin french-build
     gh pr create -R BoumedineBillal/esp32-pie-asr --base main --head JasonMejane:french-build \
       --title "French build: PIEASR_LANG=fr" \
       --body-file ../../docs/pr1-fr-pr-description.md
     ```
- Next: PR 2 (French WER: French normalizer, Common Voice FR incl. Quebec, MLS FR).
- Kept for builds: podman image `docker.io/espressif/idf:v6.1` (8.6 GB, used instead of a local ESP-IDF). Remove after PR 2: `podman rmi docker.io/espressif/idf:v6.1`.

## State at pause (2026-11-30)

- Step 1 wasn't done yet: nothing was published when we paused. Check issue #1 and his Hugging Face account first.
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
- **Our firmware, later:** it pins one model file, size and CRC (`asr_setup.cpp:11-13`), and it will need a list of known models and a language setting. Switching language needs a reboot (`pieasr_init` can't run twice).
