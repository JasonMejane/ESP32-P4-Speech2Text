// SPDX-License-Identifier: Apache-2.0
#include "button.hpp"
#include "unity.h"

using namespace dictation;

void setUp() {}
void tearDown() {}

static void is(Edge want, Edge got) { TEST_ASSERT_EQUAL(static_cast<int>(want), static_cast<int>(got)); }

static void a_clean_press_and_release()
{
    Button b(20);
    is(Edge::None, b.sample(false, 0));
    is(Edge::None, b.sample(true, 100));
    is(Edge::None, b.sample(true, 119));
    is(Edge::Pressed, b.sample(true, 120));
    is(Edge::None, b.sample(true, 500)); // once
    is(Edge::None, b.sample(false, 600));
    is(Edge::None, b.sample(false, 619));
    is(Edge::Released, b.sample(false, 620));
    is(Edge::None, b.sample(false, 900));
}
static void bounces_restart_the_wait()
{
    Button b(20);
    b.sample(false, 0);
    b.sample(true, 100);
    b.sample(false, 105);
    b.sample(true, 110);
    is(Edge::None, b.sample(true, 125));
    is(Edge::Pressed, b.sample(true, 130));
}
static void a_glitch_is_ignored()
{
    Button b(20);
    b.sample(false, 0);
    b.sample(true, 100);
    is(Edge::None, b.sample(false, 110));
    is(Edge::None, b.sample(false, 500));
}
static void a_glitch_while_held_is_ignored()
{
    Button b(20);
    b.sample(false, 0);
    b.sample(true, 100);
    is(Edge::Pressed, b.sample(true, 120));
    b.sample(false, 200);
    is(Edge::None, b.sample(true, 210));
    is(Edge::None, b.sample(true, 500));
}
static void held_at_the_start_is_not_a_press()
{
    Button b(20);
    is(Edge::None, b.sample(true, 0));
    is(Edge::None, b.sample(true, 500));
    b.sample(false, 600);
    is(Edge::Released, b.sample(false, 620));
    b.sample(true, 700);
    is(Edge::Pressed, b.sample(true, 720));
}
static void up_at_the_start_is_not_a_release()
{
    Button b(20);
    is(Edge::None, b.sample(false, 0));
    is(Edge::None, b.sample(false, 500));
}
static void the_clock_may_wrap()
{
    Button b(20);
    b.sample(false, 0xffffff00u);
    b.sample(true, 0xfffffff8u);
    is(Edge::None, b.sample(true, 4));
    is(Edge::Pressed, b.sample(true, 12));
}
static void the_default_is_20_ms()
{
    Button b;
    b.sample(false, 0);
    b.sample(true, 100);
    is(Edge::None, b.sample(true, 119));
    is(Edge::Pressed, b.sample(true, 120));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(a_clean_press_and_release);
    RUN_TEST(bounces_restart_the_wait);
    RUN_TEST(a_glitch_is_ignored);
    RUN_TEST(a_glitch_while_held_is_ignored);
    RUN_TEST(held_at_the_start_is_not_a_press);
    RUN_TEST(up_at_the_start_is_not_a_release);
    RUN_TEST(the_clock_may_wrap);
    RUN_TEST(the_default_is_20_ms);
    return UNITY_END();
}
