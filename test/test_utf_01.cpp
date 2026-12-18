/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2026 Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this file,
 * you can obtain one at https://opensource.org/license/mit/.
 */
#include <cassert>
#include <cstring>
#include <string_view>

#include <jau/utf_common.hpp>
#include <jau/utf_dfa_decode.hpp>
#include <jau/debug.hpp>
#include <jau/functional.hpp>

#include <jau/test/catch2_ext.hpp>

namespace {
    struct Utf8Case {
        std::u8string_view utf8;
        size_t expected_length;
    };
}

// NOLINTBEGIN(modernize-use-designated-initializers)
static const std::vector<Utf8Case> utf8_cases = { // NOLINT(bugprone-throwing-static-initialization)
    // --- empty & ASCII (1-byte sequences) ---
    {u8"",                    0}, // 0
    {u8"a",                   1},
    {u8"hello",               5},
    {u8"The quick fox...",   16},

    // embedded NUL in string - should also work!
    {std::u8string_view(u8"ha\u0000ho\u0000hi", 8), 8},  // h a NUL h o NUL h i // 4

    // --- 2-byte sequences (U+0080..U+07FF) ---
    {u8"\u00E9",              1},  // é (e-acute, precomposed) // 5
    {u8"\u00F1o",             2},  // ño
    {u8"caf\u00E9",           4},  // café

    // --- 3-byte sequences (U+0800..U+FFFF, BMP) ---
    {u8"\u3042",              1},  // あ (hiragana a) // 8
    {u8"\u4F60\u597D",        2},  // 你好 (Chinese "hello")
    {u8"\u20AC",              1},  // € (euro sign)
    {u8"\u2603",              1},  // ☃ (snowman)

    // --- decomposed sequence: 2 codepoints, 1 grapheme ---
    {u8"e\u0301",             2},  // é as "e" + combining acute // 12

    // --- 4-byte sequences (supplementary planes) ---
    {u8"\U0001F30D",          1},  // 🌍 earth globe // 13
    {u8"\U0001F600\U0001F389", 2}, // 😀🎉
    {u8"\U0010FFFF",          1},  // highest valid codepoint

    // --- multi-codepoint "single emoji" traps ---
    {u8"\U0001F1EF\U0001F1F5", 2},  // 🇯🇵 flag: 2 regional indicators // 16
    {u8"\U0001F468\u200D\U0001F469\u200D\U0001F467", 5}, // 👨‍👩‍👧 family:
        // man + ZWJ + woman + ZWJ + girl = 5 codepoints, 1 grapheme

    // --- mixed everything ---
    {u8"h\u00E9llo \U0001F30D", 7},  // héllo 🌍    // 19
    {u8"\u4F60\u597D, \U0001F600! caf\u00E9", 11}
};
// NOLINTEND(modernize-use-designated-initializers)


TEST_CASE( "UTF8 DFA Decode Test 00", "[utf8][utf8::dfa][decode]" ) {
    {
        // jau::utf::dfa::length_valid
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "01: [%u]: <%s>\n", idx, jau::utf::make_stringview(utf8));
            const uint8_t *data = reinterpret_cast<const uint8_t*>(utf8.data());
            const uint8_t *data_end = data + utf8.size();
            const size_t got = jau::utf::dfa::valid_length_u8(data, data_end);
            CHECK(expected == got);
            ++idx;
        }
    }
    {
        // jau::utf::dfa::length
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "02: [%u]: <%s>\n", idx, jau::utf::make_stringview(utf8));
            const uint8_t *data = reinterpret_cast<const uint8_t*>(utf8.data());
            const uint8_t *data_end = data + utf8.size();
            const size_t got = jau::utf::dfa::length_u8(data, data_end);
            CHECK(expected == got);
            ++idx;
        }
    }
    {
        // uint32_t next_codepoint(const uint8_t *&data_next, const uint8_t *data_end)
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "03: [%u]: <%s>, codepoints %u\n", idx, std::string_view(reinterpret_cast<const char*>(utf8.data()), utf8.size()), expected);
            size_t len = 0;
            uint32_t codepoint = 0;
            const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8.data());
            const uint8_t *data_end = data_next + utf8.size();
            while (data_next < data_end &&
                   jau::utf::CODEPOINT_INVALID != (codepoint = jau::utf::dfa::next_codepoint_u8(data_next, data_end)) )
            {
                const bool printable = jau::utf::is_printable(codepoint);
                jau_fprintf(stderr, "- [%2u/%2u]: <%8.8x> '%s' p=%s, remaining %u\n",
                    len, expected-1, codepoint, printable ? jau::utf::codepointToUTF8(codepoint) : "", printable, data_end-data_next);
                ++len;
            }
            CHECK(expected == len);
            CHECK(data_next == data_end);
            ++idx;
        }
    }
    {
        // size_t utf8_process(std::u8string_view utf8, cp_visitor_cb visitor) noexcept
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "04: [%u]: <%s>, codepoints %u\n", idx, std::string_view(reinterpret_cast<const char*>(utf8.data()), utf8.size()), expected);
            const auto [len, next] = jau::utf::dfa::process_codepoints_u8(utf8, [expected](uint32_t codepoint, size_t cp_idx) -> bool {
                const bool printable = jau::utf::is_printable(codepoint);
                jau_fprintf(stderr, "- [%2u/%2u]: <%8.8x> '%s' p=%s\n",
                    cp_idx, expected-1, codepoint, printable ? jau::utf::codepointToUTF8(codepoint) : "", printable);
                return true;
            });
            CHECK(expected == len);
            ++idx;
        }
    }
}

TEST_CASE( "UTF Printable Codepoint Test 00", "[utf8][utf8][printable]" ) {
    CHECK(!jau::utf::is_printable(0));
    CHECK( jau::utf::is_printable('A'));
    CHECK( jau::utf::is_printable(0x1F600));  // 😀
    CHECK(!jau::utf::is_printable('\n'));
    CHECK(!jau::utf::is_printable(0x7F));     // DEL

    CHECK( jau::utf::is_printable(0x1FFF));   // just below surrogates
    CHECK( jau::utf::is_printable(0x200A));   // hair space (Zs — visible)
    CHECK(!jau::utf::is_printable(0x200B));   // zero-width space (Cf)
    CHECK( jau::utf::is_printable(0x20AC));   // €
    CHECK( jau::utf::is_printable(0x2122));   // ™ — was wrongly excluded before
    CHECK( jau::utf::is_printable(0x4E2D));   // 中

    CHECK(!jau::utf::is_printable(0xD800));   // first surrogate, surrogate half
    CHECK(!jau::utf::is_printable(0xDFFF));   // last surrogate
    CHECK(!jau::utf::is_printable(0xE000));   // first private use
    CHECK(!jau::utf::is_printable(0xF8FF));   // last private use
    CHECK( jau::utf::is_printable(0xF900));   // CJK ideograph, just past PUA

    CHECK(!jau::utf::is_printable(0x110000)); // out of range
}
