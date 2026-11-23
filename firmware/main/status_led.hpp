// SPDX-License-Identifier: Apache-2.0
// The WS2812 status LED, through the RMT peripheral.
#pragma once

#include "led_pattern.hpp"

class StatusLed {
public:
    bool start();                  // once
    void show(dictation::Rgb c);   // sends only when the colour changes

private:
    void *strip_ = nullptr; // led_strip_handle_t
    dictation::Rgb shown_{};
    bool any_ = false;
};
