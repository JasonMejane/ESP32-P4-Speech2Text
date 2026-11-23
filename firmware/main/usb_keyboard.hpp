// SPDX-License-Identifier: Apache-2.0
// The HID keyboard on the full-speed USB pads (D+ G27, D- G26).
#pragma once

#include "text_typer.hpp"

class UsbKeyboard final : public keyboard::KeyboardPort {
public:
    bool start();       // once
    bool ready() const; // the Host has set up the keyboard, and is not asleep

    bool send(uint8_t modifiers, uint8_t usage) override;
    bool caps_lock() const override;
    void wait_ms(uint32_t ms) override;
    void skipped(char32_t c) override;
};
