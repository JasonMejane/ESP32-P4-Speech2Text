// SPDX-License-Identifier: Apache-2.0
#include "mic_samples.hpp"
#include <algorithm>

namespace microphone {

static int16_t saturate_to_pcm16(int32_t value)
{
    return static_cast<int16_t>(std::clamp<int32_t>(value, INT16_MIN, INT16_MAX));
}

int16_t convert_sample(int32_t slot)
{
    const int32_t sample24 = slot >> 8;
    return saturate_to_pcm16((sample24 * MIC_GAIN) >> 8);
}

void convert_samples(const int32_t *slots, int16_t *pcm, size_t count)
{
    for (size_t index = 0; index < count; index++)
        pcm[index] = convert_sample(slots[index]);
}

} // namespace microphone
