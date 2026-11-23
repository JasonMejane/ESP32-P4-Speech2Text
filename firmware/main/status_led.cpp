// SPDX-License-Identifier: Apache-2.0
#include "status_led.hpp"

#include "esp_log.h"
#include "led_strip.h"
#include "pins.hpp"

static const char *TAG = "status_led";

bool StatusLed::start()
{
    led_strip_config_t cfg = {};
    cfg.strip_gpio_num = pins::LED;
    cfg.max_leds = 1;
    cfg.led_model = LED_MODEL_WS2812;
    cfg.color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB;
    led_strip_rmt_config_t rmt = {};
    rmt.clk_src = RMT_CLK_SRC_DEFAULT;
    rmt.resolution_hz = 10 * 1000 * 1000;
    led_strip_handle_t h = nullptr;
    const esp_err_t e = led_strip_new_rmt_device(&cfg, &rmt, &h);
    if (e != ESP_OK) {
        ESP_LOGE(TAG, "RMT: %s", esp_err_to_name(e));
        return false;
    }
    strip_ = h;
    return true;
}

void StatusLed::show(dictation::Rgb c)
{
    if (!strip_ || (any_ && c.r == shown_.r && c.g == shown_.g && c.b == shown_.b))
        return;
    auto *h = static_cast<led_strip_handle_t>(strip_);
    if (led_strip_set_pixel(h, 0, c.r, c.g, c.b) == ESP_OK && led_strip_refresh(h) == ESP_OK) {
        shown_ = c;
        any_ = true;
    }
}
