// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>
#include <string_view>

namespace keyboard {

constexpr char32_t REPLACEMENT = 0xFFFD;

// The code point at text[pos], and pos moved past it. Malformed input: REPLACEMENT, and pos moved by one byte.
char32_t next_code_point(std::string_view text, size_t &pos);

} // namespace keyboard
