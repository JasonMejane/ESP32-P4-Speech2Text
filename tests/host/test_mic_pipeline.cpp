// SPDX-License-Identifier: Apache-2.0
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "mic_pipeline.hpp"
#include "mic_samples.hpp"
#include "unity.h"

using namespace microphone;

void setUp() {}
void tearDown() {}

constexpr uint32_t RATE = 16000;
constexpr size_t DISCARDED = RATE * STARTUP_DISCARD_MS / 1000;
constexpr size_t BLOCK = 800;

static int32_t make_slot(int32_t sample24) { return sample24 * 256; }

// A 1 kHz tone of pcm16_amplitude at MIC_GAIN 1, on a large DC offset
static std::vector<int32_t> make_tone_on_dc(size_t count, int32_t pcm16_amplitude)
{
    std::vector<int32_t> slots(count);
    for (size_t index = 0; index < count; index++) {
        const double tone = pcm16_amplitude * 256 * std::sin(2 * M_PI * 1000 * index / RATE);
        slots[index] = make_slot(-283000 + static_cast<int32_t>(std::lround(tone)));
    }
    return slots;
}

static size_t convert_in_blocks(MicPipeline &pipeline, const std::vector<int32_t> &slots, size_t block,
                                std::vector<int16_t> &pcm)
{
    size_t written = 0;
    for (size_t start = 0; start < slots.size(); start += block) {
        const size_t count = std::min(block, slots.size() - start);
        written += pipeline.convert(&slots[start], &pcm[written], count);
    }
    return written;
}

static void the_discard_is_one_second() { TEST_ASSERT_EQUAL_UINT32(RATE, DISCARDED); }
static void whole_blocks_dropped_for_the_first_second()
{
    MicPipeline pipeline(RATE);
    const std::vector<int32_t> slots(BLOCK, 0);
    std::vector<int16_t> pcm(BLOCK, 7);
    for (size_t block = 0; block < DISCARDED / BLOCK; block++)
        TEST_ASSERT_EQUAL_UINT32(0, pipeline.convert(slots.data(), pcm.data(), BLOCK));
    TEST_ASSERT_EQUAL_INT16(7, pcm[0]);
    TEST_ASSERT_EQUAL_UINT32(BLOCK, pipeline.convert(slots.data(), pcm.data(), BLOCK));
    TEST_ASSERT_EQUAL_INT16(0, pcm[0]);
}
static void the_discard_follows_the_rate()
{
    MicPipeline pipeline(2 * RATE);
    const std::vector<int32_t> slots(2 * DISCARDED, 0);
    std::vector<int16_t> pcm(2 * DISCARDED);
    TEST_ASSERT_EQUAL_UINT32(0, pipeline.convert(slots.data(), pcm.data(), 2 * DISCARDED));
    TEST_ASSERT_EQUAL_UINT32(1, pipeline.convert(slots.data(), pcm.data(), 1));
}
static void the_boundary_inside_a_block()
{
    MicPipeline pipeline(RATE);
    const std::vector<int32_t> slots(DISCARDED + 300, 0);
    std::vector<int16_t> pcm(slots.size());
    TEST_ASSERT_EQUAL_UINT32(300, convert_in_blocks(pipeline, slots, 750, pcm));
}
static void the_boundary_block_keeps_its_tail()
{
    MicPipeline pipeline(RATE);
    const std::vector<int32_t> slots(DISCARDED - 200, 0);
    std::vector<int16_t> pcm(BLOCK);
    TEST_ASSERT_EQUAL_UINT32(0, pipeline.convert(slots.data(), pcm.data(), slots.size()));
    TEST_ASSERT_EQUAL_UINT32(BLOCK - 200, pipeline.convert(slots.data(), pcm.data(), BLOCK));
}
static void an_empty_block_drops_nothing()
{
    MicPipeline pipeline(RATE);
    const std::vector<int32_t> slots(DISCARDED + 1, 0);
    std::vector<int16_t> pcm(slots.size());
    TEST_ASSERT_EQUAL_UINT32(0, pipeline.convert(slots.data(), pcm.data(), 0));
    TEST_ASSERT_EQUAL_UINT32(1, pipeline.convert(slots.data(), pcm.data(), DISCARDED + 1));
}

// ---- ready: the discard done
static void not_ready_at_first() { TEST_ASSERT_FALSE(MicPipeline(RATE).is_ready()); }
static void ready_at_the_last_dropped_sample()
{
    MicPipeline pipeline(RATE);
    const std::vector<int32_t> slots(DISCARDED, 0);
    std::vector<int16_t> pcm(slots.size());
    pipeline.convert(slots.data(), pcm.data(), DISCARDED - 1);
    TEST_ASSERT_FALSE(pipeline.is_ready());
    pipeline.convert(slots.data(), pcm.data(), 1);
    TEST_ASSERT_TRUE(pipeline.is_ready());
}
static void blocks_of_any_size_give_the_same_pcm()
{
    const std::vector<int32_t> slots = make_tone_on_dc(DISCARDED + 4000, 1000);
    std::vector<int16_t> whole(slots.size());
    std::vector<int16_t> pieces(slots.size());
    MicPipeline one_block(RATE);
    MicPipeline small_blocks(RATE);
    TEST_ASSERT_EQUAL_UINT32(4000, convert_in_blocks(one_block, slots, slots.size(), whole));
    TEST_ASSERT_EQUAL_UINT32(4000, convert_in_blocks(small_blocks, slots, 7, pieces));
    TEST_ASSERT_EQUAL_INT16_ARRAY(whole.data(), pieces.data(), 4000);
}
static void the_dc_offset_removed_by_the_end_of_the_discard()
{
    MicPipeline pipeline(RATE);
    const std::vector<int32_t> slots(DISCARDED + BLOCK, make_slot(-283000));
    std::vector<int16_t> pcm(slots.size(), 7);
    TEST_ASSERT_EQUAL_UINT32(BLOCK, convert_in_blocks(pipeline, slots, BLOCK, pcm));
    for (size_t index = 0; index < BLOCK; index++)
        TEST_ASSERT_EQUAL_INT16(0, pcm[index]);
}
static void the_tone_kept_with_the_gain()
{
    MicPipeline pipeline(RATE);
    const std::vector<int32_t> slots = make_tone_on_dc(DISCARDED + BLOCK, 1000);
    std::vector<int16_t> pcm(slots.size());
    convert_in_blocks(pipeline, slots, BLOCK, pcm);
    const int16_t peak = *std::max_element(pcm.begin(), pcm.begin() + BLOCK);
    TEST_ASSERT_INT16_WITHIN(1000 * MIC_GAIN / 20, 1000 * MIC_GAIN, peak);
}
static void full_scale_saturates()
{
    MicPipeline pipeline(RATE);
    std::vector<int32_t> slots(DISCARDED + 2, 0);
    slots[DISCARDED] = INT32_MIN;
    slots[DISCARDED + 1] = INT32_MAX;
    std::vector<int16_t> pcm(slots.size());
    TEST_ASSERT_EQUAL_UINT32(2, convert_in_blocks(pipeline, slots, BLOCK, pcm));
    TEST_ASSERT_EQUAL_INT16(-32768, pcm[0]);
    TEST_ASSERT_EQUAL_INT16(32767, pcm[1]);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(the_discard_is_one_second);
    RUN_TEST(whole_blocks_dropped_for_the_first_second);
    RUN_TEST(the_discard_follows_the_rate);
    RUN_TEST(the_boundary_inside_a_block);
    RUN_TEST(the_boundary_block_keeps_its_tail);
    RUN_TEST(an_empty_block_drops_nothing);
    RUN_TEST(not_ready_at_first);
    RUN_TEST(ready_at_the_last_dropped_sample);
    RUN_TEST(blocks_of_any_size_give_the_same_pcm);
    RUN_TEST(the_dc_offset_removed_by_the_end_of_the_discard);
    RUN_TEST(the_tone_kept_with_the_gain);
    RUN_TEST(full_scale_saturates);
    return UNITY_END();
}
