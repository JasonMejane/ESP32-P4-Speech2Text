// SPDX-License-Identifier: Apache-2.0
#include <cstdint>
#include "mic_samples.hpp"
#include "unity.h"

using namespace microphone;

void setUp() {}
void tearDown() {}

constexpr int32_t INT24_MAX = 0x7fffff;
constexpr int32_t INT24_MIN = -0x800000;
constexpr int32_t LOUDEST_UNCLIPPED = INT24_MAX / MIC_GAIN;
constexpr int32_t QUIETEST_UNCLIPPED = INT24_MIN / MIC_GAIN;

static void expect(int16_t want, int32_t slot) { TEST_ASSERT_EQUAL_INT16(want, convert_sample(slot)); }
static int32_t make_slot(int32_t sample24) { return sample24 * 256; }
static int32_t make_slot_from_pcm16(int32_t sample16) { return sample16 * 65536; }

static void silence() { expect(0, 0); }
static void the_slot_low_byte_is_ignored() { expect(0, 0xff); }
static void scaled_by_the_gain()
{
    expect(100 * MIC_GAIN, make_slot_from_pcm16(100));
    expect(-100 * MIC_GAIN, make_slot_from_pcm16(-100));
}
static void the_smallest_step()
{
    const int32_t smallest = (256 + MIC_GAIN - 1) / MIC_GAIN;
    expect(1, make_slot(smallest));
    expect(0, make_slot(smallest - 1));
    expect(-1, make_slot(-1));
}

// ---- saturation
static void the_loudest_unclipped()
{
    expect(32767, make_slot(LOUDEST_UNCLIPPED));
    expect(-32768, make_slot(QUIETEST_UNCLIPPED));
}
static void just_over_clips()
{
    if (MIC_GAIN == 1)
        TEST_IGNORE_MESSAGE("nothing clips at unity gain");
    expect(32767, make_slot(LOUDEST_UNCLIPPED + 1));
    expect(-32768, make_slot(QUIETEST_UNCLIPPED - 1));
}
static void full_scale_clips() { expect(32767, INT32_MAX); expect(-32768, INT32_MIN); }

static void a_block()
{
    const int32_t slots[] = {0, make_slot_from_pcm16(100), INT32_MAX, INT32_MIN};
    int16_t pcm[4] = {1, 1, 1, 1};
    convert_samples(slots, pcm, 4);
    TEST_ASSERT_EQUAL_INT16(0, pcm[0]);
    TEST_ASSERT_EQUAL_INT16(100 * MIC_GAIN, pcm[1]);
    TEST_ASSERT_EQUAL_INT16(32767, pcm[2]);
    TEST_ASSERT_EQUAL_INT16(-32768, pcm[3]);
}
static void an_empty_block()
{
    int16_t pcm[1] = {7};
    convert_samples(nullptr, pcm, 0);
    TEST_ASSERT_EQUAL_INT16(7, pcm[0]);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(silence);
    RUN_TEST(the_slot_low_byte_is_ignored);
    RUN_TEST(scaled_by_the_gain);
    RUN_TEST(the_smallest_step);
    RUN_TEST(the_loudest_unclipped);
    RUN_TEST(just_over_clips);
    RUN_TEST(full_scale_clips);
    RUN_TEST(a_block);
    RUN_TEST(an_empty_block);
    return UNITY_END();
}
