// SPDX-License-Identifier: Apache-2.0
// The device's states and the Press rules (spec, section 3; names in GLOSSARY.md). No ESP-IDF here: tested on the PC.
#pragma once

#include <cstdint>

namespace dictation {

enum class State { Booting, Ready, Listening, Finishing, Error };

// What the caller must do after an event
enum class Action {
    None,
    StartListening,    // a Press began: start the recogniser
    StopListening,     // the Press ended (released, or the Press Cap): let the recogniser finish
    TypeTrailingSpace, // the Transcript is complete
    AbortPress,        // stop the recogniser and type nothing more of this Press
};

class StateMachine {
public:
    static constexpr uint32_t PRESS_CAP_MS = 120000;

    State state() const { return state_; }

    Action model_loaded();
    Action mic_ready();           // the microphone's start-up discard done: a Press gets all its audio
    Action model_failed();        // missing, corrupt, no SD card, or the recogniser failed: until a reboot
    Action host_ready(bool ready); // the Host has set up the keyboard (false: unplugged or asleep)
    Action pressed(uint32_t now_ms);
    Action released();
    Action tick(uint32_t now_ms); // often: the Press Cap
    // The recogniser is idle again, and its text typed; any_text: something was typed in this Press. Also expected
    // after an AbortPress.
    Action finished(bool any_text);

private:
    Action settle(); // to Ready or Error, outside a Press
    bool in_press() const { return state_ == State::Listening || state_ == State::Finishing; }
    bool is_booted() const { return model_ && mic_; }

    State state_ = State::Booting;
    bool model_ = false, mic_ = false, failed_ = false, host_ = false;
    bool aborting_ = false; // aborted, and the recogniser not idle yet
    uint32_t press_at_ = 0;
};

} // namespace dictation
