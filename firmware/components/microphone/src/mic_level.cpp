// SPDX-License-Identifier: Apache-2.0
#include "mic_level.hpp"
#include <cmath>
#include <cstdlib>

namespace microphone {

constexpr double FULL_SCALE = 32768.0;
constexpr uint32_t CLIPPING = 32767;

static float to_dbfs(double amplitude)
{
    if (amplitude <= 0)
        return SILENCE_DBFS;
    return static_cast<float>(20 * std::log10(amplitude / FULL_SCALE));
}

bool LevelMeter::add(const int16_t *pcm, size_t count)
{
    bool completed = false;
    for (size_t index = 0; index < count; index++) {
        measure(pcm[index]);
        if (count_ == window_) {
            publish();
            completed = true;
        }
    }
    return completed;
}

void LevelMeter::measure(int16_t sample)
{
    const uint32_t magnitude = static_cast<uint32_t>(std::abs(static_cast<int32_t>(sample)));
    sum_squares_ += static_cast<double>(magnitude) * magnitude;
    peak_ = magnitude > peak_ ? magnitude : peak_;
    clipped_ += magnitude >= CLIPPING;
    count_++;
}

void LevelMeter::publish()
{
    level_.rms_dbfs = to_dbfs(std::sqrt(sum_squares_ / count_));
    level_.peak_dbfs = to_dbfs(peak_);
    level_.clipped = clipped_;
    count_ = peak_ = clipped_ = 0;
    sum_squares_ = 0;
}

} // namespace microphone
