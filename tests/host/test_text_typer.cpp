// SPDX-License-Identifier: Apache-2.0
#include <string>
#include <vector>
#include "text_typer.hpp"
#include "unity.h"

using namespace keyboard;

namespace {

struct FakePort : KeyboardPort {
    struct Report { uint8_t mods, usage; };
    std::vector<Report> reports;
    std::u32string skips;
    std::vector<uint32_t> waits;
    bool caps = false;
    int caps_after = -1;   // CapsLock toggles once this many reports were sent
    int fail_at = -1;      // this report and the next ones fail
    bool send(uint8_t m, uint8_t u) override
    {
        if (fail_at >= 0 && static_cast<int>(reports.size()) >= fail_at)
            return false;
        reports.push_back({m, u});
        if (static_cast<int>(reports.size()) == caps_after)
            caps = !caps;
        return true;
    }
    bool caps_lock() const override { return caps; }
    void wait_ms(uint32_t ms) override { waits.push_back(ms); }
    void skipped(char32_t c) override { skips += c; }
};

FakePort port;

void expect(std::vector<FakePort::Report> want)
{
    TEST_ASSERT_EQUAL(want.size(), port.reports.size());
    for (size_t i = 0; i < want.size(); i++) {
        TEST_ASSERT_EQUAL_HEX8(want[i].mods, port.reports[i].mods);
        TEST_ASSERT_EQUAL_HEX8(want[i].usage, port.reports[i].usage);
    }
}
bool type(std::string_view s) { return TextTyper(cms_layout(), port).type(s); }

} // namespace

void setUp() { port = FakePort(); }
void tearDown() {}

static void empty() { TEST_ASSERT_TRUE(type("")); expect({}); }
static void press_then_release() { TEST_ASSERT_TRUE(type("a")); expect({{0, 0x04}, {0, 0}}); }
static void a_double_letter_is_released_between() { type("ll"); expect({{0, 0x0f}, {0, 0}, {0, 0x0f}, {0, 0}}); }
static void shift_is_in_the_same_report() { type("A"); expect({{MOD_LSHIFT, 0x04}, {0, 0}}); }
static void altgr() { type("["); expect({{MOD_RALT, 0x26}, {0, 0}}); }
static void utf8() { type("\xc3\xa9"); expect({{0, 0x38}, {0, 0}}); }

static void caps_lock_inverts_shift_for_letters()
{
    port.caps = true;
    type("aA\xc3\xa9");
    expect({{MOD_LSHIFT, 0x04}, {0, 0}, {0, 0x04}, {0, 0}, {MOD_LSHIFT, 0x38}, {0, 0}});
}
static void caps_lock_leaves_the_rest()
{
    port.caps = true;
    type("1?[");
    expect({{0, 0x1e}, {0, 0}, {MOD_LSHIFT, 0x23}, {0, 0}, {MOD_RALT, 0x26}, {0, 0}});
}
static void caps_lock_is_read_for_each_character()
{
    port.caps_after = 2; // after the first character
    type("aa");
    expect({{0, 0x04}, {0, 0}, {MOD_LSHIFT, 0x04}, {0, 0}});
}

static void what_cannot_be_typed_is_skipped_and_reported()
{
    TEST_ASSERT_TRUE(type("a~b\xe4\xb8\xad"));
    expect({{0, 0x04}, {0, 0}, {0, 0x05}, {0, 0}});
    TEST_ASSERT_TRUE(port.skips == U"~中");
}
static void malformed_utf8_is_skipped() { TEST_ASSERT_TRUE(type("\xff" "a")); expect({{0, 0x04}, {0, 0}}); TEST_ASSERT_TRUE(port.skips == U"�"); }
static void curly_quotes_and_dashes_become_plain()
{
    type("\xe2\x80\x98\xe2\x80\x99\xe2\x80\x9c\xe2\x80\x9d\xe2\x80\x93\xe2\x80\x94");
    expect({{MOD_LSHIFT, 0x36}, {0, 0}, {MOD_LSHIFT, 0x36}, {0, 0}, {MOD_LSHIFT, 0x37}, {0, 0}, {MOD_LSHIFT, 0x37}, {0, 0},
            {0, 0x2d}, {0, 0}, {0, 0x2d}, {0, 0}});
    TEST_ASSERT_TRUE(port.skips.empty());
}

static void five_ms_after_each_report()
{
    type("ab");
    TEST_ASSERT_EQUAL(4, port.waits.size());
    for (uint32_t w : port.waits)
        TEST_ASSERT_EQUAL(5, w);
}
static void the_delay_can_be_set()
{
    TextTyper(cms_layout(), port, 8).type("a");
    TEST_ASSERT_EQUAL(2, port.waits.size());
    TEST_ASSERT_EQUAL(8, port.waits[0]);
}

static void stops_when_the_host_goes_away()
{
    port.fail_at = 2;
    TEST_ASSERT_FALSE(type("abc"));
    expect({{0, 0x04}, {0, 0}});
}
static void a_failed_release_stops_too()
{
    port.fail_at = 1;
    TEST_ASSERT_FALSE(type("abc"));
    expect({{0, 0x04}});
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(empty);
    RUN_TEST(press_then_release);
    RUN_TEST(a_double_letter_is_released_between);
    RUN_TEST(shift_is_in_the_same_report);
    RUN_TEST(altgr);
    RUN_TEST(utf8);
    RUN_TEST(caps_lock_inverts_shift_for_letters);
    RUN_TEST(caps_lock_leaves_the_rest);
    RUN_TEST(caps_lock_is_read_for_each_character);
    RUN_TEST(what_cannot_be_typed_is_skipped_and_reported);
    RUN_TEST(malformed_utf8_is_skipped);
    RUN_TEST(curly_quotes_and_dashes_become_plain);
    RUN_TEST(five_ms_after_each_report);
    RUN_TEST(the_delay_can_be_set);
    RUN_TEST(stops_when_the_host_goes_away);
    RUN_TEST(a_failed_release_stops_too);
    return UNITY_END();
}
