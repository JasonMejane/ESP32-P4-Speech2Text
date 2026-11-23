// SPDX-License-Identifier: Apache-2.0
// The device's main loop: the Push-to-Talk Button's GPIO, the Host and the clock into the dictation controller, the
// debug console, the state on the LED.
#pragma once

#include <cstdint>
#include "dictation_controller.hpp"
#include "recogniser.hpp"
#include "status_led.hpp"
#include "text_sink.hpp"
#include "usb_keyboard.hpp"

class DictationApp {
public:
    DictationApp(UsbKeyboard &usb, StatusLed &led, TextSink &typer, dictation::Recogniser &recogniser,
                 dictation::Journal &journal)
        : usb_(usb), led_(led), controller_(recogniser, typer, journal) {}

    void start_task(); // on core 0: the Model's worker task has core 1

private:
    static void run_task(void *app);
    void run();
    void poll_console(uint32_t now_ms);
    void run_command(char key, uint32_t now_ms);
    void print_mic_level();
    void show_state(uint32_t now_ms);

    UsbKeyboard &usb_;
    StatusLed &led_;
    dictation::DictationController controller_;
    dictation::State shown_state_ = dictation::State::Booting;
};
