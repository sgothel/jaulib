/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2008-2010 Bjoern Hoehrmann <bjoern@hoehrmann.de> (see details below)
 * Copyright (c) 2020-2026 Gothel Software e.K.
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

#ifndef JAU_UTF_DFA_DECODE_HPP_
#define JAU_UTF_DFA_DECODE_HPP_

#include <string>
#include <cstdint>

#include <jau/utf_common.hpp>
#include <jau/functional.hpp>

namespace jau::utf::dfa {
    /** \addtogroup UTFUtils
     *
     *  @{
     */

    inline static constexpr uint32_t DFA_UTF8_ACCEPT = 0;  ///< decode reached a new codepoint
    inline static constexpr uint32_t DFA_UTF8_REJECT = 12; ///< decode reached an invalid point

    /**
     * Decode one unsigned UTF-8 byte.
     *
     * Returns state
     * - DFA_UTF8_REJECT if stream has ended or has reached an invalid point.
     * - DFA_UTF8_ACCEPT if a new codepoint has been reached.
     * - Anything else requires caller to feed more unsigned bytes by calling function again.
     *
     * @param state accumulated state, resulting state will be written back
     * @param codepoint resulting codepoint
     * @param byte_value next unsigned byte to process, passed as uint32_t
     * @return the resulting state
     */
    uint32_t decode_u8(uint32_t & state, uint32_t & codepoint, const uint32_t byte_value) noexcept;

    /**
     * Returns number of codepoints of valid UTF-8 characters within data
     * in the range [data..data_end) or until an invalid codepoint has been reached.
     *
     * In case a non UTF-8 character has been detected, std::string::npos is being returned.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     * @param data pointing to the beginning of the string
     * @param data_end pointing to the character following the last character of the string
     * @return number of codepoints between [data..data_end)
     *         or std::string::npos if an invalid codepoint has been reached
     */
    size_t length_u8(const uint8_t *data, const uint8_t *data_end) noexcept;

    /// Convenient std::u8string_view wrapper of length_u8
    constexpr size_t length_u8(std::u8string_view text) noexcept {
        const uint8_t *data = reinterpret_cast<const uint8_t*>(text.data());
        const uint8_t *data_end = data + text.size();
        return length_u8(data, data_end);
    }
    /// Convenient std::string_view wrapper of length_u8
    constexpr size_t length_u8(std::string_view text) noexcept {
        const uint8_t *data = reinterpret_cast<const uint8_t*>(text.data());
        const uint8_t *data_end = data + text.size();
        return length_u8(data, data_end);
    }

    /**
     * Returns number of codepoints of valid consecutive UTF-8 characters within data
     * in the range [data..data_end) or until an invalid codepoint has been reached.
     *
     * In case a non UTF-8 character has been detected,
     * the content will be cut off and the decoding loop ends.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     * @param data pointing to the beginning of the string
     * @param data_end pointing to the character following the last character of the string
     * @return number of valid codepoints between [data..data_end)
     */
    size_t valid_length_u8(const uint8_t *data, const uint8_t *data_end) noexcept;

    /// Convenient std::u8string_view wrapper of valid_length_u8
    constexpr size_t valid_length_u8(std::u8string_view text) noexcept {
        const uint8_t *data = reinterpret_cast<const uint8_t*>(text.data());
        const uint8_t *data_end = data + text.size();
        return valid_length_u8(data, data_end);
    }
    /// Convenient std::string_view wrapper of valid_length_u8
    constexpr size_t valid_length_u8(std::string_view text) noexcept {
        const uint8_t *data = reinterpret_cast<const uint8_t*>(text.data());
        const uint8_t *data_end = data + text.size();
        return valid_length_u8(data, data_end);
    }

    /**
     * Returns next codepoint of valid consecutive UTF-8 characters within
     * range [data_next .. data_end) or an invalid codepoint has been reached.
     *
     * The given `data_next` is increased by the number of consumed bytes.
     *
     * In case a non UTF-8 character has been detected, jau::utf8::CODEPOINT_INVALID is being returned
     * and caller should stop decoding.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     *
     * @param data_next reference to a `uint8_t *` pointing to the next byte of the string, will be increased
     * @param data_end pointing to the character following the last character of the string
     * @return the next codepoint, or jau::utf8::CODEPOINT_INVALID
     */
    uint32_t next_codepoint_u8(const uint8_t *&data_next, const uint8_t *data_end) noexcept;

    /**
     * Returns all valid consecutive UTF-8 characters within data
     * range [data_next .. data_end) or an invalid codepoint has been reached.
     *
     * In case a non UTF-8 character has been detected,
     * the content will be cut off and the decoding loop ends.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     * @param data pointing to the beginning of the string
     * @param data_end pointing to the character following the last character of the string
     * @return UTF8 string within valid codepoint range
     */
    std::string decode_u8(const uint8_t *data, const uint8_t *data_end) noexcept;

    /// Convenient std::u8string_view wrapper of decode_u8
    constexpr std::string decode_u8(std::u8string_view text) noexcept {
        const uint8_t *data = reinterpret_cast<const uint8_t*>(text.data());
        const uint8_t *data_end = data + text.size();
        return decode_u8(data, data_end);
    }
    /// Convenient std::string_view wrapper of decode_u8
    constexpr std::string decode_u8(std::string_view text) noexcept {
        const uint8_t *data = reinterpret_cast<const uint8_t*>(text.data());
        const uint8_t *data_end = data + text.size();
        return decode_u8(data, data_end);
    }

    /**
     * Visitor passed to process_codepoints
     * @param codepoint detected codepoint
     * @param cp_idx index of dected codepoint within stream
     * @return true to continue processing, otherwise processing will be aborted
     */
    typedef jau::function<bool(uint32_t codepoint, size_t cp_idx)> cp_visitor_t;

    struct ProcessResultU8 {
        /** Number of processed codepoints. */
        size_t count;
        /** Pointer to next byte in data after processing ends. */
        const uint8_t *next;
    };

    /**
     * Processes all codepoints of given string
     * @param utf8 the string to process
     * @param visitor the callback to process each codepoint
     * @return number of processed codepoints and pointer to next byte in stream after processing ends
     */
    constexpr ProcessResultU8 process_codepoints_u8(std::u8string_view utf8, cp_visitor_t visitor) noexcept {
        size_t len = 0;
        uint32_t codepoint = 0;
        const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8.data());
        const uint8_t *data_end = data_next + utf8.size();
        while (data_next < data_end &&
               jau::utf::CODEPOINT_INVALID != (codepoint = jau::utf::dfa::next_codepoint_u8(data_next, data_end)) )
        {
            if (!visitor(codepoint, len)) {
                return {.count=len, .next=data_next};
            }
            ++len;
        }
        return {.count=len, .next=data_next};
    }

    /// Convenient std::string_view wrapper of process_codepoints_u8
    constexpr ProcessResultU8 process_codepoints_u8(std::string_view utf8, cp_visitor_t visitor) noexcept {
        return process_codepoints_u8(make_u8stringview(utf8), std::move(visitor));
    }

    /**@}*/

} /* namespace jau::utf::dfa */

/** \example test_utf01.cpp
 * This C++ unit test demonstrates UTF-8 decoding and codepoint handling.
 */

#endif /* JAU_UTF_DFA_DECODE_HPP_ */
