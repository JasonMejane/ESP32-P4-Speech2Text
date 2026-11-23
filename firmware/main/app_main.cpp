// SPDX-License-Identifier: Apache-2.0
// Firmware step 1 (spec, section 8): the HID keyboard types a fixed string. Nothing is typed by itself: 't' on the
// debug console (the board's own USB-C) starts a 5 s countdown, time to put the focus in a text editor.
#include <cstdio>
#include "driver/usb_serial_jtag.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "usb_keyboard.hpp"

static const char *TAG = "app";

static const char TEST_TEXT[] =
    "The quick brown fox jumps over the lazy dog. THE QUICK BROWN FOX! 0123456789 "
    "Mr. Quilter's gospel; \"quoted\", it\xe2\x80\x99s 5 + 4 = 9 / 10 - 1: (yes?) #1 $2 50% a&b x*y me@here [a] {b} <c> | \\ _ "
    "\xc3\xa9\xc3\xa8\xc3\xa0\xc3\xa7\xc3\xb9 \xc3\x89\xc3\x88\xc3\x80\xc3\x87\xc3\x99 hello book ";

extern "C" void app_main(void)
{
    static UsbKeyboard usb;
    if (!usb.start())
        return;
    usb_serial_jtag_driver_config_t sj = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&sj));
    static keyboard::TextTyper typer(keyboard::cms_layout(), usb);
    ESP_LOGI(TAG, "'t': type the test text after 5 s");
    bool was_ready = false, was_caps = false;
    for (;;) {
        const bool ready = usb.ready(), caps = usb.caps_lock();
        if (ready != was_ready)
            ESP_LOGI(TAG, "Host keyboard: %s", ready ? "ready" : "not ready");
        if (caps != was_caps)
            ESP_LOGI(TAG, "CapsLock %s", caps ? "on" : "off");
        was_ready = ready, was_caps = caps;
        char c;
        if (usb_serial_jtag_read_bytes(&c, 1, pdMS_TO_TICKS(50)) != 1 || c != 't')
            continue;
        for (int s = 5; s; s--) {
            ESP_LOGI(TAG, "typing in %d s", s);
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        const TickType_t t0 = xTaskGetTickCount();
        const bool ok = typer.type(TEST_TEXT);
        ESP_LOGI(TAG, "%s in %u ms", ok ? "typed" : "stopped: the Host is gone", (unsigned)pdTICKS_TO_MS(xTaskGetTickCount() - t0));
    }
}
