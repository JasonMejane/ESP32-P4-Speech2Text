// SPDX-License-Identifier: Apache-2.0
#include "dictation_app.hpp"

#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "i2s_microphone.hpp"
#include "led_pattern.hpp"
#include "pins.hpp"

using dictation::Action;
using dictation::Edge;
using dictation::RecogniserEvent;
using dictation::State;

static const char *TAG = "app";

namespace {

constexpr uint32_t LOOP_MS = 5;
constexpr uint32_t TASK_STACK = 8192;
// Above the main task (1), which computes the Model's chunks on core 0; below TinyUSB's task (5) and the audio task (7)
constexpr UBaseType_t TASK_PRIORITY = 4;
constexpr BaseType_t TASK_CORE = 0;

uint32_t now_ms() { return pdTICKS_TO_MS(xTaskGetTickCount()); }

const char *state_name(State state)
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
    ESP_LOGI(TAG, "state: %s", state_name(shown_state_));
    if (xTaskCreatePinnedToCore(run_task, "dictation", TASK_STACK, this, TASK_PRIORITY, nullptr, TASK_CORE) != pdPASS)
        ESP_LOGE(TAG, "no memory for the dictation task");
}

void DictationApp::run_task(void *app) { static_cast<DictationApp *>(app)->run(); }

void DictationApp::run()
{
    for (;;) {
        const uint32_t now = now_ms();
        poll_host(now);
        poll_button(now);
        run_action(machine_.tick(now), now);
        poll_recogniser(now);
        poll_console(now);
        show_state(now_ms());
        vTaskDelay(pdMS_TO_TICKS(LOOP_MS));
    }
}

void DictationApp::poll_host(uint32_t now_ms)
{
    const bool ready = usb_.ready();
    if (ready == host_ready_)
        return;
    host_ready_ = ready;
    ESP_LOGI(TAG, "Host keyboard: %s", ready ? "ready" : "not ready");
    run_action(machine_.host_ready(ready), now_ms);
}

void DictationApp::poll_button(uint32_t now_ms)
{
    const Edge edge = button_.sample(gpio_get_level(pins::BUTTON) == 0, now_ms);
    if (edge == Edge::Pressed)
        return press_button(now_ms);
    if (edge == Edge::Released)
        release_button(now_ms);
}

void DictationApp::press_button(uint32_t now_ms)
{
    ESP_LOGI(TAG, "button down");
    run_action(machine_.pressed(now_ms), now_ms);
}

void DictationApp::release_button(uint32_t now_ms)
{
    ESP_LOGI(TAG, "button up");
    run_action(machine_.released(), now_ms);
}

void DictationApp::poll_recogniser(uint32_t now_ms)
{
    const RecogniserEvent event = recogniser_.poll(now_ms);
    if (event != RecogniserEvent::None)
        handle_event(event, now_ms);
}

void DictationApp::handle_event(RecogniserEvent event, uint32_t now_ms)
{
    switch (event) {
    case RecogniserEvent::ModelLoaded:
        ESP_LOGI(TAG, "Model loaded");
        return run_action(machine_.model_loaded(), now_ms);
    case RecogniserEvent::ModelFailed:
        return fail_model(now_ms, "the Model failed");
    case RecogniserEvent::FinishingTimedOut:
        return fail_model(now_ms, "Finishing timed out");
    case RecogniserEvent::TypingFailed:
        return fail_typing(now_ms);
    case RecogniserEvent::PressFinished:
        ESP_LOGI(TAG, "Press finished: %s", recogniser_.any_text() ? "text typed" : "nothing");
        return run_action(machine_.finished(recogniser_.any_text()), now_ms);
    case RecogniserEvent::None:
        return;
    }
}

void DictationApp::fail_model(uint32_t now_ms, const char *why)
{
    ESP_LOGE(TAG, "%s: Error until reboot", why);
    run_action(machine_.model_failed(), now_ms);
}

// As the Host lost; poll_host then reports it back if it is still there
void DictationApp::fail_typing(uint32_t now_ms)
{
    ESP_LOGW(TAG, "typing failed");
    host_ready_ = false;
    run_action(machine_.host_ready(false), now_ms);
}

void DictationApp::run_action(Action action, uint32_t now_ms)
{
    switch (action) {
    case Action::StartListening:
        return recogniser_.start(now_ms);
    case Action::StopListening:
        return recogniser_.stop(now_ms);
    case Action::TypeTrailingSpace:
        typer_.type(" "); // a Host gone is seen by poll_host
        return;
    case Action::AbortPress:
        ESP_LOGW(TAG, "Press aborted");
        return recogniser_.abort(now_ms);
    case Action::None:
        return;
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
        return fail_model(now_ms, "Model failure (faked)");
    if (key == 'l')
        print_mic_level();
}

void DictationApp::print_mic_level()
{
    microphone::Level level;
    if (!i2s_microphone::last_level(level)) {
        ESP_LOGI(TAG, "mic: no level yet (the microphone runs only once the Model is loaded)");
        return;
    }
    ESP_LOGI(TAG, "mic, last second: RMS %.1f dBFS, peak %.1f dBFS, %u samples clipped", level.rms_dbfs,
             level.peak_dbfs, static_cast<unsigned>(level.clipped));
}

void DictationApp::show_state(uint32_t now_ms)
{
    if (machine_.state() != shown_state_) {
        shown_state_ = machine_.state();
        ESP_LOGI(TAG, "state: %s", state_name(shown_state_));
    }
    led_.show(dictation::led_colour(shown_state_, now_ms));
}
