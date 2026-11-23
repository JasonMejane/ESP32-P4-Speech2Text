// SPDX-License-Identifier: Apache-2.0
// Where the dictation logic's log lines go (ESP_LOG on the device). No ESP-IDF here.
#pragma once

namespace dictation {

class Journal {
public:
    virtual ~Journal() = default;
    virtual void info(const char *message) = 0;
    virtual void warn(const char *message) = 0;
    virtual void error(const char *message) = 0;
};

} // namespace dictation
