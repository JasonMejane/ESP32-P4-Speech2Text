// SPDX-License-Identifier: Apache-2.0
// The device's main loop: the Push-to-Talk Button, the Host, the recogniser and the debug console into the state
// machine, its Actions carried out, its state on the LED.
#pragma once

#include <cstdint>
#include "button.hpp"
#include "recogniser.hpp"
#include "state_machine.hpp"
#include "status_led.hpp"
#include "text_sink.hpp"
#include "usb_keyboard.hpp"

class DictationApp {
public:
    DictationApp(UsbKeyboard &usb, StatusLed &led, TextSink &typer, dictation::Recogniser &recogniser)
        : usb_(usb), led_(led), typer_(typer), recogniser_(recogniser) {}

    void start_task(); // on core 0: the Model's worker task has core 1

private:
    static void run_task(void *app);
    void run();
    void poll_host(uint32_t now_ms);
    void poll_button(uint32_t now_ms);
    void press_button(uint32_t now_ms);
    void release_button(uint32_t now_ms);
    void poll_recogniser(uint32_t now_ms);
    void poll_console(uint32_t now_ms);
    void run_command(char key, uint32_t now_ms);
    void handle_event(dictation::RecogniserEvent event, uint32_t now_ms);
    void run_action(dictation::Action action, uint32_t now_ms);
    void fail_model(uint32_t now_ms, const char *why);
    void fail_typing(uint32_t now_ms);
    void print_mic_level();
    void show_state(uint32_t now_ms);

    UsbKeyboard &usb_;
    StatusLed &led_;
    TextSink &typer_;
    dictation::Recogniser &recogniser_;
    dictation::StateMachine machine_;
    dictation::Button button_;
    bool host_ready_ = false;
    dictation::State shown_state_ = dictation::State::Booting;
};
