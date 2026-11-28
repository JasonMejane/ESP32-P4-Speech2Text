# convert_sample and convert_samples

Removed on 2026-11-28: superseded by `MicPipeline::convert` (DC blocker, start-up discard, then `scale_sample24`), so nothing called them.

- `convert-sample.patch`: `microphone::convert_sample(slot)`, one MSB-aligned 32-bit I2S slot to 16-bit PCM (`scale_sample24(slot >> 8)`); its tests' `expect()` pointed back at it.
- `convert-samples.patch`: `microphone::convert_samples(slots, pcm, count)`, a block, one `convert_sample` each; its two host tests (`a_block`, `an_empty_block`). Needs `convert-sample.patch` first.

## Restore

From the repo root, in this order:

```bash
git apply debug/convert-samples/convert-sample.patch
git apply debug/convert-samples/convert-samples.patch
cmake -S tests/host -B build/host && cmake --build build/host && ctest --test-dir build/host
```

Remove again, in reverse order: `git apply -R` `convert-samples.patch`, then `convert-sample.patch`.
