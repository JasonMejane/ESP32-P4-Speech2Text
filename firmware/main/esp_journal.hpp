// SPDX-License-Identifier: Apache-2.0
// The dictation logic's log lines, to ESP_LOG under the app's tag.
#pragma once

#include "journal.hpp"

class EspJournal : public dictation::Journal {
public:
    void info(const char *message) override;
    void warn(const char *message) override;
    void error(const char *message) override;
};
