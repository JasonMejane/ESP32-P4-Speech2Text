// SPDX-License-Identifier: Apache-2.0
#include <cstdint>
#include "mic_samples.hpp"
#include "unity.h"

using namespace microphone;

void setUp() {}
void tearDown() {}

static void expect(int16_t want, int32_t slot) { TEST_ASSERT_EQUAL_INT16(want, convert_sample(slot)); }

static void the_gain_is_twelve_db() { TEST_ASSERT_EQUAL(4, MIC_GAIN); }
static void silence() { expect(0, 0); }
static void the_slot_low_byte_is_ignored() { expect(0, 0xff); }
static void four_times_louder() { expect(4000, 1000 * 65536); expect(-4000, -1000 * 65536); }
static void the_smallest_step() { expect(1, 64 * 256); expect(0, 63 * 256); expect(-1, -64 * 256); }

// ---- saturation
static void the_loudest_unclipped() { expect(32767, 0x1fffffff); expect(-32768, -0x20000000); }
static void just_over_clips() { expect(32767, 0x20000000); expect(-32768, -0x20000000 - 256); }
static void full_scale_clips() { expect(32767, INT32_MAX); expect(-32768, INT32_MIN); }

static void a_block()
{
    const int32_t slots[] = {0, 1000 * 65536, INT32_MAX, INT32_MIN};
    int16_t pcm[4] = {1, 1, 1, 1};
    convert_samples(slots, pcm, 4);
    TEST_ASSERT_EQUAL_INT16(0, pcm[0]);
    TEST_ASSERT_EQUAL_INT16(4000, pcm[1]);
    TEST_ASSERT_EQUAL_INT16(32767, pcm[2]);
    TEST_ASSERT_EQUAL_INT16(-32768, pcm[3]);
}
static void an_empty_block() { int16_t pcm[1] = {7}; convert_samples(nullptr, pcm, 0); TEST_ASSERT_EQUAL_INT16(7, pcm[0]); }

int main()
{
    UNITY_BEGIN();
    RUN_TEST(the_gain_is_twelve_db);
    RUN_TEST(silence);
    RUN_TEST(the_slot_low_byte_is_ignored);
    RUN_TEST(four_times_louder);
    RUN_TEST(the_smallest_step);
    RUN_TEST(the_loudest_unclipped);
    RUN_TEST(just_over_clips);
    RUN_TEST(full_scale_clips);
    RUN_TEST(a_block);
    RUN_TEST(an_empty_block);
    return UNITY_END();
}
