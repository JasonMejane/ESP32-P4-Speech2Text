// SPDX-License-Identifier: Apache-2.0
// The status LED's colour for each state. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstdint>
#include "state_machine.hpp"

namespace dictation {

struct Rgb {
    uint8_t r = 0, g = 0, b = 0;
};

constexpr uint32_t BREATH_MS = 2000; // one breath, in Booting
constexpr uint32_t BLINK_MS = 500;   // on, then as long off, in Error

Rgb led_colour(State state, uint32_t now_ms);

} // namespace dictation
