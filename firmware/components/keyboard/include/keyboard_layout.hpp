// SPDX-License-Identifier: Apache-2.0
// Which key types a character on the Host. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstdint>
#include <optional>

namespace keyboard {

// HID modifier bits (boot keyboard report, byte 0)
constexpr uint8_t MOD_NONE = 0x00;
constexpr uint8_t MOD_LSHIFT = 0x02;
constexpr uint8_t MOD_RALT = 0x40; // AltGr

struct KeyPress {
    uint8_t usage = 0;     // HID usage ID, page 0x07
    uint8_t modifiers = 0; // MOD_*
    bool caps_sensitive = false; // CapsLock inverts Shift for this key
};

class KeyboardLayout {
public:
    virtual ~KeyboardLayout() = default;
    // The key for a Unicode code point, with CapsLock off; nullopt if the layout cannot type it.
    virtual std::optional<KeyPress> find(char32_t c) const = 0;
};

// Canadian Multilingual Standard: Windows KBDCAN (00011009), Linux xkb ca(multix)
const KeyboardLayout &cms_layout();

} // namespace keyboard
