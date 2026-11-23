// SPDX-License-Identifier: Apache-2.0
// Text to HID keyboard reports. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstdint>
#include <string_view>
#include "keyboard_layout.hpp"
#include "text_sink.hpp"

namespace keyboard {

// The USB keyboard, as the typer sees it.
class KeyboardPort {
public:
    virtual ~KeyboardPort() = default;
    virtual bool send(uint8_t modifiers, uint8_t usage) = 0; // one report; usage 0: no key. false: the Host is gone
    virtual bool caps_lock() const = 0;                      // the Host's CapsLock LED
    virtual void wait_ms(uint32_t ms) = 0;
    virtual void skipped(char32_t c) = 0;                    // the layout cannot type c
};

class TextTyper : public TextSink {
public:
    static constexpr uint32_t DEFAULT_REPORT_DELAY_MS = 5;

    TextTyper(const KeyboardLayout &layout, KeyboardPort &port, uint32_t report_delay_ms = DEFAULT_REPORT_DELAY_MS)
        : layout_(layout), port_(port), delay_ms_(report_delay_ms) {}

    bool type(std::string_view utf8) override;

private:
    bool report(uint8_t modifiers, uint8_t usage);

    const KeyboardLayout &layout_;
    KeyboardPort &port_;
    const uint32_t delay_ms_;
};

} // namespace keyboard
