// SPDX-License-Identifier: Apache-2.0
#include "recogniser_watch.hpp"

namespace dictation {

void RecogniserWatch::started(uint32_t streams_done) { streams_at_start_ = streams_done; }

void RecogniserWatch::stopping(uint32_t now_ms)
{
    if (stopping_)
        return;
    stopping_ = true;
    stopping_at_ = now_ms;
}

RecogniserEvent RecogniserWatch::poll(const RecogniserStatus &status, uint32_t now_ms)
{
    if (status.failed)
        return report_failure(RecogniserEvent::ModelFailed);
    if (!mic_ready_)
        return watch_start(status, now_ms);
    return watch_press(status, now_ms);
}

RecogniserEvent RecogniserWatch::report_failure(RecogniserEvent event)
{
    if (failed_)
        return RecogniserEvent::None;
    failed_ = true;
    stopping_ = false;
    return event;
}

RecogniserEvent RecogniserWatch::watch_start(const RecogniserStatus &status, uint32_t now_ms)
{
    if (failed_)
        return RecogniserEvent::None; // the mic timed out
    if (!loaded_)
        return watch_load(status, now_ms);
    return watch_mic(status, now_ms);
}

RecogniserEvent RecogniserWatch::watch_load(const RecogniserStatus &status, uint32_t now_ms)
{
    if (!status.loaded)
        return RecogniserEvent::None;
    loaded_ = true;
    loaded_at_ = now_ms;
    return RecogniserEvent::ModelLoaded;
}

RecogniserEvent RecogniserWatch::watch_mic(const RecogniserStatus &status, uint32_t now_ms)
{
    if (status.mic_ready)
        return report_mic_ready();
    if (now_ms - loaded_at_ < MIC_READY_TIMEOUT_MS)
        return RecogniserEvent::None;
    return report_failure(RecogniserEvent::MicReadyTimedOut);
}

RecogniserEvent RecogniserWatch::report_mic_ready()
{
    mic_ready_ = true;
    return RecogniserEvent::MicReady;
}

RecogniserEvent RecogniserWatch::watch_press(const RecogniserStatus &status, uint32_t now_ms)
{
    if (!stopping_)
        return RecogniserEvent::None;
    if (status.streams_done != streams_at_start_)
        return finish_press();
    return watch_timeout(now_ms);
}

RecogniserEvent RecogniserWatch::watch_timeout(uint32_t now_ms)
{
    if (now_ms - stopping_at_ < FINISHING_TIMEOUT_MS)
        return RecogniserEvent::None;
    return report_failure(RecogniserEvent::FinishingTimedOut);
}

RecogniserEvent RecogniserWatch::finish_press()
{
    stopping_ = false;
    return RecogniserEvent::PressFinished;
}

} // namespace dictation
