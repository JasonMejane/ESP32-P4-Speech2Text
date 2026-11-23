// SPDX-License-Identifier: Apache-2.0
// The independent check: what this PC's xkb ca(multix) types for each key of the table, with CapsLock off and on.
#include <xkbcommon/xkbcommon.h>
#include "keyboard_layout.hpp"
#include "unity.h"

using namespace keyboard;

static xkb_context *ctx;
static xkb_keymap *map;

void setUp() {}
void tearDown() {}

// HID usage to evdev key code, for the keys a layout uses
static int evdev(uint8_t u)
{
    static const uint8_t LETTERS[] = {30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44};
    if (u >= 0x04 && u <= 0x1d)
        return LETTERS[u - 0x04];
    if (u >= 0x1e && u <= 0x27)
        return 2 + (u - 0x1e);
    switch (u) {
    case 0x2c: return 57;
    case 0x2d: return 12;
    case 0x2e: return 13;
    case 0x2f: return 26;
    case 0x30: return 27;
    case 0x31: return 43;
    case 0x32: return 43;
    case 0x33: return 39;
    case 0x34: return 40;
    case 0x35: return 41;
    case 0x36: return 51;
    case 0x37: return 52;
    case 0x38: return 53;
    case 0x64: return 86;
    }
    return -1;
}
// what the Host types for the key, as a real keyboard would press it
static uint32_t typed(const KeyPress &k, bool caps)
{
    xkb_state *st = xkb_state_new(map);
    if (caps) {
        xkb_state_update_key(st, 58 + 8, XKB_KEY_DOWN);
        xkb_state_update_key(st, 58 + 8, XKB_KEY_UP);
    }
    uint8_t mods = k.modifiers;
    if (caps && k.caps_sensitive)
        mods ^= MOD_LSHIFT;
    if (mods & MOD_LSHIFT)
        xkb_state_update_key(st, 42 + 8, XKB_KEY_DOWN);
    if (mods & MOD_RALT)
        xkb_state_update_key(st, 100 + 8, XKB_KEY_DOWN);
    const int e = evdev(k.usage);
    TEST_ASSERT_GREATER_THAN(0, e);
    const uint32_t c = xkb_state_key_get_utf32(st, e + 8);
    xkb_state_unref(st);
    return c;
}
static void check(bool caps)
{
    int n = 0;
    for (char32_t c = 0x20; c < 0x250; c++) {
        const auto k = cms_layout().find(c);
        if (!k)
            continue;
        char msg[40];
        snprintf(msg, sizeof msg, "U+%04X caps %d", (unsigned)c, caps);
        TEST_ASSERT_EQUAL_HEX32_MESSAGE(c, typed(*k, caps), msg);
        n++;
    }
    TEST_ASSERT_EQUAL(92 + 10, n); // printable ASCII but ^ ` ~, and 10 accented letters
}
static void as_the_host_types_it() { check(false); }
static void as_the_host_types_it_under_caps_lock() { check(true); }

int main()
{
    ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    const xkb_rule_names names = {"evdev", "pc105", "ca", "multix", ""};
    map = xkb_keymap_new_from_names(ctx, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    UNITY_BEGIN();
    if (!map)
        return 1;
    RUN_TEST(as_the_host_types_it);
    RUN_TEST(as_the_host_types_it_under_caps_lock);
    xkb_keymap_unref(map);
    xkb_context_unref(ctx);
    return UNITY_END();
}
