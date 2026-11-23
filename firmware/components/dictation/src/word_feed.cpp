// SPDX-License-Identifier: Apache-2.0
#include "word_feed.hpp"

namespace dictation {

void WordFeed::start(uint32_t generation)
{
    generation_ = generation;
    typed_ = 0;
    stopped_ = false;
}

void WordFeed::abort() { stopped_ = true; }

bool WordFeed::type_new_words(WordSource &source)
{
    if (!is_typing(source))
        return true;
    return type_words_from(source);
}

// The Transcript still the last Press's until the recogniser clears it
bool WordFeed::is_typing(WordSource &source) const { return !stopped_ && source.generation() != generation_; }

bool WordFeed::type_words_from(WordSource &source)
{
    while (typed_ < source.final_words()) {
        if (!type_word(source.word(typed_)))
            return stop();
        typed_++;
    }
    return true;
}

bool WordFeed::type_word(const FinalWord &word)
{
    if (needs_space(word) && !sink_.type(" "))
        return false;
    return sink_.type(word.text);
}

// The first word follows the last Press's Trailing Space
bool WordFeed::needs_space(const FinalWord &word) const { return typed_ > 0 && word.space && !word.cont; }

bool WordFeed::stop()
{
    stopped_ = true;
    return false;
}

} // namespace dictation
