// SPDX-License-Identifier: Apache-2.0
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include "dc_blocker.hpp"
#include "unity.h"

using namespace microphone;

void setUp() {}
void tearDown() {}

constexpr float RATE = 16000;
constexpr float CUTOFF = 60;
constexpr int32_t INT24_MAX = 0x7fffff;
constexpr int32_t INT24_MIN = -0x800000;
constexpr int SECOND = 16000;

static int32_t make_sine(double hz, int32_t amplitude, int index)
{
    return static_cast<int32_t>(std::lround(amplitude * std::sin(2 * M_PI * hz * index / RATE)));
}

static void feed_constant(DcBlocker &blocker, int32_t sample24, int count)
{
    for (int index = 0; index < count; index++)
        blocker.filter(sample24);
}

// The output's level against the input's, in dB, once the filter has settled
static float measure_gain_db(double hz)
{
    DcBlocker blocker(CUTOFF, RATE);
    double input_energy = 0;
    double output_energy = 0;
    for (int index = 0; index < 2 * SECOND; index++) {
        const int32_t input = make_sine(hz, 1000000, index);
        const int32_t output = blocker.filter(input);
        if (index < SECOND)
            continue;
        input_energy += static_cast<double>(input) * input;
        output_energy += static_cast<double>(output) * output;
    }
    return static_cast<float>(10 * std::log10(output_energy / input_energy));
}

static void a_constant_decays_to_zero_in_50_ms()
{
    DcBlocker blocker(CUTOFF, RATE);
    feed_constant(blocker, -283000, SECOND / 20);
    TEST_ASSERT_INT32_WITHIN(1, 0, blocker.filter(-283000));
}
static void silence_stays_silent()
{
    DcBlocker blocker(CUTOFF, RATE);
    feed_constant(blocker, 0, 100);
    TEST_ASSERT_EQUAL_INT32(0, blocker.filter(0));
}
static void a_step_passes_at_first()
{
    DcBlocker blocker(CUTOFF, RATE);
    TEST_ASSERT_EQUAL_INT32(100000, blocker.filter(100000));
}
static void speech_passes()
{
    TEST_ASSERT_FLOAT_WITHIN(0.5, 0, measure_gain_db(1000));
    TEST_ASSERT_FLOAT_WITHIN(0.5, 0, measure_gain_db(300));
}
static void the_cutoff_is_3_db_down() { TEST_ASSERT_FLOAT_WITHIN(0.5, -3, measure_gain_db(CUTOFF)); }
static void a_low_hum_is_cut() { TEST_ASSERT_LESS_THAN_FLOAT(-10, measure_gain_db(10)); }
static void a_full_scale_step_up_is_clamped()
{
    DcBlocker blocker(CUTOFF, RATE);
    feed_constant(blocker, INT24_MIN, SECOND);
    TEST_ASSERT_EQUAL_INT32(INT24_MAX, blocker.filter(INT24_MAX));
}
static void a_full_scale_step_down_is_clamped()
{
    DcBlocker blocker(CUTOFF, RATE);
    feed_constant(blocker, INT24_MAX, SECOND);
    TEST_ASSERT_EQUAL_INT32(INT24_MIN, blocker.filter(INT24_MIN));
}
static void a_full_scale_square_stays_in_24_bits()
{
    DcBlocker blocker(CUTOFF, RATE);
    for (int index = 0; index < SECOND; index++) {
        const int32_t output = blocker.filter(index % 2 ? INT24_MAX : INT24_MIN);
        TEST_ASSERT_TRUE(output >= INT24_MIN && output <= INT24_MAX);
    }
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(a_constant_decays_to_zero_in_50_ms);
    RUN_TEST(silence_stays_silent);
    RUN_TEST(a_step_passes_at_first);
    RUN_TEST(speech_passes);
    RUN_TEST(the_cutoff_is_3_db_down);
    RUN_TEST(a_low_hum_is_cut);
    RUN_TEST(a_full_scale_step_up_is_clamped);
    RUN_TEST(a_full_scale_step_down_is_clamped);
    RUN_TEST(a_full_scale_square_stays_in_24_bits);
    return UNITY_END();
}
