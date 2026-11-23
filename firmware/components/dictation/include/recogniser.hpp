// SPDX-License-Identifier: Apache-2.0
// The recogniser as the device's main loop drives it: the Model, or the step 2 stand-in (Kconfig). No ESP-IDF here.
#pragma once

#include <cstdint>
#include "recogniser_watch.hpp"

namespace dictation {

class Recogniser {
public:
    virtual ~Recogniser() = default;
    virtual void start(uint32_t now_ms) = 0; // Action::StartListening
    virtual void stop(uint32_t now_ms) = 0;  // Action::StopListening
    virtual void abort(uint32_t now_ms) = 0; // Action::AbortPress: nothing more typed; PressFinished still comes
    virtual RecogniserEvent poll(uint32_t now_ms) = 0; // often: types the new final words; one event at a time
    virtual bool any_text() const = 0;                 // something was typed in this Press
};

} // namespace dictation
