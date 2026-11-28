// SPDX-License-Identifier: Apache-2.0
#include "asr_setup.hpp"

#include "asr_service.hpp"
#include "i2s_microphone.hpp"
#include "p4sdcard.hpp"

namespace {

// spec, section 7: never redistributed; the user copies it to the card's top folder
constexpr const char *MODEL_FILE = "kroko-en-q24-v1.bin";
constexpr size_t MODEL_BYTES = 26651392;
constexpr uint32_t MODEL_CRC = 0xbd3ff13c;

struct BusSetting {
    int width, freq_khz;
};
// 20 MHz is the most the SU02G card accepts (Spike B); then slower, then 1-bit
constexpr BusSetting BUS_SETTINGS[] = {{4, 20000}, {4, 10000}, {1, 20000}};
constexpr int SETTING_COUNT = sizeof BUS_SETTINGS / sizeof BUS_SETTINGS[0];

// SDMMC slot 1 through the GPIO matrix, powered by the board's 3.3 V (ADR 0003, handover)
p4sdcard::Config build_card_config(const BusSetting &bus)
{
    p4sdcard::Config config;
    config.slot = 1;
    config.ldo_channel = -1;
    config.width = bus.width;
    config.freq_khz = bus.freq_khz;
    config.clk_pin = 23;
    config.cmd_pin = 21;
    config.d0_pin = 16; // GPIO22 is dead on this board
    config.d1_pin = 18;
    config.d2_pin = 17;
    config.d3_pin = 20;
    config.clk_drive = 0; // with sharper edges the card saw extra clocks in 4-bit mode
    config.internal_pullups = true;
    config.unstick = true;
    return config;
}

const p4sdcard::Config *build_card_configs()
{
    static p4sdcard::Config configs[SETTING_COUNT];
    for (int index = 0; index < SETTING_COUNT; index++)
        configs[index] = build_card_config(BUS_SETTINGS[index]);
    return configs;
}

} // namespace

void configure_asr()
{
    static asr::Microphone mic_driver;
    mic_driver.open = i2s_microphone::open;
    mic_driver.read = i2s_microphone::read;
    asr::Config config;
    config.model_file = MODEL_FILE;
    config.model_bytes = MODEL_BYTES;
    config.model_crc = MODEL_CRC;
    config.phrases_file = nullptr; // no phrase file read or written on the card: no phrase bias
    config.default_phrases = "";
    config.beam = 4;
    config.sd = build_card_configs();
    config.sd_n = SETTING_COUNT;
    config.microphone = &mic_driver;
    asr::configure(config);
}
