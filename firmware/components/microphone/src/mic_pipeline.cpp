// SPDX-License-Identifier: Apache-2.0
#include "mic_pipeline.hpp"
#include <algorithm>
#include "mic_samples.hpp"

namespace microphone {

MicPipeline::MicPipeline(uint32_t sample_rate_hz)
    : dc_blocker_(DC_CUTOFF_HZ, static_cast<float>(sample_rate_hz)),
      discard_remaining_(sample_rate_hz * STARTUP_DISCARD_MS / 1000)
{
}

size_t MicPipeline::convert(const int32_t *slots, int16_t *pcm, size_t count)
{
    const size_t dropped = take_discard(count);
    for (size_t index = 0; index < dropped; index++)
        dc_blocker_.filter(slots[index] >> 8);
    for (size_t index = dropped; index < count; index++)
        pcm[index - dropped] = scale_sample24(dc_blocker_.filter(slots[index] >> 8));
    return count - dropped;
}

size_t MicPipeline::take_discard(size_t count)
{
    const auto dropped = static_cast<uint32_t>(std::min<size_t>(count, discard_remaining_));
    discard_remaining_ -= dropped;
    return dropped;
}

} // namespace microphone
