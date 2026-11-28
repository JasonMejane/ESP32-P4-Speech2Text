// SPDX-License-Identifier: Apache-2.0
#include <optional>
#include <string>
#include <vector>
#include "dictation_controller.hpp"
#include "unity.h"

using namespace dictation;

namespace {

struct FakeRecogniser : Recogniser {
    std::string calls; // "start@1030 stop@1100 "
    RecogniserEvent next = RecogniserEvent::None;
    bool text = false;

    void start(uint32_t now_ms) override { record("start", now_ms); }
    void stop(uint32_t now_ms) override { record("stop", now_ms); }
    void abort(uint32_t now_ms) override { record("abort", now_ms); }
    RecogniserEvent poll(uint32_t) override
    {
        const RecogniserEvent event = next;
        next = RecogniserEvent::None;
        return event;
    }
    bool any_text() const override { return text; }
    void record(const char *name, uint32_t now_ms) { calls += std::string(name) + "@" + std::to_string(now_ms) + " "; }
};

struct FakeSink : TextSink {
    std::string typed;
    bool fails = false;
    bool type(std::string_view utf8) override
    {
        typed += utf8;
        return !fails;
    }
};

struct FakeJournal : Journal {
    std::vector<std::string> lines;
    void info(const char *message) override { lines.push_back(std::string("I ") + message); }
    void warn(const char *message) override { lines.push_back(std::string("W ") + message); }
    void error(const char *message) override { lines.push_back(std::string("E ") + message); }
    bool has(const std::string &line) const
    {
        for (const std::string &each : lines)
            if (each == line)
                return true;
        return false;
    }
};

constexpr uint32_t LOOP_MS = 5;
constexpr uint32_t DEBOUNCE_MS = Button::DEFAULT_DEBOUNCE_MS;

FakeRecogniser recogniser;
FakeSink sink;
FakeJournal journal;
std::optional<DictationController> controller;
bool host = false;
bool button = false;
uint32_t now = 1000;

void step(uint32_t advance_ms = LOOP_MS)
{
    now += advance_ms;
    controller->step(host, button, now);
}

void emit(RecogniserEvent event)
{
    recogniser.next = event;
    step();
}

void set_host(bool ready)
{
    host = ready;
    step();
}

// the level steady for the debounce time: the edge comes at the second step
void set_button(bool down)
{
    button = down;
    step();
    step(DEBOUNCE_MS);
}

void assert_state(State expected) { TEST_ASSERT_EQUAL(expected, controller->state()); }

void boot()
{
    emit(RecogniserEvent::ModelLoaded);
    emit(RecogniserEvent::MicReady);
}

void make_ready()
{
    set_host(true);
    boot();
    assert_state(State::Ready);
}

void press_and_release()
{
    set_button(true);
    set_button(false);
    assert_state(State::Finishing);
}

std::string format_at(uint32_t ms) { return "@" + std::to_string(ms) + " "; }

} // namespace

void setUp()
{
    recogniser = FakeRecogniser();
    sink = FakeSink();
    journal = FakeJournal();
    host = false;
    button = false;
    now = 1000;
    controller.emplace(recogniser, sink, journal);
    step(); // the Button's first sample: up
}
void tearDown() {}

static void ready_once_host_then_model_then_mic()
{
    set_host(true);
    assert_state(State::Booting);
    emit(RecogniserEvent::ModelLoaded);
    assert_state(State::Booting);
    emit(RecogniserEvent::MicReady);
    assert_state(State::Ready);
}

static void no_start_while_the_mic_warms_up()
{
    set_host(true);
    emit(RecogniserEvent::ModelLoaded);
    set_button(true);
    assert_state(State::Booting);
    set_button(false);
    emit(RecogniserEvent::MicReady);
    assert_state(State::Ready);
    TEST_ASSERT_EQUAL_STRING("", recogniser.calls.c_str());
}

static void ready_once_model_then_host()
{
    boot();
    assert_state(State::Error);
    set_host(true);
    assert_state(State::Ready);
}

static void a_debounced_press_starts_and_its_release_stops()
{
    make_ready();
    button = true;
    step();
    TEST_ASSERT_EQUAL_STRING("", recogniser.calls.c_str());
    step(DEBOUNCE_MS);
    const uint32_t pressed_at = now;
    assert_state(State::Listening);
    set_button(false);
    const std::string expected = "start" + format_at(pressed_at) + "stop" + format_at(now);
    TEST_ASSERT_EQUAL_STRING(expected.c_str(), recogniser.calls.c_str());
    assert_state(State::Finishing);
}

static void no_start_while_booting()
{
    set_host(true);
    set_button(true);
    TEST_ASSERT_EQUAL_STRING("", recogniser.calls.c_str());
}

static void no_start_in_error()
{
    boot();
    set_button(true);
    TEST_ASSERT_EQUAL_STRING("", recogniser.calls.c_str());
    assert_state(State::Error);
}

static void no_start_while_finishing()
{
    make_ready();
    press_and_release();
    recogniser.calls.clear();
    set_button(true);
    TEST_ASSERT_EQUAL_STRING("", recogniser.calls.c_str());
    assert_state(State::Finishing);
}

static void the_press_cap_stops_a_held_press()
{
    make_ready();
    set_button(true);
    const uint32_t pressed_at = now;
    step(StateMachine::PRESS_CAP_MS - 1);
    assert_state(State::Listening);
    step(1);
    const std::string expected = "start" + format_at(pressed_at) + "stop" + format_at(now);
    TEST_ASSERT_EQUAL_STRING(expected.c_str(), recogniser.calls.c_str());
    assert_state(State::Finishing);
}

static void a_press_with_text_types_one_trailing_space()
{
    make_ready();
    press_and_release();
    recogniser.text = true;
    emit(RecogniserEvent::PressFinished);
    step();
    TEST_ASSERT_EQUAL_STRING(" ", sink.typed.c_str());
    assert_state(State::Ready);
    TEST_ASSERT_TRUE(journal.has("I Press finished: text typed"));
}

static void an_empty_press_types_nothing()
{
    make_ready();
    press_and_release();
    emit(RecogniserEvent::PressFinished);
    TEST_ASSERT_EQUAL_STRING("", sink.typed.c_str());
    assert_state(State::Ready);
    TEST_ASSERT_TRUE(journal.has("I Press finished: nothing"));
}

static void host_lost_while_listening_aborts_until_the_press_finishes()
{
    make_ready();
    set_button(true);
    recogniser.calls.clear();
    set_host(false);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
    assert_state(State::Error);
    set_host(true);
    assert_state(State::Error);
    recogniser.text = true;
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Ready);
    TEST_ASSERT_EQUAL_STRING("", sink.typed.c_str());
}

static void host_lost_while_finishing_aborts_until_the_press_finishes()
{
    make_ready();
    press_and_release();
    recogniser.calls.clear();
    set_host(false);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
    set_host(true);
    assert_state(State::Error);
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Ready);
}

// The Host still there: the next step reports it back, so the Press's end gives Ready
static void a_typing_failure_aborts_then_ready_with_the_host()
{
    make_ready();
    set_button(true);
    recogniser.calls.clear();
    emit(RecogniserEvent::TypingFailed);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
    assert_state(State::Error);
    TEST_ASSERT_TRUE(journal.has("W typing failed"));
    journal.lines.clear();
    step();
    TEST_ASSERT_TRUE(journal.has("I Host keyboard: ready"));
    assert_state(State::Error);
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Ready);
}

static void a_model_failure_is_an_error_until_reboot()
{
    make_ready();
    emit(RecogniserEvent::ModelFailed);
    assert_state(State::Error);
    TEST_ASSERT_TRUE(journal.has("E the Model failed: Error until reboot"));
    set_host(false);
    set_host(true);
    set_button(true);
    set_button(false);
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Error);
    TEST_ASSERT_EQUAL_STRING("", recogniser.calls.c_str());
}

static void finishing_timed_out_aborts_and_is_an_error_until_reboot()
{
    make_ready();
    press_and_release();
    recogniser.calls.clear();
    emit(RecogniserEvent::FinishingTimedOut);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
    assert_state(State::Error);
    TEST_ASSERT_TRUE(journal.has("E Finishing timed out: Error until reboot"));
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Error);
}

static void a_mic_never_ready_is_an_error_until_reboot()
{
    set_host(true);
    emit(RecogniserEvent::ModelLoaded);
    emit(RecogniserEvent::MicReadyTimedOut);
    assert_state(State::Error);
    TEST_ASSERT_TRUE(journal.has("E the microphone never became ready: Error until reboot"));
    set_host(false);
    set_host(true);
    emit(RecogniserEvent::MicReady);
    assert_state(State::Error);
}

static void a_faked_model_failure_is_an_error()
{
    make_ready();
    controller->fake_model_failure(now);
    assert_state(State::Error);
    TEST_ASSERT_TRUE(journal.has("E Model failure (faked): Error until reboot"));
}

static void a_failed_trailing_space_is_ignored_until_the_host_is_seen_gone()
{
    make_ready();
    press_and_release();
    recogniser.text = true;
    sink.fails = true;
    emit(RecogniserEvent::PressFinished);
    TEST_ASSERT_EQUAL_STRING(" ", sink.typed.c_str());
    assert_state(State::Ready);
    set_host(false);
    assert_state(State::Error);
}

static void the_host_comes_before_the_button()
{
    boot();
    button = true;
    step();
    host = true;
    step(DEBOUNCE_MS);
    assert_state(State::Listening);
}

static void the_button_comes_before_the_recogniser()
{
    set_host(true);
    emit(RecogniserEvent::ModelLoaded);
    button = true;
    step();
    recogniser.next = RecogniserEvent::MicReady;
    step(DEBOUNCE_MS);
    assert_state(State::Ready);
    TEST_ASSERT_EQUAL_STRING("", recogniser.calls.c_str());
}

static void the_host_comes_before_the_press_cap()
{
    make_ready();
    set_button(true);
    recogniser.calls.clear();
    host = false;
    step(StateMachine::PRESS_CAP_MS);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
}

static void the_press_cap_comes_before_the_recogniser()
{
    make_ready();
    set_button(true);
    recogniser.calls.clear();
    recogniser.next = RecogniserEvent::TypingFailed;
    step(StateMachine::PRESS_CAP_MS);
    const std::string expected = "stop" + format_at(now) + "abort" + format_at(now);
    TEST_ASSERT_EQUAL_STRING(expected.c_str(), recogniser.calls.c_str());
}

static void the_button_and_the_host_are_journaled()
{
    make_ready();
    set_button(true);
    set_button(false);
    set_host(false);
    TEST_ASSERT_TRUE(journal.has("I Model loaded"));
    TEST_ASSERT_TRUE(journal.has("I button down"));
    TEST_ASSERT_TRUE(journal.has("I button up"));
    TEST_ASSERT_TRUE(journal.has("I Host keyboard: not ready"));
    TEST_ASSERT_TRUE(journal.has("W Press aborted"));
}

static void a_press_is_debounced_for_exactly_the_debounce_time()
{
    make_ready();
    button = true;
    step();
    step(DEBOUNCE_MS - 1);
    assert_state(State::Ready);
    step(1);
    assert_state(State::Listening);
}

static void a_model_failure_while_listening_aborts_and_stays_an_error()
{
    make_ready();
    set_button(true);
    recogniser.calls.clear();
    emit(RecogniserEvent::ModelFailed);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
    assert_state(State::Error);
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Error);
}

static void a_model_failure_while_finishing_aborts_and_stays_an_error()
{
    make_ready();
    press_and_release();
    recogniser.calls.clear();
    emit(RecogniserEvent::ModelFailed);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
    assert_state(State::Error);
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Error);
}

static void a_typing_failure_while_finishing_aborts_then_ready_with_the_host()
{
    make_ready();
    press_and_release();
    recogniser.calls.clear();
    emit(RecogniserEvent::TypingFailed);
    TEST_ASSERT_EQUAL_STRING(("abort" + format_at(now)).c_str(), recogniser.calls.c_str());
    assert_state(State::Error);
    step();
    emit(RecogniserEvent::PressFinished);
    assert_state(State::Ready);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(ready_once_host_then_model_then_mic);
    RUN_TEST(no_start_while_the_mic_warms_up);
    RUN_TEST(ready_once_model_then_host);
    RUN_TEST(a_debounced_press_starts_and_its_release_stops);
    RUN_TEST(no_start_while_booting);
    RUN_TEST(no_start_in_error);
    RUN_TEST(no_start_while_finishing);
    RUN_TEST(the_press_cap_stops_a_held_press);
    RUN_TEST(a_press_with_text_types_one_trailing_space);
    RUN_TEST(an_empty_press_types_nothing);
    RUN_TEST(host_lost_while_listening_aborts_until_the_press_finishes);
    RUN_TEST(host_lost_while_finishing_aborts_until_the_press_finishes);
    RUN_TEST(a_typing_failure_aborts_then_ready_with_the_host);
    RUN_TEST(a_model_failure_is_an_error_until_reboot);
    RUN_TEST(finishing_timed_out_aborts_and_is_an_error_until_reboot);
    RUN_TEST(a_mic_never_ready_is_an_error_until_reboot);
    RUN_TEST(a_faked_model_failure_is_an_error);
    RUN_TEST(a_failed_trailing_space_is_ignored_until_the_host_is_seen_gone);
    RUN_TEST(the_host_comes_before_the_button);
    RUN_TEST(the_button_comes_before_the_recogniser);
    RUN_TEST(the_host_comes_before_the_press_cap);
    RUN_TEST(the_press_cap_comes_before_the_recogniser);
    RUN_TEST(the_button_and_the_host_are_journaled);
    RUN_TEST(a_press_is_debounced_for_exactly_the_debounce_time);
    RUN_TEST(a_model_failure_while_listening_aborts_and_stays_an_error);
    RUN_TEST(a_model_failure_while_finishing_aborts_and_stays_an_error);
    RUN_TEST(a_typing_failure_while_finishing_aborts_then_ready_with_the_host);
    return UNITY_END();
}
