// SPDX-License-Identifier: Apache-2.0
// AsrRecogniser against fakes of the fork's asr:: and transcript:: functions (linked in place of asr_service).
#include <optional>
#include <string>
#include <vector>
#include "asr_recogniser.hpp"
#include "asr_service.hpp"
#include "i2s_microphone.hpp"
#include "transcript.hpp"
#include "unity.h"

using dictation::RecogniserEvent;
using dictation::RecogniserWatch;

namespace {

struct FakeAsr {
    asr::State state = asr::WAITING_MODEL;
    std::string waiting_reason;
    uint32_t streams_done = 0;
    int starts = 0, stops = 0;
    std::string last_word; // made final as the stream's end is read
    bool mic_ready = false;
};

struct FakeTranscript {
    uint32_t generation = 0;
    std::vector<std::string> texts;
    std::vector<transcript::Word> words;
    bool locked = false;

    void say(const char *text, bool space = true, bool cont = false)
    {
        transcript::Word word{};
        word.text = static_cast<uint32_t>(texts.size());
        word.len = static_cast<uint16_t>(std::string(text).size());
        word.space = space;
        word.cont = cont;
        texts.emplace_back(text);
        words.push_back(word);
    }
    void clear()
    {
        generation++;
        texts.clear();
        words.clear();
    }
};

FakeAsr fake_asr;
FakeTranscript fake_transcript;

struct FakeSink : TextSink {
    std::string typed;
    bool failing = false;
    bool type(std::string_view utf8) override
    {
        TEST_ASSERT_FALSE_MESSAGE(fake_transcript.locked, "typed while holding the transcript's lock");
        if (failing)
            return false;
        typed += utf8;
        return true;
    }
};

FakeSink sink;
std::optional<AsrRecogniser> recogniser;

// the service takes the start request: clears the transcript, then listens
void take_start()
{
    fake_transcript.clear();
    fake_asr.state = asr::LISTENING;
}
void end_stream()
{
    fake_asr.state = asr::IDLE;
    fake_asr.streams_done++;
}
void load()
{
    fake_asr.state = asr::IDLE;
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(0));
    fake_asr.mic_ready = true;
    TEST_ASSERT_EQUAL(RecogniserEvent::MicReady, recogniser->poll(0));
}

} // namespace

namespace asr {
State state() { return fake_asr.state; }
const char *waiting_reason() { return fake_asr.waiting_reason.c_str(); }
// Makes last_word final as the real service does at a stream's end: words typed on the pending finish path
uint32_t streams_done()
{
    if (!fake_asr.last_word.empty())
        fake_transcript.say(fake_asr.last_word.c_str());
    fake_asr.last_word.clear();
    return fake_asr.streams_done;
}
void request_start() { fake_asr.starts++; }
void request_stop() { fake_asr.stops++; }
} // namespace asr

namespace i2s_microphone {
bool is_ready() { return fake_asr.mic_ready; }
} // namespace i2s_microphone

namespace transcript {
void lock()
{
    TEST_ASSERT_FALSE(fake_transcript.locked);
    fake_transcript.locked = true;
}
void unlock()
{
    TEST_ASSERT_TRUE(fake_transcript.locked);
    fake_transcript.locked = false;
}
uint32_t generation() { return fake_transcript.generation; }
int words()
{
    TEST_ASSERT_TRUE(fake_transcript.locked);
    return static_cast<int>(fake_transcript.words.size());
}
const Word &word(int index)
{
    TEST_ASSERT_TRUE(fake_transcript.locked);
    return fake_transcript.words.at(index);
}
const char *text(const Word &word) { return fake_transcript.texts.at(word.text).c_str(); }
} // namespace transcript

void setUp()
{
    fake_asr = {};
    fake_transcript = {};
    fake_transcript.say("stale"); // the last Press's words
    sink = FakeSink();
    recogniser.emplace(sink);
}
void tearDown() { TEST_ASSERT_FALSE(fake_transcript.locked); }

// ---- the Model's state

static void nothing_while_the_model_loads()
{
    fake_asr.state = asr::LOADING_MODEL;
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(0));
    fake_asr.state = asr::WAITING_MODEL; // at boot, before the card is read
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(0));
}

static void loaded_once_idle() { load(); }

static void loaded_when_seen_listening()
{
    fake_asr.state = asr::LISTENING;
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(0));
}

static void loaded_when_seen_finishing()
{
    fake_asr.state = asr::FINISHING;
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(0));
}

static void the_mic_ready_once_its_discard_is_done()
{
    fake_asr.state = asr::IDLE;
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(0));
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(0));
    fake_asr.mic_ready = true;
    TEST_ASSERT_EQUAL(RecogniserEvent::MicReady, recogniser->poll(0));
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(0));
}

static void the_mic_times_out_when_never_ready()
{
    fake_asr.state = asr::IDLE;
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelLoaded, recogniser->poll(100));
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(100 + RecogniserWatch::MIC_READY_TIMEOUT_MS - 1));
    TEST_ASSERT_EQUAL(RecogniserEvent::MicReadyTimedOut,
                      recogniser->poll(100 + RecogniserWatch::MIC_READY_TIMEOUT_MS));
}

static void failed()
{
    fake_asr.state = asr::FAILED;
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelFailed, recogniser->poll(0));
}

static void no_model_on_the_card_is_a_failure()
{
    fake_asr.waiting_reason = "No model on the microSD card";
    TEST_ASSERT_EQUAL(RecogniserEvent::ModelFailed, recogniser->poll(0));
}

// ---- a Press

static void start_asks_the_service()
{
    load();
    recogniser->start(100);
    TEST_ASSERT_EQUAL(1, fake_asr.starts);
}

static void the_last_press_words_are_not_typed()
{
    load();
    recogniser->start(100);
    recogniser->poll(110); // the service has not taken the start yet
    TEST_ASSERT_EQUAL_STRING("", sink.typed.c_str());
}

static void final_words_are_typed_as_they_come()
{
    load();
    recogniser->start(100);
    take_start();
    fake_transcript.say("hello");
    recogniser->poll(200);
    fake_transcript.say("world");
    fake_transcript.say(",", false);
    recogniser->poll(300);
    TEST_ASSERT_EQUAL_STRING("hello world,", sink.typed.c_str());
    TEST_ASSERT_TRUE(recogniser->any_text());
}

static void a_split_word_is_joined()
{
    load();
    recogniser->start(100);
    take_start();
    fake_transcript.say("s");
    fake_transcript.say("witch", true, true);
    recogniser->poll(200);
    TEST_ASSERT_EQUAL_STRING("switch", sink.typed.c_str());
}

static void stop_asks_the_service()
{
    load();
    recogniser->start(100);
    recogniser->stop(200);
    TEST_ASSERT_EQUAL(1, fake_asr.stops);
}

static void finished_once_the_stream_ends_with_its_last_words()
{
    load();
    recogniser->start(100);
    take_start();
    recogniser->stop(200);
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(300));
    fake_transcript.say("last");
    end_stream();
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(400));
    TEST_ASSERT_EQUAL_STRING("last", sink.typed.c_str());
}

static void an_empty_press()
{
    load();
    recogniser->start(100);
    take_start();
    recogniser->stop(200);
    end_stream();
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(300));
    TEST_ASSERT_FALSE(recogniser->any_text());
}

static void an_abort_types_nothing_more_and_still_finishes()
{
    load();
    recogniser->start(100);
    take_start();
    fake_transcript.say("typed");
    recogniser->poll(200);
    recogniser->abort(300);
    TEST_ASSERT_EQUAL(1, fake_asr.stops);
    fake_transcript.say("dropped");
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(400));
    end_stream();
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(500));
    TEST_ASSERT_EQUAL_STRING("typed", sink.typed.c_str());
}

static void a_stuck_finishing_times_out()
{
    load();
    recogniser->start(100);
    take_start();
    recogniser->stop(200);
    fake_asr.state = asr::FINISHING;
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(200 + RecogniserWatch::FINISHING_TIMEOUT_MS - 1));
    TEST_ASSERT_EQUAL(RecogniserEvent::FinishingTimedOut,
                      recogniser->poll(200 + RecogniserWatch::FINISHING_TIMEOUT_MS));
}

static void an_abort_after_the_stop_does_not_stop_again()
{
    load();
    recogniser->start(100);
    take_start();
    recogniser->stop(200);
    recogniser->abort(300);
    TEST_ASSERT_EQUAL(1, fake_asr.stops);
}

// ---- typing failures: the Press is aborted (spec, section 3)

static void a_typing_failure_on_the_first_word_is_reported()
{
    load();
    recogniser->start(100);
    take_start();
    sink.failing = true;
    fake_transcript.say("lost");
    TEST_ASSERT_EQUAL(RecogniserEvent::TypingFailed, recogniser->poll(200));
    TEST_ASSERT_FALSE(recogniser->any_text());
}

static void a_typing_failure_mid_press_types_nothing_more()
{
    load();
    recogniser->start(100);
    take_start();
    fake_transcript.say("typed");
    recogniser->poll(200);
    sink.failing = true;
    fake_transcript.say("lost");
    TEST_ASSERT_EQUAL(RecogniserEvent::TypingFailed, recogniser->poll(300));
    recogniser->abort(300);
    sink.failing = false;
    fake_transcript.say("dropped");
    end_stream();
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(400));
    TEST_ASSERT_EQUAL_STRING("typed", sink.typed.c_str());
}

static void a_typing_failure_on_the_last_words_comes_before_the_finish()
{
    load();
    recogniser->start(100);
    take_start();
    recogniser->stop(200);
    sink.failing = true;
    fake_transcript.say("last");
    end_stream();
    TEST_ASSERT_EQUAL(RecogniserEvent::TypingFailed, recogniser->poll(300));
    recogniser->abort(300);
    TEST_ASSERT_EQUAL(1, fake_asr.stops);
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(310));
    TEST_ASSERT_EQUAL(RecogniserEvent::None, recogniser->poll(310 + RecogniserWatch::FINISHING_TIMEOUT_MS));
}

static void a_typing_failure_on_a_word_final_at_the_end_comes_before_the_finish()
{
    load();
    recogniser->start(100);
    take_start();
    recogniser->stop(200);
    sink.failing = true;
    end_stream();
    fake_asr.last_word = "last";
    TEST_ASSERT_EQUAL(RecogniserEvent::TypingFailed, recogniser->poll(300));
    TEST_ASSERT_EQUAL(RecogniserEvent::PressFinished, recogniser->poll(310));
}

static void a_long_word_is_cut_not_overrun()
{
    load();
    recogniser->start(100);
    take_start();
    const std::string long_word(AsrTranscript::MAX_WORD_BYTES + 10, 'a');
    fake_transcript.say(long_word.c_str());
    recogniser->poll(200);
    TEST_ASSERT_EQUAL(AsrTranscript::MAX_WORD_BYTES, sink.typed.size());
}

static void a_long_word_is_cut_before_a_split_character()
{
    load();
    recogniser->start(100);
    take_start();
    const std::string head(AsrTranscript::MAX_WORD_BYTES - 1, 'a');
    fake_transcript.say((head + "\xc3\xa9").c_str()); // é straddles the limit
    recogniser->poll(200);
    TEST_ASSERT_EQUAL_STRING(head.c_str(), sink.typed.c_str());
}

static std::string type_one_word(const std::string &text)
{
    load();
    recogniser->start(100);
    take_start();
    fake_transcript.say(text.c_str(), false);
    recogniser->poll(200);
    return sink.typed;
}

static void a_word_of_the_limit_is_not_cut()
{
    const std::string word(AsrTranscript::MAX_WORD_BYTES, 'a');
    TEST_ASSERT_EQUAL_STRING(word.c_str(), type_one_word(word).c_str());
}

static void a_long_word_is_cut_before_a_split_four_byte_character()
{
    const std::string head(AsrTranscript::MAX_WORD_BYTES - 2, 'a');
    const std::string typed = type_one_word(head + "\xf0\x9f\x98\x80"); // the emoji straddles the limit
    TEST_ASSERT_EQUAL_STRING(head.c_str(), typed.c_str());
}

// No character start to cut at: the word is dropped
static void a_long_word_of_continuation_bytes_only_is_empty()
{
    const std::string word(AsrTranscript::MAX_WORD_BYTES + 10, '\x80');
    TEST_ASSERT_EQUAL_STRING("", type_one_word(word).c_str());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(nothing_while_the_model_loads);
    RUN_TEST(loaded_once_idle);
    RUN_TEST(loaded_when_seen_listening);
    RUN_TEST(loaded_when_seen_finishing);
    RUN_TEST(the_mic_ready_once_its_discard_is_done);
    RUN_TEST(the_mic_times_out_when_never_ready);
    RUN_TEST(failed);
    RUN_TEST(no_model_on_the_card_is_a_failure);
    RUN_TEST(start_asks_the_service);
    RUN_TEST(the_last_press_words_are_not_typed);
    RUN_TEST(final_words_are_typed_as_they_come);
    RUN_TEST(a_split_word_is_joined);
    RUN_TEST(stop_asks_the_service);
    RUN_TEST(finished_once_the_stream_ends_with_its_last_words);
    RUN_TEST(an_empty_press);
    RUN_TEST(an_abort_types_nothing_more_and_still_finishes);
    RUN_TEST(a_stuck_finishing_times_out);
    RUN_TEST(an_abort_after_the_stop_does_not_stop_again);
    RUN_TEST(a_typing_failure_on_the_first_word_is_reported);
    RUN_TEST(a_typing_failure_mid_press_types_nothing_more);
    RUN_TEST(a_typing_failure_on_the_last_words_comes_before_the_finish);
    RUN_TEST(a_typing_failure_on_a_word_final_at_the_end_comes_before_the_finish);
    RUN_TEST(a_long_word_is_cut_not_overrun);
    RUN_TEST(a_long_word_is_cut_before_a_split_character);
    RUN_TEST(a_word_of_the_limit_is_not_cut);
    RUN_TEST(a_long_word_is_cut_before_a_split_four_byte_character);
    RUN_TEST(a_long_word_of_continuation_bytes_only_is_empty);
    return UNITY_END();
}
