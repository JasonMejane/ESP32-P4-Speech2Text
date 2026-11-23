// SPDX-License-Identifier: Apache-2.0
// Firmware step 2 (spec, section 8): the Push-to-Talk Button, the status LED and the state machine. There is no Model
// yet: a stand-in "loads" in 3 s, and each Press types "press N" when it finishes. A Press shorter than 1 s types
// nothing, to show that an empty Press gets no Trailing Space. 'f' on the debug console fakes a Model failure.
#include <cstdio>
#include "button.hpp"
#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_pattern.hpp"
#include "pins.hpp"
#include "state_machine.hpp"
#include "status_led.hpp"
#include "usb_keyboard.hpp"

using namespace dictation;

static const char *TAG = "app";

namespace {

constexpr uint32_t LOOP_MS = 5;
constexpr uint32_t FAKE_LOAD_MS = 3000;   // the stand-in Model "loads" this long after boot
constexpr uint32_t FAKE_FINISH_MS = 2000; // the Model's word-finalisation delay (spec, section 3)
constexpr uint32_t FAKE_EMPTY_MS = 1000;  // a shorter Press "hears" nothing

const char *name(State s)
{
    switch (s) {
    case State::Booting: return "Booting";
    case State::Ready: return "Ready";
    case State::Listening: return "Listening";
    case State::Finishing: return "Finishing";
    case State::Error: return "Error";
    }
    return "?";
}

uint32_t now_ms() { return pdTICKS_TO_MS(xTaskGetTickCount()); }

// Stands in for the recogniser until step 4
class FakeRecogniser {
public:
    explicit FakeRecogniser(keyboard::TextTyper &typer) : typer_(typer) {}

    void start(uint32_t now)
    {
        presses_++;
        started_ = now;
    }
    void stop(uint32_t now)
    {
        finishing_ = true;
        stopped_ = now;
    }
    void abort() { finishing_ = false; }
    // When the "audio" is recognised: types it, and gives true with any_text
    bool poll(uint32_t now, bool &any_text)
    {
        if (!finishing_ || now - stopped_ < FAKE_FINISH_MS)
            return false;
        finishing_ = false;
        any_text = stopped_ - started_ >= FAKE_EMPTY_MS;
        if (any_text) {
            char text[24];
            snprintf(text, sizeof text, "press %u", (unsigned)presses_);
            typer_.type(text); // a Host gone is seen by the main loop
        }
        return true;
    }

private:
    keyboard::TextTyper &typer_;
    uint32_t presses_ = 0, started_ = 0, stopped_ = 0;
    bool finishing_ = false;
};

void start_button()
{
    gpio_config_t c = {};
    c.pin_bit_mask = 1ULL << pins::BUTTON;
    c.mode = GPIO_MODE_INPUT;
    c.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&c));
}

} // namespace

extern "C" void app_main(void)
{
    static UsbKeyboard usb;
    static StatusLed led;
    if (!usb.start() || !led.start())
        return;
    start_button();
    usb_serial_jtag_driver_config_t sj = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&sj));

    static keyboard::TextTyper typer(keyboard::cms_layout(), usb);
    static FakeRecogniser recogniser(typer);
    static StateMachine sm;
    Button button;
    ESP_LOGI(TAG, "step 2: button G%d, LED G%d. 'f': fake a Model failure", pins::BUTTON, pins::LED);

    // Carries out an Action. An abort is immediate here: the stand-in is idle at once.
    auto act = [&](Action a, uint32_t now) {
        while (a != Action::None) {
            switch (a) {
            case Action::StartListening:
                recogniser.start(now);
                a = Action::None;
                break;
            case Action::StopListening:
                recogniser.stop(now);
                a = Action::None;
                break;
            case Action::TypeTrailingSpace:
                typer.type(" ");
                a = Action::None;
                break;
            case Action::AbortPress:
                ESP_LOGW(TAG, "Press aborted");
                recogniser.abort();
                a = sm.finished(false);
                break;
            case Action::None:
                break;
            }
        }
    };

    const uint32_t boot = now_ms();
    bool loaded = false, was_host = false;
    State shown = sm.state();
    ESP_LOGI(TAG, "state: %s", name(shown));
    for (;;) {
        const uint32_t now = now_ms();
        if (!loaded && now - boot >= FAKE_LOAD_MS) {
            loaded = true;
            ESP_LOGI(TAG, "Model loaded (stand-in)");
            act(sm.model_loaded(), now);
        }
        if (const bool host = usb.ready(); host != was_host) {
            was_host = host;
            ESP_LOGI(TAG, "Host keyboard: %s", host ? "ready" : "not ready");
            act(sm.host_ready(host), now);
        }
        switch (button.sample(gpio_get_level(pins::BUTTON) == 0, now)) {
        case Edge::Pressed:
            ESP_LOGI(TAG, "button down");
            act(sm.pressed(now), now);
            break;
        case Edge::Released:
            ESP_LOGI(TAG, "button up");
            act(sm.released(), now);
            break;
        case Edge::None:
            break;
        }
        act(sm.tick(now), now);
        if (bool any_text = false; recogniser.poll(now, any_text)) {
            ESP_LOGI(TAG, "recognised: %s", any_text ? "text typed" : "nothing");
            act(sm.finished(any_text), now_ms());
        }
        char c;
        if (usb_serial_jtag_read_bytes(&c, 1, 0) == 1 && c == 'f') {
            ESP_LOGW(TAG, "Model failure (faked): Error until reboot");
            act(sm.model_failed(), now);
        }
        if (sm.state() != shown) {
            shown = sm.state();
            ESP_LOGI(TAG, "state: %s", name(shown));
        }
        led.show(led_colour(sm.state(), now_ms()));
        vTaskDelay(pdMS_TO_TICKS(LOOP_MS));
    }
}
