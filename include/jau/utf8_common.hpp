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

#ifndef JAU_UTF8_COMMON_HPP_
#define JAU_UTF8_COMMON_HPP_

#include <limits>
#include <cstdint>
#include <string_view>

namespace jau::utf8 {
    /** @defgroup UTF8Utils UTF8 Utilities
     * UTF8 utility functions.
     *
     * @{
     */

    inline static constexpr uint32_t CODEPOINT_INVALID  = std::numeric_limits<uint32_t>::max();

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

    /**@}*/

} /* namespace jau */

#endif /* JAU_UTF8_COMMON_HPP_ */
