// SPDX-License-Identifier: Apache-2.0
#include "dictation_app.hpp"

#include "asr_service.hpp"
#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_pattern.hpp"
#include "pins.hpp"

using dictation::State;

static const char *TAG = "app";

namespace {

constexpr uint32_t LOOP_MS = 5;
constexpr uint32_t TASK_STACK = 8192;
// Above the main task (1), which computes the Model's chunks on core 0; below TinyUSB's task (5) and the audio task (7)
constexpr UBaseType_t TASK_PRIORITY = 4;
constexpr BaseType_t TASK_CORE = 0;

uint32_t read_now_ms() { return pdTICKS_TO_MS(xTaskGetTickCount()); }

bool is_mic_running()
{
    const asr::State state = asr::state();
    return state == asr::IDLE || state == asr::LISTENING || state == asr::FINISHING;
}

const char *name_state(State state)
{
    switch (state) {
    case State::Booting: return "Booting";
    case State::Ready: return "Ready";
    case State::Listening: return "Listening";
    case State::Finishing: return "Finishing";
    case State::Error: return "Error";
    }
    return "?";
}

void start_button()
{
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << pins::BUTTON;
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&config));
}

} // namespace

void DictationApp::start_task()
{
    start_button();
    ESP_LOGI(TAG, "button G%d, LED G%d. Console: 'l' mic level, 'f' fake a Model failure", pins::BUTTON, pins::LED);
    ESP_LOGI(TAG, "state: %s", name_state(shown_state_));
    if (xTaskCreatePinnedToCore(run_task, "dictation", TASK_STACK, this, TASK_PRIORITY, nullptr, TASK_CORE) != pdPASS)
        ESP_LOGE(TAG, "no memory for the dictation task");
}

void DictationApp::run_task(void *app) { static_cast<DictationApp *>(app)->run(); }

void DictationApp::run()
{
    for (;;) {
        const uint32_t now = read_now_ms();
        controller_.step(usb_.ready(), gpio_get_level(pins::BUTTON) == 0, now);
        poll_console(now);
        show_state(read_now_ms());
        vTaskDelay(pdMS_TO_TICKS(LOOP_MS));
    }
}

void DictationApp::poll_console(uint32_t now_ms)
{
    char key = 0;
    if (usb_serial_jtag_read_bytes(&key, 1, 0) == 1)
        run_command(key, now_ms);
}

void DictationApp::run_command(char key, uint32_t now_ms)
{
    if (key == 'f')
        return controller_.fake_model_failure(now_ms);
    if (key == 'l')
        print_mic_level();
}

void DictationApp::print_mic_level()
{
    if (!is_mic_running()) {
        ESP_LOGI(TAG, "mic: no level yet (the microphone runs only once the Model is loaded)");
        return;
    }
    const asr::Level level = asr::level();
    ESP_LOGI(TAG, "mic: RMS %.1f dBFS (last 50 ms), peak %.1f dBFS (held 1 s)%s, %u samples clipped since boot",
             level.rms_db, level.peak_db, level.clipping ? ", clipping" : "",
             static_cast<unsigned>(asr::stats().clipped));
}

void DictationApp::show_state(uint32_t now_ms)
{
    if (controller_.state() != shown_state_) {
        shown_state_ = controller_.state();
        ESP_LOGI(TAG, "state: %s", name_state(shown_state_));
    }
    led_.show(dictation::led_colour(shown_state_, now_ms));
}
