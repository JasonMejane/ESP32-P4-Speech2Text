// SPDX-License-Identifier: Apache-2.0
// The M5Stamp P4's pins for our parts (spec, section 4). G0/G1 are the 32 kHz crystal pins: free, because the RTC
// clock is the internal RC (CONFIG_RTC_CLK_SRC_INT_RC).
#pragma once

#include "driver/gpio.h"

namespace pins {

constexpr gpio_num_t BUTTON = GPIO_NUM_0;   // Push-to-Talk Button to GND, internal pull-up
constexpr gpio_num_t LED = GPIO_NUM_1;      // WS2812 DIN
constexpr gpio_num_t MIC_BCLK = GPIO_NUM_12; // MS3625 SCK (step 3)
constexpr gpio_num_t MIC_WS = GPIO_NUM_10;   // MS3625 WS (step 3)
constexpr gpio_num_t MIC_SD = GPIO_NUM_8;    // MS3625 SD (step 3); L/R to GND
// USB keyboard: D+ G27, D- G26 (fixed by the chip). SD card: see third_party/esp32-pie-asr and ADR 0003.

} // namespace pins
