// SPDX-License-Identifier: Apache-2.0
#include "led_pattern.hpp"

namespace dictation {

constexpr uint8_t FULL = 96, DIM = 12, FAINT = 4, AMBER_GREEN = 40;

Rgb led_colour(State state, uint32_t now_ms)
{
    switch (state) {
    case State::Booting: {
        const uint32_t t = now_ms % BREATH_MS, half = BREATH_MS / 2;
        const uint32_t up = t <= half ? t : BREATH_MS - t; // 0 .. half
        return {0, 0, static_cast<uint8_t>(FAINT + (FULL - FAINT) * up / half)};
    }
    case State::Ready:
        return {0, DIM, 0};
    case State::Listening:
        return {FULL, 0, 0};
    case State::Finishing:
        return {FULL, AMBER_GREEN, 0};
    case State::Error:
        break;
    }
    return {static_cast<uint8_t>(now_ms / BLINK_MS % 2 ? 0 : FULL), 0, 0};
}

} // namespace dictation
