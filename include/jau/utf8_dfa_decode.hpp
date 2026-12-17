/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2008-2010 Bjoern Hoehrmann <bjoern@hoehrmann.de> (see details below)
 * Copyright (c) 2020 Gothel Software e.K.
 * Copyright (c) 2020 ZAFENA AB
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

#ifndef JAU_UTF8_DFA_DECODE_HPP_
#define JAU_UTF8_DFA_DECODE_HPP_

#include <string>
#include <cstdint>

#include <jau/utf8_common.hpp>
#include <jau/functional.hpp>

namespace jau::utf8::dfa {
    /** \addtogroup UTF8Utils
     *
     *  @{
     */

    inline static constexpr uint32_t DFA_UTF8_ACCEPT = 0;  ///< decode reached a new codepoint
    inline static constexpr uint32_t DFA_UTF8_REJECT = 12; ///< decode reached an invalid point

    /**
     * Decode one unsigned byte.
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
    uint32_t decode(uint32_t & state, uint32_t & codepoint, const uint32_t byte_value) noexcept;

    /**
     * Returns codepoint length of valid UTF-8 characters within buffer
     * in the range up to buffer_len or until EOS.
     *
     * In case a non UTF-8 character has been detected, std::string::npos is being returned.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     */
    size_t length(const uint8_t *buffer, const size_t buffer_len) noexcept;

    /**
     * Returns codepoint length of valid consecutive UTF-8 characters within buffer
     * in the range up to buffer_len or until EOS.
     *
     * In case a non UTF-8 character has been detected,
     * the content will be cut off and the decoding loop ends.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     */
    size_t valid_length(const uint8_t *buffer, const size_t buffer_len) noexcept;

    /**
     * Returns next codepoint of valid consecutive UTF-8 characters within buffer
     * in the range up to buffer_len or until EOS.
     *
     * The given `buffer` is increased by the number of consumed bytes
     * and `buffer_len` decreased accordingly.
     *
     * In case a non UTF-8 character has been detected, jau::utf8::CODEPOINT_INVALID is being returned
     * and caller should stop decoding.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     */
    uint32_t next_codepoint(const uint8_t *&buffer, size_t &buffer_len) noexcept;

    /**
     * \ingroup ByteUtils
     *
     * Returns all valid consecutive UTF-8 characters within buffer
     * in the range up to buffer_len or until EOS.
     *
     * In case a non UTF-8 character has been detected,
     * the content will be cut off and the decoding loop ends.
     *
     * Method utilizes a finite state machine detecting variable length UTF-8 codes.
     * See Bjoern Hoehrmann's site <http://bjoern.hoehrmann.de/utf-8/decoder/dfa/> for details.
     */
    std::string decode(const uint8_t *buffer, const size_t buffer_len) noexcept;

    /**
     * Visitor passed to process_codepoints
     * @param codepoint detected codepoint
     * @param cp_idx index of dected codepoint within stream
     * @return true to continue processing, otherwise processing will be aborted
     */
    typedef jau::function<bool(uint32_t codepoint, size_t cp_idx)> cp_visitor_t;

    struct ProcessResult {
        /** Number of processed codepoints. */
        size_t count;
        /** Pointer to next byte in buffer after processing ends. */
        const uint8_t *next;
    };

    /**
     * Processes all codepoints of given string
     * @param utf8 the string to process
     * @param visitor the callback to process each codepoint
     * @return number of processed codepoints and pointer to next byte in stream after processing ends
     */
    constexpr ProcessResult process_codepoints(std::u8string_view utf8, cp_visitor_t visitor) noexcept {
        size_t len = 0;
        uint32_t codepoint = 0;
        const uint8_t *data_next = reinterpret_cast<const uint8_t*>(utf8.data());
        size_t bytes_remaining = utf8.size();
        while (bytes_remaining > 0 && jau::utf8::CODEPOINT_INVALID != codepoint) {
            codepoint = jau::utf8::dfa::next_codepoint(data_next, bytes_remaining);
            if (!visitor(codepoint, len)) {
                return {.count=len, .next=data_next};
            }
            ++len;
        }
        return {.count=len, .next=data_next};
    }

    /**@}*/

} /* namespace jau */

#endif /* JAU_UTF8_DFA_DECODE_HPP_ */
