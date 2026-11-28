// SPDX-License-Identifier: Apache-2.0
#include "state_machine.hpp"
#include "unity.h"

using namespace dictation;

static StateMachine m;

void setUp() { m = StateMachine(); }
void tearDown() {}

static void in(State want) { TEST_ASSERT_EQUAL(static_cast<int>(want), static_cast<int>(m.state())); }
static void does(Action want, Action got) { TEST_ASSERT_EQUAL(static_cast<int>(want), static_cast<int>(got)); }
static void nothing(Action got) { does(Action::None, got); }

static void boot() { m.model_loaded(); m.mic_ready(); }
static void to_ready() { m.host_ready(true); boot(); in(State::Ready); }
static void to_listening(uint32_t at = 1000) { to_ready(); does(Action::StartListening, m.pressed(at)); in(State::Listening); }
static void to_finishing() { to_listening(); does(Action::StopListening, m.released()); in(State::Finishing); }

// ---- boot
static void boots() { in(State::Booting); }
static void ready_when_the_model_the_mic_and_the_host_are()
{
    nothing(m.host_ready(true));
    in(State::Booting);
    nothing(m.model_loaded());
    in(State::Booting);
    nothing(m.mic_ready());
    in(State::Ready);
}
static void the_mic_may_be_ready_before_the_model()
{
    m.host_ready(true);
    nothing(m.mic_ready());
    in(State::Booting);
    nothing(m.model_loaded());
    in(State::Ready);
}
static void booting_until_the_mic_without_a_host() { nothing(m.model_loaded()); in(State::Booting); }
static void a_press_while_the_mic_warms_up_is_ignored()
{
    m.host_ready(true);
    m.model_loaded();
    nothing(m.pressed(1));
    in(State::Booting);
    m.mic_ready();
    nothing(m.released());
    in(State::Ready);
}
static void a_failure_while_the_mic_warms_up_is_an_error()
{
    m.model_loaded();
    nothing(m.model_failed());
    in(State::Error);
    m.mic_ready();
    in(State::Error);
}
static void no_host_keyboard_is_an_error() { m.model_loaded(); nothing(m.mic_ready()); in(State::Error); }
static void recovers_when_the_host_sets_up_the_keyboard() { boot(); nothing(m.host_ready(true)); in(State::Ready); }
static void the_host_may_come_and_go_while_booting() { m.host_ready(true); nothing(m.host_ready(false)); in(State::Booting); m.host_ready(true); in(State::Booting); }
static void a_failed_model_is_an_error() { nothing(m.model_failed()); in(State::Error); }
static void a_failed_model_stays_an_error()
{
    m.model_failed();
    nothing(m.host_ready(true));
    in(State::Error);
    nothing(m.model_loaded());
    in(State::Error);
    nothing(m.pressed(5));
    in(State::Error);
}

// ---- a Press
static void a_press_listens() { to_listening(); }
static void release_finishes() { to_finishing(); }
static void a_transcript_ends_with_a_trailing_space() { to_finishing(); does(Action::TypeTrailingSpace, m.finished(true)); in(State::Ready); }
static void an_empty_transcript_types_no_space() { to_finishing(); nothing(m.finished(false)); in(State::Ready); }
static void presses_follow_each_other()
{
    for (int i = 0; i < 3; i++) {
        to_finishing();
        does(Action::TypeTrailingSpace, m.finished(true));
        in(State::Ready);
    }
}

// ---- a Press only counts if it starts in Ready
static void ignored_while_booting() { nothing(m.pressed(1)); in(State::Booting); nothing(m.released()); in(State::Booting); }
static void held_from_booting_does_not_start() { nothing(m.pressed(1)); to_ready(); nothing(m.tick(50)); in(State::Ready); nothing(m.released()); in(State::Ready); }
static void ignored_in_error() { boot(); nothing(m.pressed(1)); in(State::Error); nothing(m.released()); in(State::Error); }
static void ignored_while_finishing() { to_finishing(); nothing(m.pressed(2000)); in(State::Finishing); nothing(m.released()); in(State::Finishing); }
static void held_from_finishing_does_not_start()
{
    to_finishing();
    nothing(m.pressed(2000));
    m.finished(true);
    in(State::Ready);
    nothing(m.tick(3000));
    in(State::Ready);
    nothing(m.released());
    in(State::Ready);
}
static void a_second_press_edge_while_listening_is_ignored()
{
    to_listening(1000);
    nothing(m.pressed(100000));
    does(Action::StopListening, m.tick(1000 + StateMachine::PRESS_CAP_MS)); // the cap still from the first
}

// ---- Press Cap
static void the_cap_is_two_minutes() { TEST_ASSERT_EQUAL(120000, StateMachine::PRESS_CAP_MS); }
static void the_cap_acts_as_a_release()
{
    to_listening(1000);
    nothing(m.tick(1000 + StateMachine::PRESS_CAP_MS - 1));
    in(State::Listening);
    does(Action::StopListening, m.tick(1000 + StateMachine::PRESS_CAP_MS));
    in(State::Finishing);
}
static void the_release_after_the_cap_is_ignored()
{
    to_listening(1000);
    m.tick(1000 + StateMachine::PRESS_CAP_MS);
    nothing(m.released());
    in(State::Finishing);
    nothing(m.tick(1000 + 3 * StateMachine::PRESS_CAP_MS)); // once
    does(Action::TypeTrailingSpace, m.finished(true));
    in(State::Ready);
}
static void the_cap_holds_when_the_clock_wraps()
{
    to_listening(0xffffff00u);
    nothing(m.tick(0xffffff00u + StateMachine::PRESS_CAP_MS - 1));
    does(Action::StopListening, m.tick(0xffffff00u + StateMachine::PRESS_CAP_MS));
}
static void ticks_do_nothing_elsewhere() { nothing(m.tick(1000000)); in(State::Booting); to_ready(); nothing(m.tick(2000000)); in(State::Ready); }

// ---- the Host goes away
static void in_ready_it_is_an_error() { to_ready(); nothing(m.host_ready(false)); in(State::Error); nothing(m.host_ready(true)); in(State::Ready); }
static void while_listening_the_press_is_aborted() { to_listening(); does(Action::AbortPress, m.host_ready(false)); in(State::Error); }
static void while_finishing_the_press_is_aborted() { to_finishing(); does(Action::AbortPress, m.host_ready(false)); in(State::Error); }
static void after_an_abort_ready_waits_for_the_recogniser()
{
    to_listening();
    m.host_ready(false);
    nothing(m.host_ready(true));
    in(State::Error); // the old Press is still being flushed
    nothing(m.pressed(5000));
    in(State::Error);
    nothing(m.finished(true)); // no Trailing Space for an aborted Press
    in(State::Ready);
}
static void after_an_abort_ready_waits_for_the_host()
{
    to_listening();
    m.host_ready(false);
    nothing(m.finished(true));
    in(State::Error);
    nothing(m.host_ready(true));
    in(State::Ready);
}
static void the_release_after_an_abort_is_ignored() { to_listening(); m.host_ready(false); nothing(m.released()); in(State::Error); nothing(m.tick(999999)); in(State::Error); }
static void the_same_host_state_again_changes_nothing() { to_listening(); nothing(m.host_ready(true)); in(State::Listening); m.host_ready(false); nothing(m.host_ready(false)); in(State::Error); }

// ---- the recogniser fails
static void a_failure_while_listening_aborts() { to_listening(); does(Action::AbortPress, m.model_failed()); in(State::Error); nothing(m.finished(true)); in(State::Error); }
static void a_failure_while_finishing_aborts() { to_finishing(); does(Action::AbortPress, m.model_failed()); in(State::Error); }
static void a_failure_in_ready_is_an_error() { to_ready(); nothing(m.model_failed()); in(State::Error); }

// ---- stray events
static void a_stray_finished_is_ignored() { nothing(m.finished(true)); in(State::Booting); to_ready(); nothing(m.finished(true)); in(State::Ready); }
static void finished_while_listening_is_ignored() { to_listening(); nothing(m.finished(true)); in(State::Listening); }
static void the_model_again_changes_nothing() { to_listening(); nothing(m.model_loaded()); in(State::Listening); }
static void the_mic_again_changes_nothing() { to_listening(); nothing(m.mic_ready()); in(State::Listening); }

int main()
{
    UNITY_BEGIN();
    RUN_TEST(boots);
    RUN_TEST(ready_when_the_model_the_mic_and_the_host_are);
    RUN_TEST(the_mic_may_be_ready_before_the_model);
    RUN_TEST(booting_until_the_mic_without_a_host);
    RUN_TEST(a_press_while_the_mic_warms_up_is_ignored);
    RUN_TEST(a_failure_while_the_mic_warms_up_is_an_error);
    RUN_TEST(no_host_keyboard_is_an_error);
    RUN_TEST(recovers_when_the_host_sets_up_the_keyboard);
    RUN_TEST(the_host_may_come_and_go_while_booting);
    RUN_TEST(a_failed_model_is_an_error);
    RUN_TEST(a_failed_model_stays_an_error);
    RUN_TEST(a_press_listens);
    RUN_TEST(release_finishes);
    RUN_TEST(a_transcript_ends_with_a_trailing_space);
    RUN_TEST(an_empty_transcript_types_no_space);
    RUN_TEST(presses_follow_each_other);
    RUN_TEST(ignored_while_booting);
    RUN_TEST(held_from_booting_does_not_start);
    RUN_TEST(ignored_in_error);
    RUN_TEST(ignored_while_finishing);
    RUN_TEST(held_from_finishing_does_not_start);
    RUN_TEST(a_second_press_edge_while_listening_is_ignored);
    RUN_TEST(the_cap_is_two_minutes);
    RUN_TEST(the_cap_acts_as_a_release);
    RUN_TEST(the_release_after_the_cap_is_ignored);
    RUN_TEST(the_cap_holds_when_the_clock_wraps);
    RUN_TEST(ticks_do_nothing_elsewhere);
    RUN_TEST(in_ready_it_is_an_error);
    RUN_TEST(while_listening_the_press_is_aborted);
    RUN_TEST(while_finishing_the_press_is_aborted);
    RUN_TEST(after_an_abort_ready_waits_for_the_recogniser);
    RUN_TEST(after_an_abort_ready_waits_for_the_host);
    RUN_TEST(the_release_after_an_abort_is_ignored);
    RUN_TEST(the_same_host_state_again_changes_nothing);
    RUN_TEST(a_failure_while_listening_aborts);
    RUN_TEST(a_failure_while_finishing_aborts);
    RUN_TEST(a_failure_in_ready_is_an_error);
    RUN_TEST(a_stray_finished_is_ignored);
    RUN_TEST(finished_while_listening_is_ignored);
    RUN_TEST(the_model_again_changes_nothing);
    RUN_TEST(the_mic_again_changes_nothing);
    return UNITY_END();
}
