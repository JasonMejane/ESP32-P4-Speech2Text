// SPDX-License-Identifier: Apache-2.0
// One pass of the device's main loop: the Host, the Push-to-Talk Button and the recogniser into the state machine, its
// Actions carried out. No ESP-IDF here: tested on the PC.
#pragma once

#include <cstdint>
#include "button.hpp"
#include "journal.hpp"
#include "recogniser.hpp"
#include "state_machine.hpp"
#include "text_sink.hpp"

namespace dictation {

class DictationController {
public:
    DictationController(Recogniser &recogniser, TextSink &typer, Journal &journal)
        : recogniser_(recogniser), typer_(typer), journal_(journal) {}

    void step(bool host_ready, bool button_down, uint32_t now_ms); // often; in order: Host, Button, tick, recogniser
    void fake_model_failure(uint32_t now_ms);                      // the debug console's 'f'
    State state() const { return machine_.state(); }

private:
    void update_host(bool ready, uint32_t now_ms);
    void update_button(bool down, uint32_t now_ms);
    void press(uint32_t now_ms);
    void release(uint32_t now_ms);
    void poll_recogniser(uint32_t now_ms);
    void handle_event(RecogniserEvent event, uint32_t now_ms);
    void finish_press(uint32_t now_ms);
    void run_action(Action action, uint32_t now_ms);
    void fail_model(const char *message, uint32_t now_ms);
    void fail_typing(uint32_t now_ms);

    Recogniser &recogniser_;
    TextSink &typer_;
    Journal &journal_;
    StateMachine machine_;
    Button button_;
    bool host_ready_ = false;
};

} // namespace dictation
