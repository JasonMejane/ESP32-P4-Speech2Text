// SPDX-License-Identifier: Apache-2.0
// The MS3625 I2S MEMS microphone (pins.hpp): 16 kHz mono, 24-bit samples into 16-bit PCM through MicPipeline (a DC
// blocker, a 1 s start-up discard, MIC_GAIN). The service's asr::Microphone: open() once on the main task, read() on
// its audio task.
#pragma once

#include <cstdint>

namespace i2s_microphone {

bool open();
// At most count samples, waiting at most timeout_ms; returns how many: 0 during the start-up discard. Adds the
// samples the driver dropped to *lost.
int read(int16_t *pcm, int count, uint32_t *lost, uint32_t timeout_ms);
bool is_ready(); // the start-up discard done; any task
} // namespace i2s_microphone
