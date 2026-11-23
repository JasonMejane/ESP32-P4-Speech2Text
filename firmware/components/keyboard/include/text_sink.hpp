// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string_view>

// Where a Transcript's text goes.
class TextSink {
public:
    virtual ~TextSink() = default;
    // false: the text could not all be delivered (the Host went away)
    virtual bool type(std::string_view utf8) = 0;
};
