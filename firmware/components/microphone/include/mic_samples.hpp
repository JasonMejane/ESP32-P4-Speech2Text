// SPDX-License-Identifier: Apache-2.0
// The I2S microphone's samples into the recogniser's 16-bit PCM. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstddef>
#include <cstdint>

namespace microphone {

// +12 dB: the MS3625's level is not measured yet (spec, section 9); tune it on the board
constexpr int32_t MIC_GAIN = 4;
static_assert(MIC_GAIN > 0 && MIC_GAIN <= 256, "a 24-bit sample times the gain must fit in 32 bits");

// One 24-bit sample, MSB-aligned in its 32-bit I2S slot (the low byte unused), to 16 bits with MIC_GAIN, saturated
int16_t convert_sample(int32_t slot);
void convert_samples(const int32_t *slots, int16_t *pcm, size_t count);

} // namespace microphone
