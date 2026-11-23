// SPDX-License-Identifier: Apache-2.0
#include <optional>
#include <string>
#include <vector>
#include "unity.h"
#include "word_feed.hpp"

using namespace dictation;

namespace {

struct FakeSink : TextSink {
    std::string typed;
    int fail_at = -1; // this call and the next ones fail
    int calls = 0;
    bool type(std::string_view utf8) override
    {
        const bool delivered = fail_at < 0 || calls < fail_at;
        calls++;
        if (delivered)
            typed += utf8;
        return delivered;
    }
};

struct FakeTranscript : WordSource {
    uint32_t cleared = 0;
    std::vector<FinalWord> words;
    uint32_t generation() override { return cleared; }
    uint32_t final_words() override { return static_cast<uint32_t>(words.size()); }
    FinalWord word(uint32_t index) override { return words.at(index); }
    void clear()
    {
        cleared++;
        words.clear();
    }
};

FakeSink sink;
FakeTranscript transcript;
std::optional<WordFeed> feed;

void say(const char *text) { transcript.words.push_back({text, true, false}); }
void say_punctuation(const char *text) { transcript.words.push_back({text, false, false}); }
void say_rest_of_word(const char *text) { transcript.words.push_back({text, true, true}); }
bool pump() { return feed->type_new_words(transcript); }
void start_press()
{
    feed->start(transcript.generation());
    transcript.clear(); // as the recogniser does when it takes the start
}
void expect_typed(const char *want)
{
    TEST_ASSERT_TRUE(pump());
    TEST_ASSERT_EQUAL_STRING(want, sink.typed.c_str());
}

} // namespace

void setUp()
{
    sink = FakeSink();
    transcript = FakeTranscript();
    feed.emplace(sink);
}
void tearDown() {}

// ---- which words
static void nothing_before_the_first_press() { say("old"); expect_typed(""); }
static void the_first_word_has_no_space() { start_press(); say("Hello"); expect_typed("Hello"); }
static void words_are_typed_once_as_they_become_final()
{
    start_press();
    say("Hello");
    expect_typed("Hello");
    say("world");
    expect_typed("Hello world");
    expect_typed("Hello world");
}
static void the_last_press_words_are_not_typed_before_the_transcript_is_cleared()
{
    start_press();
    say("one");
    expect_typed("one");
    feed->start(transcript.generation());
    expect_typed("one"); // the recogniser has not taken the start yet
    transcript.clear();
    say("two");
    expect_typed("onetwo"); // no space: the Trailing Space is the state machine's
}

// ---- spaces
static void no_space_before_punctuation()
{
    start_press();
    say("Hello");
    say_punctuation(",");
    say("world");
    say_punctuation(".");
    expect_typed("Hello, world.");
}
static void a_split_word_is_joined()
{
    start_press();
    say("the");
    say("s");
    say_rest_of_word("witch");
    say("on");
    expect_typed("the switch on");
}
static void a_press_may_start_with_punctuation() { start_press(); say_punctuation("."); say("Yes"); expect_typed(". Yes"); }

// ---- an aborted Press
static void an_aborted_press_types_nothing_more()
{
    start_press();
    say("a");
    expect_typed("a");
    feed->abort();
    say("b");
    expect_typed("a");
}
static void the_next_press_types_again()
{
    start_press();
    feed->abort();
    start_press();
    say("c");
    expect_typed("c");
}
static void a_failed_sink_ends_the_press()
{
    start_press();
    sink.fail_at = 1; // "a", then the space before "b" fails
    say("a");
    say("b");
    say("c");
    TEST_ASSERT_FALSE(pump());
    TEST_ASSERT_EQUAL_STRING("a", sink.typed.c_str());
    sink.fail_at = -1;
    say("d");
    expect_typed("a");
}

static void a_sink_failing_on_the_first_word_types_no_text()
{
    start_press();
    sink.fail_at = 0;
    say("a");
    TEST_ASSERT_FALSE(pump());
    TEST_ASSERT_FALSE(feed->any_text());
}

// ---- any text, for the Trailing Space
static void no_text_before_a_word()
{
    TEST_ASSERT_FALSE(feed->any_text());
    start_press();
    expect_typed("");
    TEST_ASSERT_FALSE(feed->any_text());
}
static void text_once_a_word_is_typed() { start_press(); say("hi"); pump(); TEST_ASSERT_TRUE(feed->any_text()); }
static void each_press_counts_its_own_text()
{
    start_press();
    say("hi");
    pump();
    start_press();
    TEST_ASSERT_FALSE(feed->any_text());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(nothing_before_the_first_press);
    RUN_TEST(the_first_word_has_no_space);
    RUN_TEST(words_are_typed_once_as_they_become_final);
    RUN_TEST(the_last_press_words_are_not_typed_before_the_transcript_is_cleared);
    RUN_TEST(no_space_before_punctuation);
    RUN_TEST(a_split_word_is_joined);
    RUN_TEST(a_press_may_start_with_punctuation);
    RUN_TEST(an_aborted_press_types_nothing_more);
    RUN_TEST(the_next_press_types_again);
    RUN_TEST(a_failed_sink_ends_the_press);
    RUN_TEST(a_sink_failing_on_the_first_word_types_no_text);
    RUN_TEST(no_text_before_a_word);
    RUN_TEST(text_once_a_word_is_typed);
    RUN_TEST(each_press_counts_its_own_text);
    return UNITY_END();
}
