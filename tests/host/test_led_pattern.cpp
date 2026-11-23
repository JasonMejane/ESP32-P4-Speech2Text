// SPDX-License-Identifier: Apache-2.0
#include <cstdlib>
#include "led_pattern.hpp"
#include "unity.h"

using namespace dictation;

void setUp() {}
void tearDown() {}

static void steady(State s, Rgb want)
{
    for (uint32_t t = 0; t < 5000; t += 37) {
        const Rgb c = led_colour(s, t);
        TEST_ASSERT_EQUAL(want.r, c.r);
        TEST_ASSERT_EQUAL(want.g, c.g);
        TEST_ASSERT_EQUAL(want.b, c.b);
    }
}
static void ready_is_dim_green() { steady(State::Ready, {0, 12, 0}); }
static void listening_is_solid_red() { steady(State::Listening, {96, 0, 0}); }
static void finishing_is_amber() { steady(State::Finishing, {96, 40, 0}); }
static void booting_breathes_blue()
{
    int lo = 255, hi = 0, prev = led_colour(State::Booting, 0).b;
    for (uint32_t t = 0; t < BREATH_MS; t++) {
        const Rgb c = led_colour(State::Booting, t);
        TEST_ASSERT_EQUAL(0, c.r);
        TEST_ASSERT_EQUAL(0, c.g);
        TEST_ASSERT_LESS_OR_EQUAL(1, abs(c.b - prev)); // smooth
        prev = c.b;
        lo = c.b < lo ? c.b : lo;
        hi = c.b > hi ? c.b : hi;
        TEST_ASSERT_EQUAL(c.b, led_colour(State::Booting, t + BREATH_MS).b);
    }
    TEST_ASSERT_LESS_OR_EQUAL(1, abs(led_colour(State::Booting, 0).b - prev)); // and where it starts again
    TEST_ASSERT_EQUAL(4, lo); // never off
    TEST_ASSERT_EQUAL(96, hi);
}
static void error_blinks_red()
{
    for (uint32_t t = 0; t < 4 * BLINK_MS; t++) {
        const Rgb c = led_colour(State::Error, t);
        TEST_ASSERT_EQUAL(t / BLINK_MS % 2 ? 0 : 96, c.r);
        TEST_ASSERT_EQUAL(0, c.g);
        TEST_ASSERT_EQUAL(0, c.b);
    }
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(ready_is_dim_green);
    RUN_TEST(listening_is_solid_red);
    RUN_TEST(finishing_is_amber);
    RUN_TEST(booting_breathes_blue);
    RUN_TEST(error_blinks_red);
    return UNITY_END();
}
