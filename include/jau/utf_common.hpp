/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2026 Gothel Software e.K.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
 * LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
 * OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
 * WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef JAU_UTF_COMMON_HPP_
#define JAU_UTF_COMMON_HPP_

#include <cstdint>
#include <limits>
#include <string>
#include <string_view>

#include <jau/string_util.hpp>

namespace jau::utf {
    /** @defgroup UTFUtils UTF Utilities
     * UTF utility functions.
     *
     * @{
     */

    inline constexpr uint32_t CODEPOINT_INVALID  = std::numeric_limits<uint32_t>::max();

    /**
     * Conversion from std::u8string_view (pointer from char8_t to char),
     * is allowed since [C++23 P2513R4](https://thephd.dev/_vendor/future_cxx/papers/d2513.html)
     * and hence even expected to be fine w/ C++20.
     */
    constexpr std::string_view make_stringview(std::u8string_view sv) noexcept {
        return std::string_view(reinterpret_cast<const char*>(sv.data()), sv.size());
    }

    /**
     * Conversion to std::u8string_view (pointer from char to char8_t),
     * is allowed since [C++23 P2513R4](https://thephd.dev/_vendor/future_cxx/papers/d2513.html)
     * and hence even expected to be fine w/ C++20.
     */
    constexpr std::u8string_view make_u8stringview(std::string_view sv) noexcept {
        return std::u8string_view(reinterpret_cast<const char8_t*>(sv.data()), sv.size());
    }

    /**
     * Encodes the given UTF-16 code units to UTF-8.
     *
     * Surrogate pairs are combined into a single code point.
     * Unpaired surrogates are encoded as-is using 3 bytes, preserving the
     * original code unit value, c.f. WTF-8.
     */
    constexpr std::string utf16ToUtf8(const std::u16string &u16) noexcept {
        std::string sb;
        const size_t len = u16.size();
        jau::reserve_string(sb, len + 1);
        size_t i = 0;
        while (i < len) {
            const uint32_t c = u16[i];
            if (c < 0x80u) {
                sb.push_back(char(c));
                ++i;
            } else if (c < 0x800u) {
                sb.push_back(char(0xC0u | (c >> 6)));
                sb.push_back(char(0x80u | (c & 0x3Fu)));
                ++i;
            } else if (c < 0xD800u || c >= 0xE000u) {
                sb.push_back(char(0xE0u | (c >> 12)));
                sb.push_back(char(0x80u | ((c >> 6) & 0x3Fu)));
                sb.push_back(char(0x80u | (c & 0x3Fu)));
                ++i;
            } else if (c < 0xDC00u && i + 1 < len && u16[i + 1] >= 0xDC00u && u16[i + 1] < 0xE000u) {
                const uint32_t cp = 0x10000u + ((c - 0xD800u) << 10) + (u16[i + 1] - 0xDC00u);
                sb.push_back(char(0xF0u | (cp >> 18)));
                sb.push_back(char(0x80u | ((cp >> 12) & 0x3Fu)));
                sb.push_back(char(0x80u | ((cp >> 6) & 0x3Fu)));
                sb.push_back(char(0x80u | (cp & 0x3Fu)));
                i += 2;
            } else {
                // Unpaired surrogate, encode code unit as-is
                sb.push_back(char(0xE0u | (c >> 12)));
                sb.push_back(char(0x80u | ((c >> 6) & 0x3Fu)));
                sb.push_back(char(0x80u | (c & 0x3Fu)));
                ++i;
            }
        }
        return sb;
    }

    /**
     * Returns the UTF-16 representation of the specified (unicode) `codepoint` symbol.
     *
     * The returned string can be inserted in any text.
     * @param codepoint the (unicode) `codepoint` symbol
     * @return the UTF-16 conforming result
     */
    constexpr std::u16string codepointToUTF16(const uint32_t codepoint) noexcept {
        std::u16string u16;
        if (codepoint < 0x10000u) {
            u16.push_back(char16_t(codepoint));
        } else {
            const uint32_t c = codepoint - 0x10000u;
            u16.push_back(char16_t(0xD800u + (c >> 10)));
            u16.push_back(char16_t(0xDC00u + (c & 0x3FFu)));
        }
        return u16;
    }

    /**
     * Returns the UTF-8 representation of the specified (unicode) `codepoint` symbol.
     *
     * The returned string can be inserted in any text.
     * @param codepoint the (unicode) `codepoint` symbol
     * @return the UTF-8 conforming result
     */
    constexpr std::string codepointToUTF8(const uint32_t codepoint) noexcept {
        return utf16ToUtf8(codepointToUTF16(codepoint));
    }

    /**
     * Returns true if given UTF codepoint is a printable (visible), otherwise false
     *
     * Take the result w/ a grain of salt. At least the underlying table tries to avoid false negatives,
     * i.e. is biased to return true here.
     *
     * The `Noncharacter_Code_Point` has been replace w/ the UCD spec w/ a reduced `noncharacter` comment tag.
     * A proper parser might help, but needs to be completed - see `build_tools/gen_unicode_nonprintable_table.cpp`.
     */
    bool is_printable(uint32_t codepoint) noexcept;

    /**@}*/

} /* namespace jau::utf */

/** \example test_utf01.cpp
 * This C++ unit test demonstrates UTF-8 decoding and codepoint handling.
 */

#endif /* JAU_UTF_COMMON_HPP_ */
