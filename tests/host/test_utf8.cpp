// SPDX-License-Identifier: Apache-2.0
#include <string>
#include "unity.h"
#include "utf8.hpp"

using keyboard::next_code_point;
using keyboard::REPLACEMENT;

void setUp() {}
void tearDown() {}

static std::u32string decode(std::string_view s)
{
    std::u32string out;
    for (size_t pos = 0; pos < s.size();) {
        const size_t before = pos;
        out += next_code_point(s, pos);
        TEST_ASSERT_GREATER_THAN(before, pos); // always moves on
    }
    return out;
}
static void same(const std::u32string &want, std::string_view s) { TEST_ASSERT_TRUE(want == decode(s)); }

static void ascii() { same(U"Hi!", "Hi!"); }
static void two_bytes() { same(U"é", "\xc3\xa9"); }
static void three_bytes() { same(U"’", "\xe2\x80\x99"); }
static void four_bytes() { same(U"\U0001f600", "\xf0\x9f\x98\x80"); }
static void mixed() { same(U"aéb", "a\xc3\xa9" "b"); }
static void stray_continuation() { same({REPLACEMENT, U'a'}, "\x80" "a"); }
static void truncated_at_the_end() { same({REPLACEMENT}, "\xc3"); }
static void truncated_by_ascii() { same({REPLACEMENT, U'a'}, "\xc3" "a"); }
static void truncated_three() { same({REPLACEMENT, REPLACEMENT}, "\xe2\x80"); }
static void overlong_is_refused() { same({REPLACEMENT, REPLACEMENT}, "\xc0\xaf"); }
static void overlong_three_is_refused() { same({REPLACEMENT, REPLACEMENT, REPLACEMENT}, "\xe0\x80\xaf"); }
static void surrogate_is_refused() { same({REPLACEMENT, REPLACEMENT, REPLACEMENT}, "\xed\xa0\x80"); }
static void beyond_unicode_is_refused() { same({REPLACEMENT, REPLACEMENT, REPLACEMENT, REPLACEMENT}, "\xf4\x90\x80\x80"); }
static void invalid_lead() { same({REPLACEMENT}, "\xff"); }

int main()
{
    UNITY_BEGIN();
    RUN_TEST(ascii);
    RUN_TEST(two_bytes);
    RUN_TEST(three_bytes);
    RUN_TEST(four_bytes);
    RUN_TEST(mixed);
    RUN_TEST(stray_continuation);
    RUN_TEST(truncated_at_the_end);
    RUN_TEST(truncated_by_ascii);
    RUN_TEST(truncated_three);
    RUN_TEST(overlong_is_refused);
    RUN_TEST(overlong_three_is_refused);
    RUN_TEST(surrogate_is_refused);
    RUN_TEST(beyond_unicode_is_refused);
    RUN_TEST(invalid_lead);
    return UNITY_END();
}
