// SPDX-License-Identifier: Apache-2.0
#include "asr_recogniser.hpp"
#include <cstring>
#include "asr_service.hpp"
#include "i2s_microphone.hpp"
#include "transcript.hpp"

using dictation::FinalWord;
using dictation::RecogniserEvent;
using dictation::RecogniserStatus;

namespace {

bool is_loaded(asr::State state)
{
    return state == asr::IDLE || state == asr::LISTENING || state == asr::FINISHING;
}

// WAITING_MODEL with a reason: no card, no model or a damaged one. The service does not try the card again.
bool has_failed(asr::State state)
{
    return state == asr::FAILED || (state == asr::WAITING_MODEL && asr::waiting_reason()[0] != '\0');
}

RecogniserStatus read_status()
{
    const asr::State state = asr::state();
    RecogniserStatus status;
    status.loaded = is_loaded(state);
    status.failed = has_failed(state);
    status.mic_ready = i2s_microphone::is_ready();
    status.streams_done = asr::streams_done();
    return status;
}

bool is_continuation_byte(char byte) { return (static_cast<uint8_t>(byte) & 0xc0) == 0x80; }

// At most MAX_WORD_BYTES, without splitting a UTF-8 character
size_t fit_word_length(const char *text, size_t length)
{
    if (length <= AsrTranscript::MAX_WORD_BYTES)
        return length;
    size_t cut = AsrTranscript::MAX_WORD_BYTES;
    while (cut > 0 && is_continuation_byte(text[cut]))
        cut--;
    return cut;
}

} // namespace

uint32_t AsrTranscript::generation() { return transcript::generation(); }

uint32_t AsrTranscript::final_words()
{
    transcript::lock();
    const int count = transcript::words();
    transcript::unlock();
    return static_cast<uint32_t>(count);
}

FinalWord AsrTranscript::word(uint32_t index)
{
    transcript::lock();
    const transcript::Word &word = transcript::word(static_cast<int>(index));
    const char *text = transcript::text(word);
    const size_t length = fit_word_length(text, word.len);
    memcpy(text_, text, length);
    const FinalWord copy{{text_, length}, word.space, word.cont};
    transcript::unlock();
    return copy;
}

void AsrRecogniser::start(uint32_t)
{
    stop_requested_ = false;
    watch_.started(asr::streams_done());
    feed_.start(transcript_.generation());
    asr::request_start();
}

void AsrRecogniser::stop(uint32_t now_ms)
{
    stop_requested_ = true;
    watch_.stopping(now_ms);
    asr::request_stop();
}

// A second stop could reach the service after this stream, and end the next Press
void AsrRecogniser::abort(uint32_t now_ms)
{
    feed_.abort();
    if (!stop_requested_)
        stop(now_ms);
}

RecogniserEvent AsrRecogniser::poll(uint32_t now_ms)
{
    if (pending_ != RecogniserEvent::None)
        return take_pending();
    if (!feed_.type_new_words(transcript_))
        return RecogniserEvent::TypingFailed;
    return type_last_words(watch_.poll(read_status(), now_ms));
}

// The words made final by the stream's end. A failure first, so that the Press ends aborted.
RecogniserEvent AsrRecogniser::type_last_words(RecogniserEvent event)
{
    if (event != RecogniserEvent::PressFinished || feed_.type_new_words(transcript_))
        return event;
    pending_ = event;
    return RecogniserEvent::TypingFailed;
}

RecogniserEvent AsrRecogniser::take_pending()
{
    const RecogniserEvent event = pending_;
    pending_ = RecogniserEvent::None;
    return event;
}
