// SPDX-License-Identifier: Apache-2.0
#include <optional>
#include <string>
#include "stand_in_recogniser.hpp"
#include "unity.h"

using namespace dictation;

namespace {

struct FakeSink : TextSink {
    std::string typed;
    bool type(std::string_view utf8) override
    {
        typed += utf8;
        return true;
    }
};

constexpr uint32_t BOOT_MS = 100;
constexpr uint32_t LOADED_MS = BOOT_MS + StandInRecogniser::LOAD_MS;

FakeSink sink;
std::optional<StandInRecogniser> recogniser;

void load()
{
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(LOADED_MS));
    TEST_ASSERT_EQUAL(RecogniserEvent::MicReady, recogniser->poll(LOADED_MS));
}

// a Press from start_ms, held_ms long; then the poll when it should be finished
RecogniserEvent press(uint32_t start_ms, uint32_t held_ms)
{
    recogniser->start(start_ms);
    const uint32_t stop_ms = start_ms + held_ms;
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(stop_ms));
    recogniser->stop(stop_ms);
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(stop_ms + StandInRecogniser::FINISH_MS - 1));
    return recogniser->poll(stop_ms + StandInRecogniser::FINISH_MS);
}

} // namespace

void setUp()
{
    sink.typed.clear();
    recogniser.emplace(sink, BOOT_MS);
}
void tearDown() {}

static void loads_after_three_seconds()
{
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(LOADED_MS - 1));
    load();
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(LOADED_MS + 1));
}

static void no_mic_to_wait_for()
{
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(LOADED_MS));
    TEST_ASSERT_EQUAL(RecogniserEvent::MicReady, recogniser->poll(LOADED_MS + 1));
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(LOADED_MS + 2));
}

static void its_mic_never_times_out()
{
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(LOADED_MS));
    const uint32_t late = LOADED_MS + 2 * RecogniserWatch::MIC_READY_TIMEOUT_MS;
    TEST_ASSERT_EQUAL(RecogniserEvent::MicReady, recogniser->poll(late));
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(late + 1));
}

static void idle_until_a_press() { load(); TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(LOADED_MS + 50000)); }

static void a_press_types_its_number()
{
    load();
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, press(5000, StandInRecogniser::EMPTY_MS));
    TEST_ASSERT_EQUAL_STRING("press 1", sink.typed.c_str());
    TEST_ASSERT_TRUE(recogniser->any_text());
}

static void presses_are_counted()
{
    load();
    press(5000, 2000);
    press(10000, 2000);
    TEST_ASSERT_EQUAL_STRING("press 1press 2", sink.typed.c_str());
}

static void a_short_press_types_nothing()
{
    load();
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, press(5000, StandInRecogniser::EMPTY_MS - 1));
    TEST_ASSERT_EQUAL_STRING("", sink.typed.c_str());
    TEST_ASSERT_FALSE(recogniser->any_text());
}

static void finishes_once()
{
    load();
    press(5000, 2000);
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(20000));
}

static void an_abort_finishes_at_once_with_nothing_typed()
{
    load();
    recogniser->start(5000);
    recogniser->abort(7000);
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(7000));
    TEST_ASSERT_EQUAL_STRING("", sink.typed.c_str());
    TEST_ASSERT_FALSE(recogniser->any_text());
}

static void an_abort_while_finishing()
{
    load();
    recogniser->start(5000);
    recogniser->stop(7000);
    recogniser->abort(7500);
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(7500));
    TEST_ASSERT_EQUAL_STRING("", sink.typed.c_str());
}

static void the_next_press_after_an_abort_types()
{
    load();
    recogniser->start(5000);
    recogniser->abort(7000);
    recogniser->poll(7000);
    press(10000, 2000);
    TEST_ASSERT_EQUAL_STRING("press 2", sink.typed.c_str());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(loads_after_three_seconds);
    RUN_TEST(no_mic_to_wait_for);
    RUN_TEST(its_mic_never_times_out);
    RUN_TEST(idle_until_a_press);
    RUN_TEST(a_press_types_its_number);
    RUN_TEST(presses_are_counted);
    RUN_TEST(a_short_press_types_nothing);
    RUN_TEST(finishes_once);
    RUN_TEST(an_abort_finishes_at_once_with_nothing_typed);
    RUN_TEST(an_abort_while_finishing);
    RUN_TEST(the_next_press_after_an_abort_types);
    return UNITY_END();
}
