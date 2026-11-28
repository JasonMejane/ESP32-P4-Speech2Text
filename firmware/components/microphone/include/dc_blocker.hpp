// SPDX-License-Identifier: Apache-2.0
// The microphone's DC offset removed: a first-order high-pass, y[n] = x[n] - x[n-1] + R * y[n-1]. No ESP-IDF here.
#pragma once

#include <cstdint>

namespace microphone {

// Float: the P4's FPU makes it as cheap as fixed point; its 24-bit mantissa keeps the error well under a 16-bit LSB
// (measured up to 2 LSB24, a 16-bit LSB being 64 of them at MIC_GAIN 4).
class DcBlocker {
public:
    DcBlocker(float cutoff_hz, float sample_rate_hz);
    int32_t filter(int32_t sample24); // the output clamped to 24 bits: a full-scale step overshoots

private:
    float pole_;
    float previous_input_ = 0;
    float previous_output_ = 0;
};

} // namespace microphone
