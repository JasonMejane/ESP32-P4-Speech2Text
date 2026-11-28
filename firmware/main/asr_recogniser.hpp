// SPDX-License-Identifier: Apache-2.0
// The Model (the fork's asr_service) and the I2S microphone as the main loop's recogniser. No ESP-IDF here: tested on
// the PC against fakes of the asr::, transcript:: and i2s_microphone::is_ready() functions.
#pragma once

#include "recogniser.hpp"
#include "recogniser_watch.hpp"
#include "word_feed.hpp"

// The service's Transcript: each word copied out under its lock, so typing never holds it
class AsrTranscript final : public dictation::WordSource {
public:
    static constexpr size_t MAX_WORD_BYTES = 256; // longer is cut, at a character boundary

    uint32_t generation() override;
    uint32_t final_words() override;
    dictation::FinalWord word(uint32_t index) override;

private:
    char text_[MAX_WORD_BYTES];
};

class AsrRecogniser final : public dictation::Recogniser {
public:
    explicit AsrRecogniser(TextSink &sink) : feed_(sink) {}

    void start(uint32_t now_ms) override;
    void stop(uint32_t now_ms) override;
    void abort(uint32_t now_ms) override;
    dictation::RecogniserEvent poll(uint32_t now_ms) override;
    bool any_text() const override { return feed_.any_text(); }

private:
    dictation::RecogniserEvent type_last_words(dictation::RecogniserEvent event);
    dictation::RecogniserEvent take_pending();

    AsrTranscript transcript_;
    dictation::WordFeed feed_;
    dictation::RecogniserWatch watch_;
    bool stop_requested_ = false; // in this Press
    dictation::RecogniserEvent pending_ = dictation::RecogniserEvent::None; // the finish behind a typing failure
};
