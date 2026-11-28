// SPDX-License-Identifier: Apache-2.0
// The recogniser's state, as the state machine's events. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstdint>

namespace dictation {

// What the recogniser says now (asr::state(), asr::streams_done())
struct RecogniserStatus {
    bool loaded = false;        // the Model is in memory, ready for a Press
    bool failed = false;        // the Model cannot be used until a reboot
    bool mic_ready = false;     // the microphone's start-up discard done
    uint32_t streams_done = 0;  // grows when a stream has ended, all its words final
};

enum class RecogniserEvent {
    None,
    ModelLoaded,       // StateMachine::model_loaded()
    MicReady,          // StateMachine::mic_ready(); after ModelLoaded
    ModelFailed,       // StateMachine::model_failed()
    PressFinished,     // the last words typed, then StateMachine::finished()
    FinishingTimedOut, // the recogniser is stuck: StateMachine::model_failed()
    MicReadyTimedOut,  // the microphone never ready after ModelLoaded: StateMachine::model_failed()
    TypingFailed,      // nothing more is typed in this Press: StateMachine::host_ready(false), as the Host lost
};

class RecogniserWatch {
public:
    // The worst Finishing: the ring's 4.1 s of audio not yet computed plus the padded last chunk, about 5 chunks at
    // 971 ms (the golden clips' slowest), so about 5 s. Twice that.
    static constexpr uint32_t FINISHING_TIMEOUT_MS = 10000;
    // The microphone's 1 s start-up discard, with margin
    static constexpr uint32_t MIC_READY_TIMEOUT_MS = 5000;

    void started(uint32_t streams_done); // the recogniser was asked to start a Press
    void stopping(uint32_t now_ms);      // asked to stop it (released, Press Cap or aborted): the timeout starts
    RecogniserEvent poll(const RecogniserStatus &status, uint32_t now_ms); // often; one event at a time

private:
    RecogniserEvent report_failure(RecogniserEvent event);
    RecogniserEvent watch_start(const RecogniserStatus &status, uint32_t now_ms);
    RecogniserEvent watch_load(const RecogniserStatus &status, uint32_t now_ms);
    RecogniserEvent watch_mic(const RecogniserStatus &status, uint32_t now_ms);
    RecogniserEvent report_mic_ready();
    RecogniserEvent watch_press(const RecogniserStatus &status, uint32_t now_ms);
    RecogniserEvent watch_timeout(uint32_t now_ms);
    RecogniserEvent finish_press();

    bool loaded_ = false, mic_ready_ = false, failed_ = false;
    bool stopping_ = false;
    uint32_t streams_at_start_ = 0;
    uint32_t stopping_at_ = 0;
    uint32_t loaded_at_ = 0;
};

} // namespace dictation
