// SPDX-License-Identifier: Apache-2.0
// Which of a Press's final words to type, and the spaces between them (spec, section 3). No ESP-IDF here: tested on
// the PC.
#pragma once

#include <cstdint>
#include <string_view>
#include "text_sink.hpp"

namespace dictation {

// One final word of the Transcript, as the recogniser gives it (transcript::Word)
struct FinalWord {
    std::string_view text;
    bool space; // false before punctuation
    bool cont;  // the rest of the word before it, split by the decoder's word time-out
};

// The recogniser's Transcript, cleared when it takes a Press's start
class WordSource {
public:
    virtual ~WordSource() = default;
    virtual uint32_t generation() = 0;           // changes when the Transcript is cleared
    virtual uint32_t final_words() = 0;
    virtual FinalWord word(uint32_t index) = 0; // index < final_words(); its text valid until the next call
};

class WordFeed {
public:
    explicit WordFeed(TextSink &sink) : sink_(sink) {}

    // A Press began; generation: the Transcript's when the recogniser was asked to start, before it clears it
    void start(uint32_t generation);
    void abort(); // nothing more is typed in this Press
    // The new final words; false: the sink failed, and nothing more is typed in this Press
    bool type_new_words(WordSource &source);
    bool any_text() const { return typed_ > 0; }

private:
    bool is_typing(WordSource &source) const;
    bool type_words_from(WordSource &source);
    bool type_word(const FinalWord &word);
    bool needs_space(const FinalWord &word) const;
    bool stop();

    TextSink &sink_;
    uint32_t generation_ = 0;
    uint32_t typed_ = 0;   // words of this Press
    bool stopped_ = true;  // no Press yet, or aborted
};

} // namespace dictation
