// SPDX-License-Identifier: Apache-2.0
#include "utf8.hpp"

#include <cstdint>

namespace keyboard {

char32_t next_code_point(std::string_view text, size_t &pos)
{
    const uint8_t lead = text[pos++];
    if (lead < 0x80)
        return lead;
    int more;
    char32_t c, smallest; // below it: an overlong form
    if (lead >> 5 == 0x06) {
        more = 1, c = lead & 0x1f, smallest = 0x80;
    } else if (lead >> 4 == 0x0e) {
        more = 2, c = lead & 0x0f, smallest = 0x800;
    } else if (lead >> 3 == 0x1e) {
        more = 3, c = lead & 0x07, smallest = 0x10000;
    } else {
        return REPLACEMENT;
    }
    size_t p = pos;
    for (int i = 0; i < more; i++, p++) {
        if (p >= text.size() || (static_cast<uint8_t>(text[p]) & 0xc0) != 0x80)
            return REPLACEMENT;
        c = c << 6 | (static_cast<uint8_t>(text[p]) & 0x3f);
    }
    if (c < smallest || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
        return REPLACEMENT;
    pos = p;
    return c;
}

} // namespace keyboard
