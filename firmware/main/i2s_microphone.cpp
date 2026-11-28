// SPDX-License-Identifier: Apache-2.0
#include "i2s_microphone.hpp"

#include <algorithm>
#include <atomic>
#include "driver/i2s_std.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mic_pipeline.hpp"
#include "mic_samples.hpp"
#include "pins.hpp"

static const char *TAG = "i2s_microphone";

namespace i2s_microphone {

namespace {

constexpr uint32_t SAMPLE_RATE = 16000;
constexpr uint32_t DMA_BUFFERS = 8;
constexpr uint32_t DMA_FRAMES = 480; // 30 ms each: 240 ms in all, as p4mic
constexpr int MAX_READ = 800;        // the service's audio task reads 50 ms at a time
constexpr uint32_t READ_ERROR_PAUSE_MS = 10;

i2s_chan_handle_t s_channel = nullptr;
std::atomic<uint32_t> s_overflows{0};
uint32_t s_overflows_seen = 0;
bool s_read_error_logged = false;
microphone::MicPipeline s_pipeline{SAMPLE_RATE};
std::atomic<bool> s_ready{false}; // s_pipeline is the audio task's only

// The driver drops its oldest buffer when the reader is late
bool IRAM_ATTR count_overflow(i2s_chan_handle_t, i2s_event_data_t *, void *)
{
    s_overflows++;
    return false;
}

i2s_std_config_t build_std_config()
{
    i2s_std_config_t config = {};
    config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE);
    config.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
    config.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT; // L/R tied to GND
    config.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    config.gpio_cfg.bclk = pins::MIC_BCLK;
    config.gpio_cfg.ws = pins::MIC_WS;
    config.gpio_cfg.dout = I2S_GPIO_UNUSED;
    config.gpio_cfg.din = pins::MIC_SD;
    return config;
}

esp_err_t create_channel()
{
    i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    channel.dma_desc_num = DMA_BUFFERS;
    channel.dma_frame_num = DMA_FRAMES;
    return i2s_new_channel(&channel, nullptr, &s_channel);
}

esp_err_t start_channel()
{
    const i2s_std_config_t config = build_std_config();
    if (const esp_err_t error = i2s_channel_init_std_mode(s_channel, &config); error != ESP_OK)
        return error;
    i2s_event_callbacks_t callbacks = {};
    callbacks.on_recv_q_ovf = count_overflow;
    if (const esp_err_t error = i2s_channel_register_event_callback(s_channel, &callbacks, nullptr); error != ESP_OK)
        return error;
    return i2s_channel_enable(s_channel);
}

uint32_t take_lost()
{
    const uint32_t overflows = s_overflows.load();
    const uint32_t lost = (overflows - s_overflows_seen) * DMA_FRAMES;
    s_overflows_seen = overflows;
    return lost;
}

// The audio task (core 0, priority 7) calls read() again at once: without a pause it would starve the core
int fail_read(esp_err_t error)
{
    if (!s_read_error_logged)
        ESP_LOGE(TAG, "I2S read: %s", esp_err_to_name(error));
    s_read_error_logged = true;
    vTaskDelay(pdMS_TO_TICKS(READ_ERROR_PAUSE_MS));
    return 0;
}

void watch_ready()
{
    if (s_ready.load() || !s_pipeline.is_ready())
        return;
    s_ready = true;
    ESP_LOGI(TAG, "mic ready (start-up discard done)");
}

bool fail_open(esp_err_t error)
{
    ESP_LOGE(TAG, "I2S: %s", esp_err_to_name(error));
    return false;
}

} // namespace

bool open()
{
    if (const esp_err_t error = create_channel(); error != ESP_OK)
        return fail_open(error);
    if (const esp_err_t error = start_channel(); error != ESP_OK)
        return fail_open(error);
    ESP_LOGI(TAG, "MS3625: BCLK G%d, WS G%d, SD G%d, gain x%d", pins::MIC_BCLK, pins::MIC_WS, pins::MIC_SD,
             static_cast<int>(microphone::MIC_GAIN));
    return true;
}

int read(int16_t *pcm, int count, uint32_t *lost, uint32_t timeout_ms)
{
    static int32_t slots[MAX_READ];
    size_t bytes = 0;
    const size_t wanted = std::min(count, MAX_READ) * sizeof slots[0];
    const esp_err_t error = i2s_channel_read(s_channel, slots, wanted, &bytes, timeout_ms);
    *lost += take_lost();
    if (error != ESP_OK && error != ESP_ERR_TIMEOUT)
        return fail_read(error);
    const int samples = static_cast<int>(bytes / sizeof slots[0]);
    const auto written = static_cast<int>(s_pipeline.convert(slots, pcm, samples));
    watch_ready();
    return written;
}

bool is_ready() { return s_ready.load(); }

} // namespace i2s_microphone
