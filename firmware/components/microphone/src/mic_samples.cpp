// SPDX-License-Identifier: Apache-2.0
#include "mic_samples.hpp"
#include <algorithm>

namespace microphone {

static int16_t saturate_to_pcm16(int32_t value)
{
    return static_cast<int16_t>(std::clamp<int32_t>(value, INT16_MIN, INT16_MAX));
}

int16_t scale_sample24(int32_t sample24) { return saturate_to_pcm16((sample24 * MIC_GAIN) >> 8); }

} // namespace microphone
