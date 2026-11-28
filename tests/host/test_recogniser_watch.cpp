// SPDX-License-Identifier: Apache-2.0
#include "recogniser_watch.hpp"
#include "unity.h"

using namespace dictation;

static RecogniserWatch watch;
static RecogniserStatus status;
constexpr uint32_t TIMEOUT = RecogniserWatch::FINISHING_TIMEOUT_MS;
constexpr uint32_t MIC_TIMEOUT = RecogniserWatch::MIC_READY_TIMEOUT_MS;

void setUp()
{
    watch = RecogniserWatch();
    status = RecogniserStatus();
}
void tearDown() {}

static void expect(RecogniserEvent want, RecogniserEvent got)
{
    TEST_ASSERT_EQUAL(static_cast<int>(want), static_cast<int>(got));
}
static RecogniserEvent poll(uint32_t now_ms = 0) { return watch.poll(status, now_ms); }
static void quiet(uint32_t now_ms = 0) { expect(RecogniserEvent::None, poll(now_ms)); }
static void load()
{
    status.loaded = true;
    expect(RecogniserEvent::ModelLoaded, poll());
    status.mic_ready = true;
    expect(RecogniserEvent::MicReady, poll());
}
static void stop_press_at(uint32_t now_ms)
{
    watch.started(status.streams_done);
    watch.stopping(now_ms);
}

// ---- the Model
static void nothing_while_loading() { quiet(); }
static void loaded_once() { load(); quiet(); }
static void failed_once() { status.failed = true; expect(RecogniserEvent::ModelFailed, poll()); quiet(); }
static void a_failure_after_loading() { load(); status.failed = true; expect(RecogniserEvent::ModelFailed, poll()); }
static void a_failure_hides_the_load()
{
    status.loaded = status.failed = true;
    expect(RecogniserEvent::ModelFailed, poll());
    quiet();
}

// ---- the microphone: its start-up discard
static void load_at(uint32_t now_ms)
{
    status.loaded = true;
    expect(RecogniserEvent::ModelLoaded, poll(now_ms));
}
static void the_mic_after_the_model()
{
    status.loaded = true;
    expect(RecogniserEvent::ModelLoaded, poll());
    quiet();
    status.mic_ready = true;
    expect(RecogniserEvent::MicReady, poll());
    quiet();
}
static void a_ready_mic_waits_for_the_model()
{
    status.mic_ready = true;
    quiet();
    status.loaded = true;
    expect(RecogniserEvent::ModelLoaded, poll());
    expect(RecogniserEvent::MicReady, poll());
}
static void a_failure_while_the_mic_warms_up()
{
    status.loaded = true;
    poll();
    status.failed = true;
    expect(RecogniserEvent::ModelFailed, poll());
    status.mic_ready = true;
    quiet();
}

// ---- the microphone never ready
static void the_mic_timeout_is_five_seconds() { TEST_ASSERT_EQUAL(5000, MIC_TIMEOUT); }
static void a_mic_never_ready_times_out_once()
{
    load_at(1000);
    quiet(1000 + MIC_TIMEOUT - 1);
    expect(RecogniserEvent::MicReadyTimedOut, poll(1000 + MIC_TIMEOUT));
    quiet(1000 + 2 * MIC_TIMEOUT);
    status.mic_ready = true;
    quiet(1000 + 2 * MIC_TIMEOUT + 1);
}
static void a_mic_ready_in_time_does_not_time_out()
{
    load_at(1000);
    quiet(1000 + 4900);
    status.mic_ready = true;
    expect(RecogniserEvent::MicReady, poll(1000 + 4900));
    quiet(1000 + 10 * MIC_TIMEOUT);
}
static void the_mic_timeout_holds_when_the_clock_wraps()
{
    load_at(0xffffff00u);
    quiet(0xffffff00u + MIC_TIMEOUT - 1);
    expect(RecogniserEvent::MicReadyTimedOut, poll(0xffffff00u + MIC_TIMEOUT));
}

// ---- a Press finishing
static void a_press_finishes_when_its_stream_ends()
{
    load();
    stop_press_at(1000);
    quiet(1001);
    status.streams_done++;
    expect(RecogniserEvent::PressFinished, poll(1002));
    quiet(1003);
}
static void a_stream_end_before_the_stop_is_seen_at_the_stop()
{
    load();
    watch.started(status.streams_done);
    status.streams_done++;
    quiet();
    watch.stopping(1000);
    expect(RecogniserEvent::PressFinished, poll(1000));
}
static void a_stream_end_outside_a_press_is_ignored() { load(); status.streams_done = 5; quiet(); }
static void presses_follow_each_other()
{
    load();
    for (uint32_t press = 0; press < 3; press++) {
        stop_press_at(press * 1000);
        quiet(press * 1000);
        status.streams_done++;
        expect(RecogniserEvent::PressFinished, poll(press * 1000 + 1));
    }
}
static void the_counter_may_wrap()
{
    load();
    status.streams_done = 0xffffffffu;
    stop_press_at(0);
    status.streams_done++;
    expect(RecogniserEvent::PressFinished, poll(1));
}

// ---- Finishing stuck
static void the_timeout_is_ten_seconds() { TEST_ASSERT_EQUAL(10000, TIMEOUT); }
static void a_stuck_press_times_out_once()
{
    load();
    stop_press_at(1000);
    quiet(1000 + TIMEOUT - 1);
    expect(RecogniserEvent::FinishingTimedOut, poll(1000 + TIMEOUT));
    quiet(1000 + 2 * TIMEOUT);
}
static void nothing_after_the_timeout()
{
    load();
    stop_press_at(0);
    poll(TIMEOUT);
    status.streams_done++;
    quiet(TIMEOUT + 1);
    status.failed = true;
    quiet(TIMEOUT + 2);
}
static void a_second_stop_keeps_the_first_deadline()
{
    load();
    stop_press_at(1000);
    watch.stopping(5000); // an abort while Finishing
    expect(RecogniserEvent::FinishingTimedOut, poll(1000 + TIMEOUT));
}
static void the_timeout_holds_when_the_clock_wraps()
{
    load();
    stop_press_at(0xffffff00u);
    quiet(0xffffff00u + TIMEOUT - 1);
    expect(RecogniserEvent::FinishingTimedOut, poll(0xffffff00u + TIMEOUT));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(nothing_while_loading);
    RUN_TEST(loaded_once);
    RUN_TEST(failed_once);
    RUN_TEST(a_failure_after_loading);
    RUN_TEST(a_failure_hides_the_load);
    RUN_TEST(the_mic_after_the_model);
    RUN_TEST(a_ready_mic_waits_for_the_model);
    RUN_TEST(a_failure_while_the_mic_warms_up);
    RUN_TEST(the_mic_timeout_is_five_seconds);
    RUN_TEST(a_mic_never_ready_times_out_once);
    RUN_TEST(a_mic_ready_in_time_does_not_time_out);
    RUN_TEST(the_mic_timeout_holds_when_the_clock_wraps);
    RUN_TEST(a_press_finishes_when_its_stream_ends);
    RUN_TEST(a_stream_end_before_the_stop_is_seen_at_the_stop);
    RUN_TEST(a_stream_end_outside_a_press_is_ignored);
    RUN_TEST(presses_follow_each_other);
    RUN_TEST(the_counter_may_wrap);
    RUN_TEST(the_timeout_is_ten_seconds);
    RUN_TEST(a_stuck_press_times_out_once);
    RUN_TEST(nothing_after_the_timeout);
    RUN_TEST(a_second_stop_keeps_the_first_deadline);
    RUN_TEST(the_timeout_holds_when_the_clock_wraps);
    return UNITY_END();
}
