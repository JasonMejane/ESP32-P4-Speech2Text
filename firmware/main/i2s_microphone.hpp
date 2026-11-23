// SPDX-License-Identifier: Apache-2.0
// The MS3625 I2S MEMS microphone (pins.hpp): 16 kHz mono, 24-bit samples into 16-bit PCM with MIC_GAIN. The service's
// asr::Microphone: open() once on the main task, read() on its audio task.
#pragma once

#include <cstdint>
#include "mic_level.hpp"

namespace i2s_microphone {

bool open();
// At most count samples, waiting at most timeout_ms; returns how many. Adds the samples the driver dropped to *lost.
int read(int16_t *pcm, int count, uint32_t *lost, uint32_t timeout_ms);
// The last full second's level; false before the first
bool last_level(microphone::Level &level);

} // namespace i2s_microphone
