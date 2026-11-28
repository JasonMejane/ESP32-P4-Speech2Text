// SPDX-License-Identifier: Apache-2.0
// Stands in for the Model in step 2 (no SD card, no microphone): "loads" in 3 s, its microphone ready at once, and
// each Press types "press N" once finished. A Press shorter than 1 s types nothing, to show that an empty Press gets
// no Trailing Space.
#pragma once

#include "recogniser.hpp"
#include "text_sink.hpp"

namespace dictation {

class StandInRecogniser final : public Recogniser {
public:
    static constexpr uint32_t LOAD_MS = 3000;
    static constexpr uint32_t FINISH_MS = 2000; // the Model's word-finalisation delay (spec, section 3)
    static constexpr uint32_t EMPTY_MS = 1000;  // a shorter Press "hears" nothing

    StandInRecogniser(TextSink &sink, uint32_t boot_ms) : sink_(sink), boot_ms_(boot_ms) {}

    void start(uint32_t now_ms) override;
    void stop(uint32_t now_ms) override;
    void abort(uint32_t now_ms) override;
    RecogniserEvent poll(uint32_t now_ms) override;
    bool any_text() const override { return any_text_; }

private:
    void stop_after(uint32_t now_ms, uint32_t finish_ms);
    RecogniserEvent watch_load(uint32_t now_ms);
    RecogniserEvent report_mic_ready();
    RecogniserEvent watch_press(uint32_t now_ms);
    RecogniserEvent finish_press();

    TextSink &sink_;
    const uint32_t boot_ms_;
    uint32_t presses_ = 0;
    uint32_t started_ms_ = 0, stopped_ms_ = 0;
    uint32_t finish_ms_ = 0; // from stopped_ms_
    bool loaded_ = false, mic_ready_ = false, stopping_ = false, aborted_ = false, any_text_ = false;
};

} // namespace dictation
