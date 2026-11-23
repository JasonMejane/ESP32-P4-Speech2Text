// SPDX-License-Identifier: Apache-2.0
#include "button.hpp"

namespace dictation {

Edge Button::sample(bool down, uint32_t now_ms)
{
    if (!started_) {
        started_ = true;
        stable_ = last_ = down;
        since_ = now_ms;
        return Edge::None;
    }
    if (down != last_) {
        last_ = down;
        since_ = now_ms;
    }
    if (last_ == stable_ || now_ms - since_ < debounce_ms_)
        return Edge::None;
    stable_ = last_;
    return stable_ ? Edge::Pressed : Edge::Released;
}

} // namespace dictation
