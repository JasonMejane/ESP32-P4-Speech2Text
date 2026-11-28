// SPDX-License-Identifier: Apache-2.0
#include "dictation_controller.hpp"

namespace dictation {

void DictationController::step(bool host_ready, bool button_down, uint32_t now_ms)
{
    update_host(host_ready, now_ms);
    update_button(button_down, now_ms);
    run_action(machine_.tick(now_ms), now_ms);
    poll_recogniser(now_ms);
}

void DictationController::fake_model_failure(uint32_t now_ms)
{
    fail_model("Model failure (faked): Error until reboot", now_ms);
}

void DictationController::update_host(bool ready, uint32_t now_ms)
{
    if (ready == host_ready_)
        return;
    host_ready_ = ready;
    journal_.info(ready ? "Host keyboard: ready" : "Host keyboard: not ready");
    run_action(machine_.host_ready(ready), now_ms);
}

void DictationController::update_button(bool down, uint32_t now_ms)
{
    const Edge edge = button_.sample(down, now_ms);
    if (edge == Edge::Pressed)
        return press(now_ms);
    if (edge == Edge::Released)
        release(now_ms);
}

void DictationController::press(uint32_t now_ms)
{
    journal_.info("button down");
    run_action(machine_.pressed(now_ms), now_ms);
}

void DictationController::release(uint32_t now_ms)
{
    journal_.info("button up");
    run_action(machine_.released(), now_ms);
}

void DictationController::poll_recogniser(uint32_t now_ms)
{
    const RecogniserEvent event = recogniser_.poll(now_ms);
    if (event != RecogniserEvent::None)
        handle_event(event, now_ms);
}

void DictationController::handle_event(RecogniserEvent event, uint32_t now_ms)
{
    switch (event) {
    case RecogniserEvent::ModelLoaded:
        journal_.info("Model loaded");
        return run_action(machine_.model_loaded(), now_ms);
    case RecogniserEvent::ModelFailed:
        return fail_model("the Model failed: Error until reboot", now_ms);
    case RecogniserEvent::FinishingTimedOut:
        return fail_model("Finishing timed out: Error until reboot", now_ms);
    case RecogniserEvent::MicReadyTimedOut:
        return fail_model("the microphone never became ready: Error until reboot", now_ms);
    case RecogniserEvent::TypingFailed:
        return fail_typing(now_ms);
    case RecogniserEvent::PressFinished:
        return finish_press(now_ms);
    case RecogniserEvent::MicReady:
        return run_action(machine_.mic_ready(), now_ms);
    case RecogniserEvent::None:
        return;
    }
}

void DictationController::finish_press(uint32_t now_ms)
{
    const bool any_text = recogniser_.any_text();
    journal_.info(any_text ? "Press finished: text typed" : "Press finished: nothing");
    run_action(machine_.finished(any_text), now_ms);
}

void DictationController::fail_model(const char *message, uint32_t now_ms)
{
    journal_.error(message);
    run_action(machine_.model_failed(), now_ms);
}

// As the Host lost; update_host then reports it back if it is still there
void DictationController::fail_typing(uint32_t now_ms)
{
    journal_.warn("typing failed");
    host_ready_ = false;
    run_action(machine_.host_ready(false), now_ms);
}

void DictationController::run_action(Action action, uint32_t now_ms)
{
    switch (action) {
    case Action::StartListening:
        return recogniser_.start(now_ms);
    case Action::StopListening:
        return recogniser_.stop(now_ms);
    case Action::TypeTrailingSpace:
        typer_.type(" "); // a Host gone is seen by update_host
        return;
    case Action::AbortPress:
        journal_.warn("Press aborted");
        return recogniser_.abort(now_ms);
    case Action::None:
        return;
    }
}

} // namespace dictation
