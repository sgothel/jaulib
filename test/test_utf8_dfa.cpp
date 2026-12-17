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
#include "jau/utf8_common.hpp"

#include <jau/utf8_dfa_decode.hpp>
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


/**/
TEST_CASE( "UTF8 DFA Decode Test 00", "[utf8][utf8::dfa][decode]" ) {
    {
        // jau::utf8::dfa::length_valid
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "01: [%u]: <%s>\n", idx, std::string_view(reinterpret_cast<const char*>(utf8.data()), utf8.size()));
            const size_t got = jau::utf8::dfa::valid_length(reinterpret_cast<const uint8_t*>(utf8.data()), utf8.size());
            CHECK(expected == got);
            ++idx;
        }
    }
    {
        // jau::utf8::dfa::length
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "02: [%u]: <%s>\n", idx, std::string_view(reinterpret_cast<const char*>(utf8.data()), utf8.size()));
            const size_t got = jau::utf8::dfa::length(reinterpret_cast<const uint8_t*>(utf8.data()), utf8.size());
            CHECK(expected == got);
            ++idx;
        }
    }
    {
        // uint32_t decode_one(const uint8_t **buffer, size_t &buffer_len) noexcept;
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "03: [%u]: <%s>, codepoints %u\n", idx, std::string_view(reinterpret_cast<const char*>(utf8.data()), utf8.size()), expected);
            size_t len = 0;
            uint32_t codepoint = 0;
            const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8.data());
            size_t bytes_remaining = utf8.size();
            while (bytes_remaining > 0 && jau::utf8::CODEPOINT_INVALID != codepoint) {
                const size_t bytes_pre = bytes_remaining;
                codepoint = jau::utf8::dfa::next_codepoint(data_next, bytes_remaining);
                // jau_fprintf(stderr, "- [%u]: <%#8x>, consumed %u, remaining %u\n", len, codepoint, bytes_pre-bytes_remaining, bytes_remaining);
                jau_fprintf(stderr, "- [%2u/%2u]: <%8.8x> '%s', consumed %u, remaining %u\n",
                    len, expected-1, codepoint, jau::utf8::codepointToUTF8(codepoint), bytes_pre-bytes_remaining, bytes_remaining);
                ++len;
            }
            CHECK(expected == len);
            CHECK(0 == bytes_remaining);
            ++idx;
        }
    }
    {
        // size_t utf8_process(std::u8string_view utf8, cp_visitor_cb visitor) noexcept
        size_t idx = 0;
        for (const auto& [utf8, expected] : utf8_cases) {
            jau_fprintf(stderr, "04: [%u]: <%s>, codepoints %u\n", idx, std::string_view(reinterpret_cast<const char*>(utf8.data()), utf8.size()), expected);
            const auto [len, next] = jau::utf8::dfa::process_codepoints(utf8, [expected](uint32_t codepoint, size_t cp_idx) -> bool {
                jau_fprintf(stderr, "- [%2u/%2u]: <%8.8x> '%s'\n", cp_idx, expected-1, codepoint, jau::utf8::codepointToUTF8(codepoint));
                return true;
            });
            CHECK(expected == len);
            ++idx;
        }
    }
}
