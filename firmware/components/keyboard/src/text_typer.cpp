// SPDX-License-Identifier: Apache-2.0
#include "text_typer.hpp"

#include "utf8.hpp"

namespace keyboard {

// typographic forms the Host's layout has no key for
static char32_t plain_form(char32_t c)
{
    switch (c) {
    case U'‘':
    case U'’':
        return U'\'';
    case U'“':
    case U'”':
        return U'"';
    case U'–':
    case U'—':
        return U'-';
    default:
        return c;
    }
}

bool TextTyper::report(uint8_t modifiers, uint8_t usage)
{
    if (!port_.send(modifiers, usage))
        return false;
    port_.wait_ms(delay_ms_);
    return true;
}

bool TextTyper::type(std::string_view utf8)
{
    for (size_t pos = 0; pos < utf8.size();) {
        const char32_t c = plain_form(next_code_point(utf8, pos));
        const auto key = layout_.find(c);
        if (!key) {
            port_.skipped(c);
            continue;
        }
        uint8_t modifiers = key->modifiers;
        if (key->caps_sensitive && port_.caps_lock())
            modifiers ^= MOD_LSHIFT;
        if (!report(modifiers, key->usage) || !report(MOD_NONE, 0))
            return false;
    }
    return true;
}

} // namespace keyboard
