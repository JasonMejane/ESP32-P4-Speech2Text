// SPDX-License-Identifier: Apache-2.0
// Expected values: kbdlayout.info KBDCAN (scancodes turned into HID usages by hand).
#include "keyboard_layout.hpp"
#include "unity.h"

using namespace keyboard;

void setUp() {}
void tearDown() {}

static void expect(char32_t c, uint8_t usage, uint8_t mods, bool caps)
{
    const auto k = cms_layout().find(c);
    char msg[24];
    snprintf(msg, sizeof msg, "U+%04X", (unsigned)c);
    TEST_ASSERT_TRUE_MESSAGE(k.has_value(), msg);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(usage, k->usage, msg);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(mods, k->modifiers, msg);
    TEST_ASSERT_EQUAL_MESSAGE(caps, k->caps_sensitive, msg);
}

static void letters()
{
    for (char32_t c = U'a'; c <= U'z'; c++)
        expect(c, 0x04 + (c - U'a'), MOD_NONE, true); // QWERTY
    for (char32_t c = U'A'; c <= U'Z'; c++)
        expect(c, 0x04 + (c - U'A'), MOD_LSHIFT, true);
}
static void digits_need_no_shift_and_ignore_caps()
{
    for (char32_t c = U'1'; c <= U'9'; c++)
        expect(c, 0x1e + (c - U'1'), MOD_NONE, false);
    expect(U'0', 0x27, MOD_NONE, false);
}
static void accented_letters_follow_caps()
{
    struct { char32_t lower, upper; uint8_t usage; } const t[] = {
        {U'é', U'É', 0x38}, {U'è', U'È', 0x34}, {U'à', U'À', 0x31},
        {U'ç', U'Ç', 0x30}, {U'ù', U'Ù', 0x64},
    };
    for (const auto &x : t) {
        expect(x.lower, x.usage, MOD_NONE, true);
        expect(x.upper, x.usage, MOD_LSHIFT, true);
    }
}
static void punctuation()
{
    expect(U' ', 0x2c, MOD_NONE, false);
    expect(U',', 0x36, MOD_NONE, false);
    expect(U'\'', 0x36, MOD_LSHIFT, false);
    expect(U'.', 0x37, MOD_NONE, false);
    expect(U'"', 0x37, MOD_LSHIFT, false);
    expect(U';', 0x33, MOD_NONE, false);
    expect(U':', 0x33, MOD_LSHIFT, false);
    expect(U'?', 0x23, MOD_LSHIFT, false);
    expect(U'!', 0x1e, MOD_LSHIFT, false);
    expect(U'-', 0x2d, MOD_NONE, false);
    expect(U'_', 0x2d, MOD_LSHIFT, false);
    expect(U'=', 0x2e, MOD_NONE, false);
    expect(U'+', 0x2e, MOD_LSHIFT, false);
    expect(U'/', 0x35, MOD_NONE, false);
    expect(U'\\', 0x35, MOD_LSHIFT, false);
}
static void shifted_digits()
{
    const char32_t s[] = U"!@#$%?&*(";
    for (int i = 0; i < 9; i++)
        expect(s[i], 0x1e + i, MOD_LSHIFT, false);
    expect(U')', 0x27, MOD_LSHIFT, false);
}
static void altgr()
{
    expect(U'{', 0x24, MOD_RALT, false);
    expect(U'}', 0x25, MOD_RALT, false);
    expect(U'[', 0x26, MOD_RALT, false);
    expect(U']', 0x27, MOD_RALT, false);
    expect(U'<', 0x36, MOD_RALT, false);
    expect(U'>', 0x37, MOD_RALT, false);
    expect(U'|', 0x35, MOD_RALT, false);
}
static void not_typed()
{
    for (char32_t c : {U'^', U'`', U'~', U'\n', U'\t', U'\0', U'ê', U'中', U'\U0001f600', U'�'})
        TEST_ASSERT_FALSE(cms_layout().find(c).has_value());
}
static void every_other_printable_ascii_is_typed()
{
    for (char32_t c = 0x20; c < 0x7f; c++)
        if (c != U'^' && c != U'`' && c != U'~')
            TEST_ASSERT_TRUE(cms_layout().find(c).has_value());
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(letters);
    RUN_TEST(digits_need_no_shift_and_ignore_caps);
    RUN_TEST(accented_letters_follow_caps);
    RUN_TEST(punctuation);
    RUN_TEST(shifted_digits);
    RUN_TEST(altgr);
    RUN_TEST(not_typed);
    RUN_TEST(every_other_printable_ascii_is_typed);
    return UNITY_END();
}
