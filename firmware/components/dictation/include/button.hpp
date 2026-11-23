// SPDX-License-Identifier: Apache-2.0
// The Push-to-Talk Button's debouncing. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstdint>

namespace dictation {

enum class Edge { None, Pressed, Released };

// An edge is reported once the level has been steady for debounce_ms. Held at the first sample: that counts as already
// down, so it gives no Pressed. Times are milliseconds and may wrap.
class Button {
public:
    static constexpr uint32_t DEFAULT_DEBOUNCE_MS = 20;

    explicit Button(uint32_t debounce_ms = DEFAULT_DEBOUNCE_MS) : debounce_ms_(debounce_ms) {}
    Edge sample(bool down, uint32_t now_ms);

private:
    const uint32_t debounce_ms_;
    bool started_ = false;
    bool stable_ = false; // the level last reported
    bool last_ = false;   // the level last sampled
    uint32_t since_ = 0;  // when last_ began
};

} // namespace dictation
