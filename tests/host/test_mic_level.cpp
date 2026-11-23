// SPDX-License-Identifier: Apache-2.0
#include <cstdint>
#include <vector>
#include "mic_level.hpp"
#include "unity.h"

using namespace microphone;

void setUp() {}
void tearDown() {}

namespace {

constexpr uint32_t WINDOW = 4;
constexpr float TOLERANCE_DB = 0.01f;

void expect_level(float rms_dbfs, float peak_dbfs, uint32_t clipped, const Level &level)
{
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE_DB, rms_dbfs, level.rms_dbfs);
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE_DB, peak_dbfs, level.peak_dbfs);
    TEST_ASSERT_EQUAL_UINT32(clipped, level.clipped);
}

void no_level_before_a_full_window()
{
    LevelMeter meter(WINDOW);
    const int16_t pcm[] = {1000, 1000, 1000};
    TEST_ASSERT_FALSE(meter.add(pcm, 3));
    expect_level(SILENCE_DBFS, SILENCE_DBFS, 0, meter.level());
}

void silence_is_the_floor()
{
    LevelMeter meter(WINDOW);
    const int16_t pcm[] = {0, 0, 0, 0};
    TEST_ASSERT_TRUE(meter.add(pcm, 4));
    expect_level(SILENCE_DBFS, SILENCE_DBFS, 0, meter.level());
}

void a_tenth_of_full_scale_is_minus_twenty_db()
{
    LevelMeter meter(WINDOW);
    const int16_t pcm[] = {3277, -3277, 3277, -3277};
    TEST_ASSERT_TRUE(meter.add(pcm, 4));
    expect_level(-20.0f, -20.0f, 0, meter.level());
}

void rms_is_below_the_peak()
{
    LevelMeter meter(WINDOW);
    const int16_t pcm[] = {16384, 0, 0, 0}; // peak -6 dB, mean square a quarter of it: rms -12 dB
    TEST_ASSERT_TRUE(meter.add(pcm, 4));
    expect_level(-12.04f, -6.02f, 0, meter.level());
}

void full_scale_counts_as_clipped()
{
    LevelMeter meter(WINDOW);
    const int16_t pcm[] = {32767, -32768, 32766, -32767};
    TEST_ASSERT_TRUE(meter.add(pcm, 4));
    TEST_ASSERT_EQUAL_UINT32(3, meter.level().clipped);
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE_DB, 0.0f, meter.level().peak_dbfs);
}

void a_window_spans_blocks()
{
    LevelMeter meter(WINDOW);
    const int16_t first[] = {3277, 3277, 3277};
    const int16_t second[] = {3277, 0};
    TEST_ASSERT_FALSE(meter.add(first, 3));
    TEST_ASSERT_TRUE(meter.add(second, 2));
    expect_level(-20.0f, -20.0f, 0, meter.level());
}

void each_window_starts_afresh()
{
    LevelMeter meter(WINDOW);
    const int16_t loud[] = {32767, 32767, 32767, 32767};
    const int16_t quiet[] = {3277, 3277, 3277, 3277};
    meter.add(loud, 4);
    TEST_ASSERT_TRUE(meter.add(quiet, 4));
    expect_level(-20.0f, -20.0f, 0, meter.level());
}

void the_last_full_window_is_kept()
{
    LevelMeter meter(WINDOW);
    const int16_t quiet[] = {3277, 3277, 3277, 3277};
    const int16_t loud[] = {32767, 32767};
    meter.add(quiet, 4);
    TEST_ASSERT_FALSE(meter.add(loud, 2));
    expect_level(-20.0f, -20.0f, 0, meter.level());
}

void one_second_by_default()
{
    LevelMeter meter;
    const std::vector<int16_t> second(16000, 3277);
    TEST_ASSERT_FALSE(meter.add(second.data(), 15999));
    TEST_ASSERT_TRUE(meter.add(second.data(), 1));
}

} // namespace

int main()
{
    UNITY_BEGIN();
    RUN_TEST(no_level_before_a_full_window);
    RUN_TEST(silence_is_the_floor);
    RUN_TEST(a_tenth_of_full_scale_is_minus_twenty_db);
    RUN_TEST(rms_is_below_the_peak);
    RUN_TEST(full_scale_counts_as_clipped);
    RUN_TEST(a_window_spans_blocks);
    RUN_TEST(each_window_starts_afresh);
    RUN_TEST(the_last_full_window_is_kept);
    RUN_TEST(one_second_by_default);
    return UNITY_END();
}
