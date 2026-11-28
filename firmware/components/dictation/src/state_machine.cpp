// SPDX-License-Identifier: Apache-2.0
#include "state_machine.hpp"

namespace dictation {

Action StateMachine::settle()
{
    if (in_press()) {
        if (host_ && !failed_)
            return Action::None;
        aborting_ = true;
        state_ = State::Error;
        return Action::AbortPress;
    }
    if (failed_)
        state_ = State::Error;
    else if (!is_booted())
        state_ = State::Booting;
    else
        state_ = host_ && !aborting_ ? State::Ready : State::Error;
    return Action::None;
}

Action StateMachine::model_loaded()
{
    model_ = true;
    return settle();
}

Action StateMachine::mic_ready()
{
    mic_ = true;
    return settle();
}

Action StateMachine::model_failed()
{
    failed_ = true;
    return settle();
}

Action StateMachine::host_ready(bool ready)
{
    host_ = ready;
    return settle();
}

Action StateMachine::pressed(uint32_t now_ms)
{
    if (state_ != State::Ready)
        return Action::None;
    press_at_ = now_ms;
    state_ = State::Listening;
    return Action::StartListening;
}

Action StateMachine::released()
{
    if (state_ != State::Listening)
        return Action::None;
    state_ = State::Finishing;
    return Action::StopListening;
}

Action StateMachine::tick(uint32_t now_ms)
{
    if (state_ == State::Listening && now_ms - press_at_ >= PRESS_CAP_MS)
        return released();
    return Action::None;
}

Action StateMachine::finished(bool any_text)
{
    if (aborting_) {
        aborting_ = false;
        return settle();
    }
    if (state_ != State::Finishing)
        return Action::None;
    state_ = State::Ready; // the Host and the Model are there: losing one aborts the Press
    return any_text ? Action::TypeTrailingSpace : Action::None;
}

} // namespace dictation
