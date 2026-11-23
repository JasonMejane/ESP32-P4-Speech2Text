// SPDX-License-Identifier: Apache-2.0
// The microphone's level over a window, to tune MIC_GAIN on the board. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstddef>
#include <cstdint>

namespace microphone {

constexpr float SILENCE_DBFS = -120.0f;

struct Level {
    float rms_dbfs = SILENCE_DBFS;
    float peak_dbfs = SILENCE_DBFS;
    uint32_t clipped = 0; // samples at full scale
};

class LevelMeter {
public:
    static constexpr uint32_t ONE_SECOND = 16000;

    explicit LevelMeter(uint32_t window = ONE_SECOND) : window_(window) {}

    bool add(const int16_t *pcm, size_t count); // true: a window has just completed, level() is new
    Level level() const { return level_; }      // the last full window's

private:
    void measure(int16_t sample);
    void publish();

    const uint32_t window_;
    uint32_t count_ = 0;
    uint32_t peak_ = 0;
    uint32_t clipped_ = 0;
    double sum_squares_ = 0;
    Level level_;
};

} // namespace microphone
