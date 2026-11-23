// SPDX-License-Identifier: Apache-2.0
#include "usb_keyboard.hpp"

#include <atomic>
#include <cstring>
#include "class/hid/hid_device.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"

static const char *TAG = "usb_keyboard";

namespace {

constexpr int64_t SEND_TIMEOUT_MS = 200; // the Host polls every 1 ms: this long without a poll, it is gone
std::atomic<uint8_t> s_leds{0};

// boot keyboard, no report ID
const uint8_t REPORT[] = {TUD_HID_REPORT_DESC_KEYBOARD()};

const char *STRINGS[] = {
    "\x09\x04", // English (0x0409)
    "Speech2Text",
    "Speech2Text Keyboard",
    "0001",
};

constexpr int CONFIG_LEN = TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN;
const uint8_t CONFIGURATION[] = {
    TUD_CONFIG_DESCRIPTOR(1, 1, 0, CONFIG_LEN, 0, 500),
    TUD_HID_DESCRIPTOR(0, 0, HID_ITF_PROTOCOL_KEYBOARD, sizeof REPORT, 0x81, 8, 1),
};

const tusb_desc_device_t DEVICE = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0,
    .bDeviceSubClass = 0,
    .bDeviceProtocol = 0,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = TINYUSB_ESPRESSIF_VID, // prototype only: not for a product
    .idProduct = 0x4004,
    .bcdDevice = 0x0100,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

} // namespace

extern "C" const uint8_t *tud_hid_descriptor_report_cb(uint8_t) { return REPORT; }

extern "C" uint16_t tud_hid_get_report_cb(uint8_t, uint8_t, hid_report_type_t, uint8_t *, uint16_t) { return 0; }

extern "C" void tud_hid_set_report_cb(uint8_t, uint8_t, hid_report_type_t type, const uint8_t *data, uint16_t n)
{
    if (type == HID_REPORT_TYPE_OUTPUT && n >= 1)
        s_leds = data[0];
}

bool UsbKeyboard::start()
{
    tinyusb_config_t c = TINYUSB_CONFIG_FULL_SPEED(nullptr, nullptr); // the P4's default is the high-speed port
    c.task.xCoreID = 0; // esp_tinyusb pins its task to core 1 by default, where the Model's worker would starve it
    c.descriptor.device = &DEVICE;
    c.descriptor.string = STRINGS;
    c.descriptor.string_count = sizeof STRINGS / sizeof STRINGS[0];
    c.descriptor.full_speed_config = CONFIGURATION;
    const esp_err_t e = tinyusb_driver_install(&c);
    if (e != ESP_OK)
        ESP_LOGE(TAG, "TinyUSB: %s", esp_err_to_name(e));
    return e == ESP_OK;
}

bool UsbKeyboard::ready() const { return tud_mounted() && !tud_suspended(); }

bool UsbKeyboard::send(uint8_t modifiers, uint8_t usage)
{
    const TickType_t t0 = xTaskGetTickCount();
    while (!tud_hid_ready()) {
        if (!ready() || xTaskGetTickCount() - t0 > pdMS_TO_TICKS(SEND_TIMEOUT_MS))
            return false;
        vTaskDelay(1);
    }
    const uint8_t keys[6] = {usage};
    return tud_hid_keyboard_report(0, modifiers, keys);
}

bool UsbKeyboard::caps_lock() const { return s_leds.load() & KEYBOARD_LED_CAPSLOCK; }

void UsbKeyboard::wait_ms(uint32_t ms)
{
    const TickType_t t = pdMS_TO_TICKS(ms);
    vTaskDelay(t ? t : 1);
}

void UsbKeyboard::skipped(char32_t c) { ESP_LOGW(TAG, "U+%04X: not on the keyboard layout, skipped", (unsigned)c); }

static_assert(configTICK_RATE_HZ == 1000, "the report delay needs 1 ms ticks");
