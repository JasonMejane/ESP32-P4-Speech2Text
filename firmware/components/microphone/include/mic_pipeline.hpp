// SPDX-License-Identifier: Apache-2.0
// The I2S slots to the recogniser's PCM: DC removed, the start-up burst dropped, then MIC_GAIN. No ESP-IDF here.
#pragma once

#include <cstddef>
#include <cstdint>
#include "dc_blocker.hpp"

namespace microphone {

constexpr float DC_CUTOFF_HZ = 60;
// The MS3625 hits full scale for a while after the clock starts: 500 ms still left clipped samples
constexpr uint32_t STARTUP_DISCARD_MS = 1000;

class MicPipeline {
public:
    explicit MicPipeline(uint32_t sample_rate_hz);
    // Returns how many samples it wrote to pcm, at most count. The dropped ones still settle the filter.
    size_t convert(const int32_t *slots, int16_t *pcm, size_t count);
    bool is_ready() const { return discard_remaining_ == 0; } // the start-up discard done

private:
    size_t take_discard(size_t count); // how many leading samples of the next count to drop

    DcBlocker dc_blocker_;
    uint32_t discard_remaining_;
};

} // namespace microphone
