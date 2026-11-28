// SPDX-License-Identifier: Apache-2.0
#include "stand_in_recogniser.hpp"
#include <cstdio>

namespace dictation {

void StandInRecogniser::start(uint32_t now_ms)
{
    presses_++;
    started_ms_ = now_ms;
    aborted_ = false;
    any_text_ = false;
}

void StandInRecogniser::stop(uint32_t now_ms) { stop_after(now_ms, FINISH_MS); }

void StandInRecogniser::abort(uint32_t now_ms)
{
    aborted_ = true;
    stop_after(now_ms, 0);
}

void StandInRecogniser::stop_after(uint32_t now_ms, uint32_t finish_ms)
{
    stopping_ = true;
    stopped_ms_ = now_ms;
    finish_ms_ = finish_ms;
}

RecogniserEvent StandInRecogniser::poll(uint32_t now_ms)
{
    if (!loaded_)
        return watch_load(now_ms);
    if (!mic_ready_)
        return report_mic_ready();
    return watch_press(now_ms);
}

RecogniserEvent StandInRecogniser::watch_load(uint32_t now_ms)
{
    if (now_ms - boot_ms_ < LOAD_MS)
        return RecogniserEvent::None;
    loaded_ = true;
    return RecogniserEvent::ModelLoaded;
}

RecogniserEvent StandInRecogniser::report_mic_ready()
{
    mic_ready_ = true;
    return RecogniserEvent::MicReady;
}

RecogniserEvent StandInRecogniser::watch_press(uint32_t now_ms)
{
    if (!stopping_ || now_ms - stopped_ms_ < finish_ms_)
        return RecogniserEvent::None;
    return finish_press();
}

RecogniserEvent StandInRecogniser::finish_press()
{
    stopping_ = false;
    any_text_ = !aborted_ && stopped_ms_ - started_ms_ >= EMPTY_MS;
    if (!any_text_)
        return RecogniserEvent::PressFinished;
    char text[24];
    snprintf(text, sizeof text, "press %u", static_cast<unsigned>(presses_));
    sink_.type(text); // a Host gone is seen by the main loop
    return RecogniserEvent::PressFinished;
}

} // namespace dictation
