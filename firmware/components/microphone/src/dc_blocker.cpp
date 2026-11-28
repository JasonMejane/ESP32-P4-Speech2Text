// SPDX-License-Identifier: Apache-2.0
#include "dc_blocker.hpp"
#include <algorithm>
#include <cmath>

namespace microphone {

namespace {

constexpr float INT24_MAX = 0x7fffff;
constexpr float INT24_MIN = -0x800000;
constexpr float PI = 3.14159265f;

} // namespace

DcBlocker::DcBlocker(float cutoff_hz, float sample_rate_hz) : pole_(1 - 2 * PI * cutoff_hz / sample_rate_hz) {}

int32_t DcBlocker::filter(int32_t sample24)
{
    const auto input = static_cast<float>(sample24);
    previous_output_ = input - previous_input_ + pole_ * previous_output_;
    previous_input_ = input;
    return static_cast<int32_t>(std::lrint(std::clamp(previous_output_, INT24_MIN, INT24_MAX)));
}

} // namespace microphone
