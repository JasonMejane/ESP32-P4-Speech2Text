// SPDX-License-Identifier: Apache-2.0
// Canadian Multilingual Standard. Our own table: the keys that give the same character on Windows (KBDCAN, checked
// against kbdlayout.info) and Linux (xkb ca(multix), checked by tests/host/test_cms_xkb.cpp). No dead keys: '^' and '`'
// need them, and '~' is a dead key on Windows only.
#include "keyboard_layout.hpp"

namespace keyboard {
namespace {

struct Entry {
    char32_t c;
    KeyPress key;
};

constexpr Entry plain(char32_t c, uint8_t usage) { return {c, {usage, MOD_NONE, false}}; }
constexpr Entry shift(char32_t c, uint8_t usage) { return {c, {usage, MOD_LSHIFT, false}}; }
constexpr Entry altgr(char32_t c, uint8_t usage) { return {c, {usage, MOD_RALT, false}}; }
constexpr Entry lower(char32_t c, uint8_t usage) { return {c, {usage, MOD_NONE, true}}; }
constexpr Entry upper(char32_t c, uint8_t usage) { return {c, {usage, MOD_LSHIFT, true}}; }

constexpr Entry TABLE[] = {
    plain(U' ', 0x2c),
    plain(U'1', 0x1e), shift(U'!', 0x1e),
    plain(U'2', 0x1f), shift(U'@', 0x1f),
    plain(U'3', 0x20), shift(U'#', 0x20),
    plain(U'4', 0x21), shift(U'$', 0x21),
    plain(U'5', 0x22), shift(U'%', 0x22),
    plain(U'6', 0x23), shift(U'?', 0x23),
    plain(U'7', 0x24), shift(U'&', 0x24), altgr(U'{', 0x24),
    plain(U'8', 0x25), shift(U'*', 0x25), altgr(U'}', 0x25),
    plain(U'9', 0x26), shift(U'(', 0x26), altgr(U'[', 0x26),
    plain(U'0', 0x27), shift(U')', 0x27), altgr(U']', 0x27),
    plain(U'-', 0x2d), shift(U'_', 0x2d),
    plain(U'=', 0x2e), shift(U'+', 0x2e),
    plain(U'/', 0x35), shift(U'\\', 0x35), altgr(U'|', 0x35),
    plain(U';', 0x33), shift(U':', 0x33),
    plain(U',', 0x36), shift(U'\'', 0x36), altgr(U'<', 0x36),
    plain(U'.', 0x37), shift(U'"', 0x37), altgr(U'>', 0x37),
    lower(U'é', 0x38), upper(U'É', 0x38), // e acute
    lower(U'è', 0x34), upper(U'È', 0x34), // e grave
    lower(U'à', 0x31), upper(U'À', 0x31), // a grave
    lower(U'ç', 0x30), upper(U'Ç', 0x30), // c cedilla
    lower(U'ù', 0x64), upper(U'Ù', 0x64), // u grave
};

class CmsLayout final : public KeyboardLayout {
public:
    std::optional<KeyPress> find(char32_t c) const override
    {
        if (c >= U'a' && c <= U'z') // QWERTY, as HID's own order
            return KeyPress{static_cast<uint8_t>(0x04 + (c - U'a')), MOD_NONE, true};
        if (c >= U'A' && c <= U'Z')
            return KeyPress{static_cast<uint8_t>(0x04 + (c - U'A')), MOD_LSHIFT, true};
        for (const Entry &e : TABLE)
            if (e.c == c)
                return e.key;
        return std::nullopt;
    }
};

} // namespace

const KeyboardLayout &cms_layout()
{
    static const CmsLayout layout;
    return layout;
}

} // namespace keyboard
