/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2021-2026 Gothel Software e.K.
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

#ifndef JAU_STRING_UTIL_HPP_
#define JAU_STRING_UTIL_HPP_

#include <algorithm>
#include <cctype>
#include <concepts>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <jau/byte_util.hpp>
#include <jau/cpp_lang_util.hpp>
#include <jau/exceptions.hpp>
#include <jau/int_math.hpp>
#include <jau/int_types.hpp>
#include <jau/ordered_atomic.hpp>
#include <jau/packed_attribute.hpp>
#include <jau/string_literal.hpp>
#include <jau/string_util_unsafe.hpp>
#include <jau/type_info.hpp>
#include <jau/type_concepts.hpp>

namespace jau {

    /** @defgroup StringUtils String Utilities
     *  String utilities for type conversion and manipulation.
     *
     * Further support is coming from \ref StringCFormat.
     *
     *  @{
     */

    /// Maximum net integral number decimal digits w/o separator, up to uint64_t max() or int64_t min()
    inline constexpr size_t max_digits_64bit_num10 = 24;

    /// Maximum net integral or floating-point number string len w/o EOS, including double, 64-bit octal, decimal and hexadecimal presentations.
    inline constexpr uint32_t max_digits_64bit_num8_10_16_sep = 32;

    /// Maximum net integral or floating-point number string len w/o EOS, including double, 64-bit binary, octal, decimal and hexadecimal presentations.
    inline constexpr uint32_t max_digits_64bit_num2_8_10_16_sep = 80;

    /// Default floating-point precision, value 6
    inline constexpr uint32_t default_float_precision = 6;

    inline bool is_ascii_code(int c) noexcept {
        return 0 != std::iscntrl(c) || 0 != std::isprint(c);
    }

    /**
     * Returns true if given char `c` is one of the following whitespace character:
     * - space (0x20, `` ``)
     * - form feed (0x0c, ``\f``)
     * - line feed (0x0a, ``\n``)
     * - carriage return (0x0d, ``\r``)
     * - horizontal tab (0x09, ``\t``)
     * - vertical tab (0x0b, ``\v``)
     */
    constexpr bool is_space(const char c) noexcept {
        switch(c) {
            case ' ': return true;
            case '\f': return true;
            case '\n': return true;
            case '\r': return true;
            case '\t': return true;
            case '\v': return true;
            default: return false;
        }
    }

    /// Returns true if given char `c` matches the char symbol range with the radix 16, 10 (default), 8 or 2
    template<const int radix=10>
    constexpr bool is_digit(const char c) noexcept {
        if constexpr (16 == radix) {
            return ('0' <= c && c <= '9')
                || ('A' <= c && c <= 'F')
                || ('a' <= c && c <= 'f');
        } else if constexpr (10 == radix) {
            return '0' <= c && c <= '9';
        } else if constexpr (8 == radix) {
            return '0' <= c && c <= '7';
        } else if constexpr (2 == radix) {
            return '0' <= c && c <= '1';
        } else {
            return false;
        }
    }
    /// Returns true if given char `c` matches the char symbol range with the radix 16, 10 (default), 8 or 2
    template<const int radix=10>
    constexpr bool is_digit(const char c, const char separator) noexcept {
        if( separator && separator == c ) {
            return true;
        }
        return is_digit<radix>(c);
    }
    /// Returns digit value of given char `c` matching the radix 16, 10, 8 or 2, `-1` on no match
    template<const int radix=10>
    constexpr int32_t digit(const uint8_t c) noexcept {
        if constexpr (16 == radix) {
            if ('0' <= c && c <= '9') {
                return c - '0';
            }
            if ('A' <= c && c <= 'F') {
                return c - 'A' + 10;
            }
            if ('a' <= c && c <= 'f') {
                return c - 'a' + 10;
            }
        } else if constexpr (10 == radix) {
            if ('0' <= c && c <= '9') {
                return c - '0';
            }
        } else if constexpr (8 == radix) {
            if ('0' <= c && c <= '7') {
                return c - '0';
            }
        } else if constexpr (2 == radix) {
            if ('0' <= c && c <= '1') {
                return c - '0';
            }
        }
        return -1;
    }

    /**
     * Returns a C++ String taken from buffer with maximum length of min(max_len, max_len).
     * <p>
     * The maximum length only delimits the string length and does not contain the EOS null byte.
     * An EOS null byte will will be added.
     * </p>
     * <p>
     * The source string within buffer is not required to contain an EOS null byte;
     * </p>
     */
    std::string get_string(const uint8_t *buffer, nsize_t const buffer_len, nsize_t const max_len);

    /** trim in place */
    void trimInPlace(std::string &s) noexcept;

    /** trim copy */
    std::string trim(const std::string &s);

    /** Split given string `str` at `separator` into the resulting std::vector excluding the separator sequence . */
    std::vector<std::string> split_string(std::string_view str, std::string_view separator);

    std::string &toLowerInPlace(std::string &s) noexcept;

    std::string toLower(const std::string &s);

    CXX_NO_INLINE
    constexpr std::string make_string(std::string_view v) noexcept {
        try {
            return std::string(v);
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return std::string();
        }
    }

    /** Simple std::string reserve wrapper w/ noexcept, returning true on success (no exception). */
    constexpr bool reserve_string(std::string &s, const size_t new_capacity) noexcept { // NOLINT(bugprone-exception-escape): rethrow_handled
        if (new_capacity <= s.capacity()) {
            return true;
        }
        try {
            s.reserve(new_capacity);
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return false;
        }
        return true;
    }

    /** Has GCC libstdc++ std::string w/ `__resize_and_overwrite` */
    template<typename T>
    concept string_set_size_gcc = jau::req::string_type<T> && requires(T t) {
        { t.__resize_and_overwrite(1, [](char *, size_t sz) noexcept -> size_t { return sz; }) } ->  std::same_as<void>;
    };
    /** A C++23 std::string w/ `resize_and_overwrite` */
    template<typename T>
    concept string_cpp23 = jau::req::string_type<T> && requires(T t) {
        { t.resize_and_overwrite(1, [](char *, size_t sz) noexcept -> size_t { return sz; }) } ->  std::same_as<void>;
    };

    /** A C++23 std::string w/ `resize_and_overwrite` or one w/ GCC libstc++ `__resize_and_overwrite` */
    template<typename T>
    concept string_resize_and_overwrite_any = string_cpp23<T> || string_set_size_gcc<T>;

    inline consteval bool string_has_resize_and_overwrite() noexcept { return string_resize_and_overwrite_any<std::string>; }

    // static_assert(true == string_has_resize_and_overwrite());
    // static_assert(true == string_set_size_gcc<std::string>);
    // static_assert(true == string_cpp23<std::string>);

    /**
     * std::string `resize_and_overwrite` wrapper for non C++23 GCC's `__reserve_setsize_string` variant.
     *
     * @tparam T a string_set_size_gcc
     * @param s the string to be modified
     * @param count maximal possible new size of the string
     * @param op function object used to set new contents of the string up to `count`
     * @return true if no exception has been caught, otherwise false
     */
    template<string_set_size_gcc T, typename Operation>
    requires (!string_cpp23<T>)
    constexpr bool string_resize_and_overwrite(T &s, size_t count, Operation op) noexcept {
        try {
            s.__resize_and_overwrite(count, op);
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return false;
        }
        return true;
    }
    /**
     * std::string `resize_and_overwrite` wrapper for C++23 `reserve_setsize_string` variant.
     *
     * @tparam T a string_cpp23
     * @param s the string to be modified
     * @param count maximal possible new size of the string
     * @param op function object used to set new contents of the string up to `count`
     * @return true if no exception has been caught, otherwise false
     */
    template<string_cpp23 T, typename Operation>
    constexpr bool string_resize_and_overwrite(T &s, size_t count, Operation op) noexcept {
        try {
            s.resize_and_overwrite(count, op);
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return false;
        }
        return true;
    }

    /**
     * Reserves `new_capacity` and appends `append_count` `append_char`
     *
     * @tparam T a string_resize_and_overwrite_any std::string
     * @param s the string to be resized
     * @param new_capacity the new capacity to reserve. Must be at least new_size+1 to explicitly cover EOS.
     * @param append_count the number of `append_char` to add, clipped to new_capacity-s.size().
     * @param append_char the char to add, defaults to <code>&nbsp;</code> (space)
     * @return true if no exception has been caught, otherwise false
     */
    template<string_resize_and_overwrite_any T>
    constexpr bool reserve_append_string(T &s, size_t new_capacity, size_t append_count, char append_char=' ') noexcept { // NOLINT(bugprone-exception-escape): rethrow handled
        const size_t osz = s.size();
        return string_resize_and_overwrite(s, new_capacity, [osz, n=min(append_count, new_capacity-osz), append_char](char *m, size_t) noexcept -> size_t {
            ::memset(m+osz, append_char, n);
            return osz+n;
        });
    }
    /**
     * Reserves `new_capacity` and appends `append_count` `append_char`
     *
     * This is the fallback method in case neither C++23 nor GCC's extension is available.
     *
     * @tparam T a non string_resize_and_overwrite_any std::string
     * @param s the string to be resized
     * @param new_capacity the new capacity to reserve. Must be at least new_size+1 to cover EOS.
     * @param append_count the number of `append_char` to add, clipped to new_capacity-s.size().
     * @param append_char the char to add, defaults to <code>&nbsp;</code> (space)
     * @return true if no exception has been caught, otherwise false
     */
    template<jau::req::string_type T>
    requires (!(string_resize_and_overwrite_any<T>))
    constexpr bool reserve_append_string(T &s, size_t new_capacity, size_t append_count, char append_char=' ') noexcept { // NOLINT(bugprone-exception-escape): rethrow handled
        try {
            s.reserve(new_capacity);
            s.append(min(append_count, new_capacity-s.size()), append_char);
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return false;
        }
        return true;
    }
    /**
     * Reserves `s.size()+append_count+1` and appends `append_count` `append_char`
     *
     * 1 byte is added for EOS in capacity.
     *
     * @param s the string to be resized
     * @param append_count the number of `append_char` to add.
     * @param append_char the char to add, defaults to <code>&nbsp;</code> (space)
     * @return true if no exception has been caught, otherwise false
     */
    CXX_ALWAYS_INLINE
    constexpr bool reserve_append_string2(std::string &s, size_t append_count, char append_char=' ') noexcept { // NOLINT(bugprone-exception-escape): rethrow handled
        return reserve_append_string(s, s.size()+append_count+1, append_count, append_char);
    }

    /**
     * Reserves `new_capacity` and sets string size to `new_size` *without* initialization using any `resize_and_overwrite_any`
     *
     * @tparam T a string_resize_and_overwrite_any std::string
     * @param s the string to be resized
     * @param new_capacity the new capacity to reserve.  Must be at least new_size+1 to explicitly cover EOS.
     * @param new_size the new size to be set, clipped to new_capacity.
     * @return true if no exception has been caught, otherwise false
     */
    template<string_resize_and_overwrite_any T>
    constexpr bool reserve_setsize_string(T &s, size_t new_capacity, size_t new_size) noexcept { // NOLINT(bugprone-exception-escape): rethrow handled
        return string_resize_and_overwrite(s, new_capacity, [sz=min(new_size, new_capacity)](char *, size_t) noexcept -> size_t { return sz; });
    }
    /**
     * Reserves `new_capacity` and sets string size to `new_size` *with* zero initialization of the added bytes.
     *
     * This is the fallback method in case neither C++23 nor GCC's extension is available.
     *
     * @tparam T a non string_resize_and_overwrite_any std::string
     * @param s the string to be resized
     * @param new_capacity the new capacity to reserve. Must be at least new_size+1 to explicitly cover EOS.
     * @param new_size the new size to be set, clipped to new_capacity.
     * @return true if no exception has been caught, otherwise false
     */
    template<jau::req::string_type T>
    requires (!(string_resize_and_overwrite_any<T>))
    constexpr bool reserve_setsize_string(T &s, size_t new_capacity, size_t new_size) noexcept { // NOLINT(bugprone-exception-escape): rethrow handled
        try {
            s.reserve(new_capacity);
            s.resize(min(new_size, new_capacity), 0);
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return false;
        }
        return true;
    }
    /**
     * Reserves `new_size+1` and sets string size to `new_size`.
     *
     * 1 byte is added for EOS in capacity.
     *
     * If available, a `resize_and_overwrite` implementation is being used *without* initialization of the added bytes.
     * Otherwise initialization *with * zero is utilized.
     *
     * @param s the string to be resized
     * @param new_size the new size to be set
     * @return true if no exception has been caught, otherwise false
     */
    CXX_ALWAYS_INLINE
    constexpr bool reserve_setsize_string(std::string &s, size_t new_size) noexcept { // NOLINT(bugprone-exception-escape): rethrow handled
        return reserve_setsize_string(s, new_size+1, new_size);
    }

    /**
     * Simple std::string append wrapper for given string-range w/ noexcept and `max_len` clipping
     * @param s   The string to append to
     * @param max_len maximum total length allowed for `s`
     * @param vbegin ptr to first char of string segment to append
     * @param vend ptr 1 char after string segment to append
     * @return true if no exception has been caught, otherwise false
     */
    constexpr bool append_string(std::string &s, size_t max_len, const char *vbegin, const char *vend) noexcept {
        try {
            const size_t osz = s.size();
            s.append(vbegin, jau::min(max_len > osz ? max_len - osz : 0, size_t(vend-vbegin)));
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return false;
        }
        return true;
    }
    /**
     * Simple std::string append wrapper for given string-range w/ noexcept
     * @param s   The string to append to
     * @param vbegin ptr to first char of string segment to append
     * @param vend ptr 1 char after string segment to append
     * @return true if no exception has been caught, otherwise false
     */
    CXX_ALWAYS_INLINE
    constexpr bool append_string(std::string &s, const char *vbegin, const char *vend) noexcept {
        return append_string(s, s.max_size(), vbegin, vend);
    }
    /**
     * Simple std::string append wrapper for given string_view w/ noexcept and `max_len` clipping
     * @param s   The string to append to
     * @param max_len maximum total length allowed for `s`
     * @param add A string_view to be appended from.
     * @return true if no exception has been caught, otherwise false
     */
    constexpr bool append_string(std::string &s, size_t max_len, std::string_view add) noexcept {
        try {
            const size_t osz = s.size();
            s.append(add.data(), jau::min(max_len > osz ? max_len - osz : 0, add.size())); // NOLINT(bugprone-suspicious-stringview-data-usage): handled
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
            return false;
        }
        return true;
    }
    /**
     * Simple std::string append wrapper for given string_view w/ noexcept and clipping to s.capacity()-1.
     *
     * This method *is* [AS-Safe](https://www.man7.org/linux/man-pages/man7/signal-safety.7.html),
     * it returns early if passed string `s` has not the required capacity.
     * @param s   The string to append to
     * @param add A string_view to be appended from.
     * @return true if no exception has been caught, otherwise false
     */
    constexpr bool append_string_cap(std::string &s, std::string_view add) noexcept {
        return append_string(s, s.capacity() - 1, add);
    }
    /**
     * Simple std::string append given string wrapper w/ noexcept, returning passed std::string `s`.
     * @param s   The string to append to
     * @param add A string_view to be appended from.
     */
    constexpr std::string& append_string(std::string &s, std::string_view add) noexcept {
        try {
            s.append(add.data(), add.size());
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
        }
        return s;
    }
    /**
     * Simple std::string append given string wrapper w/ noexcept, returning passed std::string `s`.
     * @param s   The string destination to append to
     * @param add string_view source to be appended.
     * @param pos The start-position of `add` to append.
     * @param n   The number of characters of `add` from `pos` to append.
     */
    constexpr std::string& append_string(std::string &s, std::string_view add, size_t pos, size_t n) noexcept {
        try {
            s.append(add, pos, n);
        } catch (...) {
            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
        }
        return s;
    }

    /**
    // *************************************************
    // *************************************************
    // *************************************************
     */

    enum class LoUpCase : bool {
        lower = false,
        upper = true
    };

    enum class PrefixOpt : bool {
        none = false,
        prefix = true
    };

    /**
     * Converts a given hexadecimal string representation, appending to a byte vector (lsb-first).
     *
     * In case a non valid hexadecimal digit appears in the given string,
     * conversion ends and fills the byte vector up until the violation.
     *
     * In case hexstr contains an odd number of hex-nibbles, it will be interpreted as follows
     * - 0xf[12] = 0x0f12 = { 0x12, 0x0f } - msb, 1st single low-nibble is most significant
     * -   [12]f = 0xf012 = { 0x12, 0xf0 } - lsb, last single high-nibble is most significant
     *
     * Even if complete==false, result holds the partial value if consumed_chars>0.
     *
     * You may use C++17 structured bindings to handle the pair.
     *
     * @param out the byte vector sink to append, lsb-first
     * @param hexstr the hexadecimal string representation
     * @param hexstr_len length of hextstr
     * @param byteOrder lb_endian_t::big for big-endian bytes in `hexstr` (default)
     * @param checkPrefix if True, checks for a leading `0x` and removes it, otherwise not.
     * @return pair [size_t consumed_chars, bool complete], i.e. consumed characters of string and completed=false if not fully consumed.
     */
    SizeBoolPair fromHexString(std::vector<uint8_t> &out, const char *hexstr, const size_t hexstr_len,
                               const lb_endian_t byteOrder = lb_endian_t::big, const Bool checkPrefix = Bool::True);

    /** See hexStringBytes() */
    inline SizeBoolPair fromHexString(std::vector<uint8_t> &out, const std::string_view hexstr,
                                      const lb_endian_t byteOrder = lb_endian_t::big, const Bool checkPrefix = Bool::True) {
        return jau::fromHexString(out, hexstr.data(), hexstr.length(), byteOrder, checkPrefix); // NOLINT(bugprone-suspicious-stringview-data-usage)
    }

    /**
     * Converts a given hexadecimal string representation, storing into a byte array(lsb-first).
     *
     * In case a non valid hexadecimal digit appears in the given string,
     * conversion ends and fills the byte vector up until the violation.
     *
     * In case hexstr contains an odd number of hex-nibbles, it will be interpreted as follows
     * - 0xf[12] = 0x0f12 = { 0x12, 0x0f } - msb, 1st single low-nibble is most significant
     * -   [12]f = 0xf012 = { 0x12, 0xf0 } - lsb, last single high-nibble is most significant
     *
     * Even if complete==false, result holds the partial value if consumed_chars>0.
     *
     * You may use C++17 structured bindings to handle the triple.
     *
     * @param out byte array pointer to store result, lsb-first
     * @param out_len size of byte array
     * @param hexstr the hexadecimal string representation
     * @param hexstr_len length of hextstr
     * @param byteOrder lb_endian_t::big for big-endian bytes in `hexstr` (default)
     * @param checkPrefix if True, checks for a leading `0x` and removes it, otherwise not.
     * @return triple [uint8_t* out_end, size_t consumed_chars, bool complete],
     *         i.e. end pointer of out (last write + 1), consumed characters of string and completed=false if not fully consumed.
     */
    UInt8PtrSizeBoolPair fromHexString(uint8_t *out, size_t out_len, const char *hexstr, const size_t hexstr_len,
                                       const lb_endian_t byteOrder = lb_endian_t::big, const Bool checkPrefix = Bool::True) noexcept;

    /** See hexStringBytes() */
    inline UInt8PtrSizeBoolPair fromHexString(uint8_t *out, size_t out_len, const std::string_view hexstr,
                                              const lb_endian_t byteOrder = lb_endian_t::big, const Bool checkPrefix = Bool::True) noexcept {
        return jau::fromHexString(out, out_len, hexstr.data(), hexstr.length(), byteOrder, checkPrefix); // NOLINT(bugprone-suspicious-stringview-data-usage)
    }

    /**
     * Converts a given hexadecimal string representation appending to a uint64_t value according to hexStringBytes().
     *
     * Even if complete==false, result holds the partial value if consumed_chars>0.
     *
     * You may use C++17 structured bindings to handle the tuple.
     *
     * @param hexstr the hexadecimal string representation
     * @param byteOrder lb_endian_t::big for big-endian bytes in `hexstr` (default)
     * @param checkPrefix if True, checks for a leading `0x` and removes it, otherwise not.
     * @return tuple [uint64_t result, size_t consumed_chars, bool complete], i.e. consumed characters of string and completed=false if not fully consumed.
     * @see hexStringBytes()
     * @see to_hexstring()
     */
    UInt64SizeBoolTuple fromHexString(std::string_view const hexstr, const lb_endian_t byteOrder = lb_endian_t::big,
                                      const Bool checkPrefix = Bool::True) noexcept;

    inline constexpr const char *HexadecimalArrayLow = "0123456789abcdef";
    inline constexpr const char *HexadecimalArrayBig = "0123456789ABCDEF";

    /**
     * Appends a hexadecimal string representation of the given lsb-first byte values.
     *
     * If byteOrder is lb_endian_t::little, orders lsb-byte left, usual for byte streams. Result will not have a leading `0x`.
     * Otherwise, lb_endian_t::big (default),  orders msb-byte left for integer values. Result will have a leading `0x` if !skipPrefix.
     *
     * @param dest the std::string to append to
     * @param data pointer to the first byte to print, lsb-first
     * @param length number of bytes to print
     * @param byteOrder lb_endian_t::big for big-endian bytes in resulting hex-string (default).
     *                  A leading `0x` will be prepended if `byteOrder == lb_endian_t::big` and `PrefixOpt::prefix` given.
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0x` if `byteOrder == lb_endian_t::big` (default)
     * @return the given string buffer for concatenation
     */
    std::string& appendHexString(std::string& dest, const void *data, const nsize_t length,
                                 const lb_endian_t byteOrder = lb_endian_t::big, const LoUpCase capitalization = LoUpCase::lower,
                                 const PrefixOpt prefix = PrefixOpt::prefix) noexcept;

    /**
     * Produce a hexadecimal string representation of the given lsb-first byte values.
     *
     * If byteOrder is lb_endian_t::little, orders lsb-byte left, usual for byte streams. Result will not have a leading `0x`.
     * Otherwise, lb_endian_t::big (default),  orders msb-byte left for integer values. Result will have a leading `0x` if !skipPrefix.
     *
     * @param data pointer to the first byte to print, lsb-first
     * @param length number of bytes to print
     * @param byteOrder lb_endian_t::big for big-endian bytes in resulting hex-string (default).
     *                  A leading `0x` will be prepended if `byteOrder == lb_endian_t::big` and `PrefixOpt::prefix` given.
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0x` if `byteOrder == lb_endian_t::big` (default)
     * @return the hex-string representation of the data
     */
    inline std::string toHexString(const void *data, const nsize_t length,
                                   const lb_endian_t byteOrder = lb_endian_t::big, const LoUpCase capitalization = LoUpCase::lower,
                                   const PrefixOpt prefix = PrefixOpt::prefix) noexcept {
        std::string s;
        appendHexString(s, data, length, byteOrder, capitalization, prefix);
        return s;
    }

    /**
     * Produce a hexadecimal string representation of the given byte value and appends it to the given string
     * @param dest the std::string reference destination to append
     * @param value the byte value to represent
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @return the given std::string reference for chaining
     */
    std::string &appendHexString(std::string &dest, const uint8_t value, const LoUpCase capitalization = LoUpCase::lower) noexcept;

    /**
     * Produce a lower-case hexadecimal string representation with leading `0x` in MSB of the given pointer.
     * @tparam value_type a pointer type
     * @param v the pointer of given pointer type
     * @param byteOrder lb_endian_t::big for big-endian bytes in resulting hex-string (default).
     *                  A leading `0x` will be prepended if `byteOrder == lb_endian_t::big` and `PrefixOpt::prefix` given.
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0x` if `byteOrder == lb_endian_t::big` (default)
     * @return the hex-string representation of the value
     * @see toHexString()
     * @see fromHexString()
     */
    template<class value_type>
        requires jau::req::pointer<value_type> &&
                 (!jau::req::container<value_type>)
    inline std::string toHexString(value_type const &v, const lb_endian_t byteOrder = lb_endian_t::big,
                                   const LoUpCase capitalization = LoUpCase::lower,
                                   const PrefixOpt prefix = PrefixOpt::prefix) noexcept
    {
        const uintptr_t v_le = jau::cpu_to_le(reinterpret_cast<uintptr_t>(v));
        return toHexString(pointer_cast<const uint8_t *>(&v_le), sizeof(v),  // NOLINT(bugprone-sizeof-expression): Intended
                           byteOrder, capitalization, prefix);
    }

    /**
     * Produce a lower-case hexadecimal string representation with leading `0x` in MSB of the given uint8_t continuous container values.
     * @tparam uint8_container_type a uint8_t continuous container type
     * @param bytes the value of given uint8_t continuous container type
     * @param byteOrder lb_endian_t::big for big-endian bytes in resulting hex-string (default).
     *                  A leading `0x` will be prepended if `byteOrder == lb_endian_t::big` and `PrefixOpt::prefix` given.
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0x` if `byteOrder == lb_endian_t::big` (default)
     * @return the hex-string representation of the value
     * @see toHexString()
     * @see fromHexString()
     */
    template<class uint8_container_type>
        requires jau::req::contiguous_container<uint8_container_type> &&
                 std::convertible_to<typename uint8_container_type::value_type, uint8_t>
    inline std::string toHexString(const uint8_container_type &bytes,
                                   const lb_endian_t byteOrder = lb_endian_t::big, const LoUpCase capitalization = LoUpCase::lower,
                                   const PrefixOpt skipPrefix = PrefixOpt::prefix) noexcept
    {
        return toHexString((const uint8_t *)bytes.data(), bytes.size(), byteOrder, capitalization, skipPrefix);
    }

    /**
     * Produce a lower-case hexadecimal string representation with leading `0x` in MSB of the given value with standard layout.
     * @tparam value_type a standard layout value type
     * @param v the value of given standard layout type
     * @param byteOrder lb_endian_t::big for big-endian bytes in resulting hex-string (default).
     *                  A leading `0x` will be prepended if `byteOrder == lb_endian_t::big` and `PrefixOpt::prefix` given.
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0x` if `byteOrder == lb_endian_t::big` (default)
     * @return the hex-string representation of the value
     * @see toHexString()
     * @see fromHexString()
     */
    template<class value_type>
      requires jau::req::standard_layout<value_type> &&
               jau::req::trivially_copyable<value_type> &&
               (!jau::req::container<value_type>) &&
               (!jau::req::pointer<value_type>)
    inline std::string toHexString(value_type const &v, const lb_endian_t byteOrder = lb_endian_t::big,
                                   const LoUpCase capitalization = LoUpCase::lower,
                                   const PrefixOpt prefix = PrefixOpt::prefix) noexcept {
        if constexpr ( is_little_endian() ) {
            return toHexString(pointer_cast<const uint8_t *>(&v), sizeof(v),
                               byteOrder, capitalization, prefix);
        } else {
            const value_type v_le = jau::bswap(v);
            return toHexString(pointer_cast<const uint8_t *>(&v_le), sizeof(v),
                               byteOrder, capitalization, prefix);
        }
    }

    /**
    // *************************************************
    // *************************************************
    // *************************************************
     */

    /**
     * Converts a given binary string representation, appending to a byte vector (lsb-first).
     *
     * In case a non valid binary digit appears in the given string,
     * conversion ends and fills the byte vector up until the violation.
     *
     * In case bitstr contains an incomplete number of bit-nibbles, it will be interpreted as follows
     * - 0b11[00000001] = 0x0301 = { 0x01, 0x03 } - msb, 1st single low-nibble is most significant
     * - 0b[01000000]11 = 0xC040 = { 0x40, 0xC0 } - lsb, last single high-nibble is most significant
     *   - 11 -> 11000000 -> C0
     *
     * Even if complete==false, result holds the partial value if consumed_chars>0.
     *
     * You may use C++17 structured bindings to handle the pair.
     *
     * @param out the byte vector sink to append, lsb-first
     * @param bitstr the binary string representation
     * @param bitstr_len length of bitstr
     * @param bitOrder bit_order_t::msb for most significant bits in `bitstr` first (default)
     * @param checkPrefix if True, checks for a leading `0b` and removes it, otherwise not.
     * @return pair [size_t consumed_chars, bool complete], i.e. consumed characters of string and completed=false if not fully consumed.
     */
    SizeBoolPair fromBitString(std::vector<uint8_t> &out, const uint8_t bitstr[], const size_t bitstr_len,
                               const bit_order_t bitOrder = bit_order_t::msb, const Bool checkPrefix = Bool::True);

    /** See fromBitString() */
    inline SizeBoolPair fromBitString(std::vector<uint8_t> &out, const std::string_view bitstr,
                                      const bit_order_t bitOrder = bit_order_t::msb, const Bool checkPrefix = Bool::True) {
        return jau::fromBitString(out, cast_char_ptr_to_uint8(bitstr.data()), bitstr.length(), bitOrder, checkPrefix); // NOLINT(bugprone-suspicious-stringview-data-usage)
    }

    /**
     * Converts a given binary string representation, storing into a byte array(lsb-first).
     *
     * In case a non valid binary digit appears in the given string,
     * conversion ends and fills the byte vector up until the violation.
     *
     * In case bitstr contains an incomplete number of bit-nibbles, it will be interpreted as follows
     * - 0b11[00000001] = 0x0301 = { 0x01, 0x03 } - msb, 1st single low-nibble is most significant
     * - 0b[01000000]11 = 0xC040 = { 0x40, 0xC0 } - lsb, last single high-nibble is most significant
     *   - 11 -> 11000000 -> C0
     *
     * Even if complete==false, result holds the partial value if consumed_chars>0.
     *
     * You may use C++17 structured bindings to handle the triple.
     *
     * @param out byte array pointer to store result, lsb-first
     * @param out_len size of byte array
     * @param bitstr the binary string representation
     * @param bitstr_len length of bitstr
     * @param bitOrder bit_order_t::msb for most significant bits in `bitstr` first (default)
     * @param checkPrefix if True, checks for a leading `0b` and removes it, otherwise not.
     * @return triple [uint8_t* out_end, size_t consumed_chars, bool complete],
     *         i.e. end pointer of out (last write + 1), consumed characters of string and completed=false if not fully consumed.
     */
    UInt8PtrSizeBoolPair fromBitString(uint8_t *out, size_t out_len, const uint8_t bitstr[], const size_t bitstr_len,
                                       const bit_order_t bitOrder = bit_order_t::msb, const Bool checkPrefix = Bool::True) noexcept;

    /** See fromBitString() */
    inline UInt8PtrSizeBoolPair fromBitString(uint8_t *out, size_t out_len, const std::string_view bitstr,
                                      const bit_order_t bitOrder = bit_order_t::msb, const Bool checkPrefix = Bool::True) noexcept {
        return jau::fromBitString(out, out_len, cast_char_ptr_to_uint8(bitstr.data()), bitstr.length(), bitOrder, checkPrefix); // NOLINT(bugprone-suspicious-stringview-data-usage)
    }

    /**
     * Converts a given binary string representation into a uint64_t value according to bitStringBytes().
     *
     * Even if complete==false, result holds the partial value if consumed_chars>0.
     *
     * You may use C++17 structured bindings to handle the tuple.
     *
     * @param bitstr the binary string representation
     * @param checkPrefix if true, checks for a leading `0b` and removes it, otherwise not.
     * @param bitOrder bit_order_t::msb for most significant bits in `bitstr` first (default)
     * @return tuple [uint64_t result, size_t consumed_chars, bool complete], i.e. consumed characters of string and completed=false if not fully consumed.
     * @see bitStringBytes()
     * @see to_bitstring()
     */
    UInt64SizeBoolTuple fromBitString(std::string_view const bitstr, const bit_order_t bitOrder = bit_order_t::msb, const Bool checkPrefix = Bool::True) noexcept;

    /**
     * Appends a binary string representation of the given lsb-first byte values.
     *
     * If byteOrder is lb_endian_t::little, orders lsb-byte left, usual for byte streams. Result will not have a leading `0b`.
     * Otherwise, lb_endian_t::big (default),  orders msb-byte left for integer values. Result will have a leading `0b` if !skipPrefix.
     *
     * @param dest the std::string to append to
     * @param data pointer to the first byte to print, lsb-first
     * @param length number of bytes to print
     * @param bitOrder bit_order_t::msb for most-significant-bit first in resulting bit-string, bit_order_t::msb is default
     *                  A leading `0b` will be prepended if `bitOrder == bit_order_t::msb` and `PrefixOpt::prefix` given.
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0b` if `bitOrder == bit_order_t::msb` (default)
     * @param bit_len optional fixed number of bits to be printed counting from lsb excluding prefix. Pass zero for dropping zero leading bytes (default).
     * @return the given string buffer for concatenation
     */
    std::string& appendBitString(std::string& dest, const void *data, const nsize_t length,
                                 const bit_order_t bitOrder = bit_order_t::msb, const PrefixOpt prefix = PrefixOpt::prefix,
                                 size_t bit_len=0) noexcept;

    /**
     * Produce a binary string representation of the given lsb-first byte values.
     *
     * If byteOrder is lb_endian_t::little, orders lsb-byte left, usual for byte streams. Result will not have a leading `0b`.
     * Otherwise, lb_endian_t::big (default),  orders msb-byte left for integer values. Result will have a leading `0b` if !skipPrefix.
     *
     * @param data pointer to the first byte to print, lsb-first
     * @param length number of bytes to print
     * @param bitOrder bit_order_t::msb for most-significant-bit first in resulting bit-string, bit_order_t::msb is default
     *                  A leading `0b` will be prepended if `bitOrder == bit_order_t::msb` and `PrefixOpt::prefix` given.
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0b` if `bitOrder == bit_order_t::msb` (default)
     * @param bit_len optional fixed number of bits to be printed counting from lsb excluding prefix. Pass zero for dropping zero leading bytes (default).
     * @return the bit-string representation of the data
     */
    inline std::string toBitString(const void *data, const nsize_t length,
                                   const bit_order_t bitOrder = bit_order_t::msb, const PrefixOpt prefix = PrefixOpt::prefix,
                                   size_t bit_len=0) noexcept {
        std::string s;
        appendBitString(s, data, length, bitOrder, prefix, bit_len);
        return s;
    }

    /**
     * Produce a binary string representation with leading `0b` in MSB of the given uint8_t continuous container values.
     * @tparam uint8_container_type a uint8_t continuous container type
     * @param bytes the value of given uint8_t continuous container type
     * @param bitOrder bit_order_t::msb for most-significant-bit first in resulting bit-string, bit_order_t::msb is default
     *                  A leading `0b` will be prepended if `bitOrder == bit_order_t::msb` and `PrefixOpt::prefix` given.
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0b` if `bitOrder == bit_order_t::msb` (default)
     * @param bit_len optional fixed number of bits to be printed counting from lsb excluding prefix. Pass zero for dropping zero leading bytes (default).
     * @return the bit-string representation of the value
     * @see toBitString()
     * @see fromBitString()
     */
    template<class uint8_container_type>
        requires jau::req::contiguous_container<uint8_container_type> &&
                 std::convertible_to<typename uint8_container_type::value_type, uint8_t>
    inline std::string toBitString(const uint8_container_type &bytes,
                            const bit_order_t bitOrder = bit_order_t::msb, const PrefixOpt prefix = PrefixOpt::prefix, size_t bit_len=0) noexcept {
        return toBitString((const uint8_t *)bytes.data(), bytes.size(), bitOrder, prefix, bit_len);
    }

    /**
     * Produce a binary string representation with leading `0b` in MSB of the given value with standard layout.
     * @tparam value_type a standard layout value type
     * @param v the value of given standard layout type
     * @param bitOrder bit_order_t::msb for most-significant-bit first in resulting bit-string, bit_order_t::msb is default
     *                  A leading `0b` will be prepended if `bitOrder == bit_order_t::msb` and `PrefixOpt::prefix` given.
     * @param prefix pass PrefixOpt::prefix (default) to add leading `0b` if `bitOrder == bit_order_t::msb` (default)
     * @param bit_len optional fixed number of bits to be printed counting from lsb excluding prefix. Pass zero for dropping zero leading bytes (default).
     * @return the bit-string representation of the value
     * @see toBitString()
     * @see fromBitString()
     */
    template<class value_type>
        requires jau::req::standard_layout<value_type> &&
                 jau::req::trivially_copyable<value_type> &&
                 (!jau::req::container<value_type>) &&
                 (!jau::req::pointer<value_type>)
    inline std::string toBitString(value_type const &v, const bit_order_t bitOrder = bit_order_t::msb,
                                   const PrefixOpt prefix = PrefixOpt::prefix, size_t bit_len=0) noexcept
    {
        if constexpr ( is_little_endian() ) {
            return toBitString(pointer_cast<const uint8_t *>(&v), sizeof(v),
                               bitOrder, prefix, bit_len);
        } else {
            const value_type v_le = jau::bswap(v);
            return toBitString(pointer_cast<const uint8_t *>(&v_le), sizeof(v),
                               bitOrder, prefix, bit_len);
        }
    }

    /**
    // *************************************************
    // *************************************************
    // *************************************************
     */

    /**
     * Converts a given integer string representation to the given result reference,
     * compatible with `::strtoll()`
     *
     * - Signed value_type: `[space][+-][prefix][digits+sep]`
     * - Unsigned value_type: `[space][+][prefix][digits+sep]`
     *
     * Even if complete==false due to empty string, under- or overflow,
     * the result holds the partial value if consumed_chars>0.
     *
     * Whitespace and non-matching chars
     * - Leading and tailing whitespace chars are consumed, see jau::is_space()
     * - Tail non-matching chars are ignored: complete is true but consumed_chars is < str.length()
     *
     * You may use C++17 structured bindings to handle the pair.
     * - `[size_t consumed_chars, bool complete]`
     *
     * @tparam radix base of the number system, supported: 2 binary, 8 octal, 10 decimal, 16 hexadecimal
     * @tparam value_type result value type
     * @param result the integral reference for the result
     * @param str the decimal string representation
     * @param separator separator character (default 0, none), allowing to ignore like thousand separator characters
     * @return pair [size_t consumed_chars, bool complete], i.e. consumed characters of string and completed=false if not fully consumed.
     */
    template<const int radix, std::integral value_type>
    constexpr SizeBoolPair fromIntString(value_type &result, std::string_view str, const char separator = 0) noexcept {
        using namespace jau::int_literals;
        result = 0;

        std::string_view::const_iterator str_begin = str.cbegin();
        std::string_view::const_iterator str_end = str.cend();
        std::string_view::const_iterator begin = str_begin; // begin of digits
        int sign = 1;

        // consume leading whitespace
        while (begin < str_end && jau::is_space(*begin)) { ++begin; }
        // sign
        if (begin < str_end) {
            if (*begin == '-') {
                if constexpr (std::is_unsigned_v<value_type>) {
                    return { .s = size_t(begin - str_begin), .b = false }; // invalid
                }
                sign = -1;
                ++begin;
            } else if (*begin == '+') {
                ++begin;
            }
        }
        // prefix
        if constexpr (16 == radix) {
            if (begin < str_end - 1 && *begin == '0' && (*(begin + 1) == 'x' || *(begin + 1) == 'X')) {
                begin += 2;
            }
        } else if constexpr (8 == radix) {
            if (begin < str_end && *begin == '0') {
                begin += 1;
            }
        } else if constexpr (2 == radix) {
            if (begin < str_end - 1 && *begin == '0' && *(begin + 1) == 'b') {
                begin += 2;
            }
        }
        if (begin == str_end || !jau::is_digit<radix>(*begin, separator)) {
            return { .s = size_t(begin - str_begin), .b = false }; // no number (empty or no digit)
        }

        std::string_view::const_iterator end = begin;
        while (end < str_end && jau::is_digit<radix>(*end, separator)) { ++end; } // position to last digit, ignore tail

        const size_t len = end - str_begin; // consumed char length w/o tail
        using U = std::make_unsigned_t<value_type>;
        const U limit = std::is_unsigned_v<value_type> ?
                            static_cast<U>(std::numeric_limits<value_type>::max()) :
                            static_cast<U>(std::numeric_limits<value_type>::max()) + (sign<0 ? U(1) : U(0));

        U sum = 0;
        if constexpr (10 == radix) {
            constexpr U uradix = 10u;
            for (auto iter = begin; iter < end; ++iter) {
                const int32_t d = digit<radix>(*iter);
                if (0 > d) {
                    continue; // skip separator
                }
                const U ud = static_cast<U>(d);
                if (sum > (limit - ud) / uradix) {
                    // overflow: sum * uradix + ud > limit
                    return { .s = len, .b = false };
                }
                sum = sum * uradix + ud;
            }
        } else if constexpr (2 == radix) {
            constexpr U shift = 1u;
            for (auto iter = begin; iter < end; ++iter) {
                const int32_t d = digit<radix>(*iter);
                if (0 > d) {
                    continue; // skip separator
                }
                const U ud = static_cast<U>(d);
                if (sum > (limit - ud) >> shift) {
                    // overflow: sum * uradix + ud > limit
                    return { .s = len, .b = false };
                }
                sum = (sum << shift) + ud;
            }
        } else if constexpr (8 == radix) {
            constexpr U shift = 3u;
            for (auto iter = begin; iter < end; ++iter) {
                const int32_t d = digit<radix>(*iter);
                if (0 > d) {
                    continue; // skip separator
                }
                const U ud = static_cast<U>(d);
                if (sum > (limit - ud) >> shift) {
                    // overflow: sum * uradix + ud > limit
                    return { .s = len, .b = false };
                }
                sum = (sum << shift) + ud;
            }
        } else if constexpr (16 == radix) {
            constexpr U shift = 4u;
            for (auto iter = begin; iter < end; ++iter) {
                const int32_t d = digit<radix>(*iter);
                if (0 > d) {
                    continue; // skip separator
                }
                const U ud = static_cast<U>(d);
                if (sum > (limit - ud) >> shift) {
                    // overflow: sum * uradix + ud > limit
                    return { .s = len, .b = false };
                }
                sum = (sum << shift) + ud;
            }
        }

        if constexpr (std::is_unsigned_v<value_type>) {
            result = sum;
        } else {
            if (sign > 0 ) {
                result = static_cast<value_type>(sum);
            } else if (sum == limit) {
                result = std::numeric_limits<value_type>::min();
            } else {
                result = -static_cast<value_type>(sum);
            }
        }

        // consume trailing whitespace
        while (end < str_end && jau::is_space(*end)) { ++end; }
        return { .s = size_t(end - str_begin), .b = true };
    }
    /// See fromIntString
    template<std::integral value_type>
    constexpr SizeBoolPair fromIntString(value_type &result, std::string_view str, const uint32_t radix=10, const char separator = 0) noexcept {
        switch(radix) {
            case 16: return fromIntString<16, value_type>(result, str, separator);
            case 10: return fromIntString<10, value_type>(result, str, separator);
            case  8: return fromIntString< 8, value_type>(result, str, separator);
            case  2: return fromIntString< 2, value_type>(result, str, separator);
            default: return { .s = 0, .b = false };
        }
    }
    /// See fromIntString
    template<std::integral value_type>
    constexpr SizeBoolPair fromIntString(value_type &result, const char *str, size_t str_len, uint32_t radix, const char separator = 0) noexcept {
        return fromIntString(result, std::string_view(str, str_len), radix, separator);
    }

    namespace impl {
        template<jau::req::unsigned_integer T>
        constexpr_cxx23
        char* fill_chars_2or8(char *end, T v, const uint32_t radix) noexcept {
            // end must point to the end of char[max_digits_64bit_num2_8_10_16_sep]
            const T mask = radix - 1u;
            const uint32_t shift = radix == 2 ? 1 : 3;
            do {
                *(--end) = HexadecimalArrayLow[v & mask];
                v >>= shift;
            } while (v);
            return end;
        }

        template<jau::req::unsigned_integer T>
        constexpr_cxx23
        char* fill_chars_2or8_sep(char *end, T v, const uint32_t radix, const char separator, uint32_t &digit_count) noexcept {
            // end must point to the end of char[max_digits_64bit_num2_8_10_16_sep]
            const T mask = radix - 1u;
            const T group = radix == 2 ? T(0b1000u) : T(01000u);
            const uint32_t shift = radix == 2 ? 1 : 3;

            *(--end) = HexadecimalArrayLow[v & mask];
            v >>= shift;
            digit_count = 1;
            while( v >= group ) {
                *(--end) = HexadecimalArrayLow[v  & mask];
                *(--end) = HexadecimalArrayLow[(v >>= shift) & mask];
                *(--end) = HexadecimalArrayLow[(v >>= shift) & mask];
                *(--end) = separator;
                *(--end) = HexadecimalArrayLow[(v >>= shift) & mask];
                v >>= shift;
                digit_count += 4;
            }
            while( v ) {
                *(--end) = HexadecimalArrayLow[v & mask];
                v >>= shift;
                ++digit_count;
            }
            return end;
        }

        inline constexpr char Digits10_2x[201] =
            "0001020304050607080910111213141516171819"
            "2021222324252627282930313233343536373839"
            "4041424344454647484950515253545556575859"
            "6061626364656667686970717273747576777879"
            "8081828384858687888990919293949596979899";

        template<jau::req::unsigned_integer T>
        constexpr_cxx23
        char* fill_chars_10(char *end, T v) noexcept {
            // end must point to the end of char[max_digits_64bit_num10]
            while (v >= 100u) {
                const T num = (v % 100u) * 2u;
                v /= 100u;
                *(--end) = Digits10_2x[num + 1u];
                *(--end) = Digits10_2x[num];
            }
            if (v >= 10u) {
                const T num = v * 2u;
                *(--end) = Digits10_2x[num + 1u];
                *(--end) = Digits10_2x[num];
            } else {
                *(--end) = '0' + v;
            }
            return end;
        }

        template<jau::req::unsigned_integer T>
        constexpr_cxx23
        char* fill_chars_10_sep(char *end, T v, const char separator, uint32_t &digit_count) noexcept {
            // end must point to the end of char[max_digits_64bit_num8_10_16_sep]
            *(--end) = char('0' + (v % 10u));
            v /= 10u;
            digit_count = 1;
            while( v >= 100u ) {
                const T num = (v % 100u) * 2u;
                v /= 100u;
                *(--end) = Digits10_2x[num + 1u];
                *(--end) = Digits10_2x[num];
                *(--end) = separator;
                *(--end) = char('0' + (v % 10u));
                v /= 10u;
                digit_count += 3;
            }
            if (v >= 10) {
                const T num = v * 2u;
                *(--end) = Digits10_2x[num + 1u];
                *(--end) = Digits10_2x[num];
                digit_count += 2;
            } else if (v >= 1) {
                *(--end) = char('0' + (v % 10u));
                digit_count += 1;
            }
            return end;
        }

        template<jau::req::unsigned_integer T>
        constexpr_cxx23
        char * fill_chars_16(char *end, T v, bool uppercase) noexcept {
            // end must point to the end of char[max_digits_64bit_num10]
            const char *digits = uppercase ? HexadecimalArrayBig : HexadecimalArrayLow;
            while (v >= 0x100) {
                *(--end) = digits[v       & 0xF];
                *(--end) = digits[(v>>=4) & 0xF];
                v>>=4;
            }
            if (v >= 0x10) {
                *(--end) = digits[v & 0xF];
                *(--end) = digits[(v>>=4)];
            } else {
                *(--end) = digits[v];
            }
            return end;
        }

        template<jau::req::unsigned_integer T>
        constexpr_cxx23
        char * fill_chars_16_sep(char *end, T v, bool uppercase, const char separator, uint32_t &digit_count) noexcept {
            // end must point to the end of char[max_digits_64bit_num8_10_16_sep]
            const char *digits = uppercase ? HexadecimalArrayBig : HexadecimalArrayLow;
            *(--end) = digits[v & 0xF];
            v >>= 4;
            digit_count = 1;
            while( v >= 0x1000 ) {
                *(--end) = digits[v         & 0xF];
                *(--end) = digits[(v >>= 4) & 0xF];
                *(--end) = digits[(v >>= 4) & 0xF];
                *(--end) = separator;
                *(--end) = digits[(v >>= 4) & 0xF];
                v >>= 4;
                digit_count += 4;
            }
            while( v ) {
                *(--end) = digits[v & 0xF];
                v >>= 4;
                ++digit_count;
            }
            return end;
        }
    }

    /**
     * Appends an integer string representation of an integral integer value with given radix.
     *
     * `[space][-][prefix][zero_padding+sep][digits+sep]`
     *
     * @tparam value_type an integral integer type
     * @param dest the std::string to append to
     * @param val the unsigned integral integer value
     * @param radix base of the number system, supported: 2 binary, 8 octal, 10 decimal, 16 hexadecimal
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @param prefix pass PrefixOpt::prefix (default) to add leading prefix for radix. Prefixes: `0x` hex, `0` octal and `0b` binary.
     * @param min_width the minimum number of characters to be printed including sign, prefix and separator. Add left-space or padding if sign+prefix+val-digits+separator are shorter.
     * @param separator separator character for each decimal 3 or other radix 4. Defaults to 0 for no separator.
     * @param padding padding character, defaults to '0'.
     *                Zero padding w/ '0' includes separator and comes before prefix, otherwise added to the left. See 'min_width' above.
     * @return the given string buffer for concatenation
     */
    template<std::integral value_type>
    requires (sizeof(value_type) <= 8)
    std::string& appendIntString(std::string &dest, value_type val, const uint32_t radix,
                                 const LoUpCase capitalization = LoUpCase::lower,
                                 const PrefixOpt prefix = PrefixOpt::prefix,
                                 const uint32_t min_width = 0, const char separator = 0, const char padding = '0') noexcept
    {
        const size_t dest_start_len = dest.size();
        uint32_t digit_cnt=0;
        char buf_[max_digits_64bit_num2_8_10_16_sep];
        char * const buf_end = buf_ + max_digits_64bit_num2_8_10_16_sep;
        char * buf_start;
        {
            using unsigned_value_type = std::make_unsigned_t<value_type>;
            unsigned_value_type v = jau::unsigned_value( val );
            if (10 == radix) [[likely]] {
                if (!separator) [[likely]] {
                    buf_start = jau::impl::fill_chars_10(buf_end, v);
                } else {
                    buf_start = jau::impl::fill_chars_10_sep(buf_end, v, separator, digit_cnt);
                }
            } else if (16 == radix) {
                if (!separator) [[likely]] {
                    buf_start = jau::impl::fill_chars_16(buf_end, v, LoUpCase::upper == capitalization);
                } else {
                    buf_start = jau::impl::fill_chars_16_sep(buf_end, v, LoUpCase::upper == capitalization, separator, digit_cnt);
                }
            } else {
                if (!separator) {
                    buf_start = jau::impl::fill_chars_2or8(buf_end, v, radix);
                } else {
                    buf_start = jau::impl::fill_chars_2or8_sep(buf_end, v, radix, separator, digit_cnt);
                }
            }
        }
        const uint32_t val_digits = buf_end - buf_start; //< contains digits and separator
        const uint32_t sign_len = jau::is_positive(val) ? 0 : 1;
        const uint32_t prefix_len = (PrefixOpt::none == prefix || 10 == radix) ? 0 : (8 == radix ? 1 : 2);
        const uint32_t sep_gap = 10 == radix ? 3 : 4;
        uint32_t pad_sep_count = 0, space_left = 0;
        if ('0' == padding) [[likely]] {
            if (separator) [[unlikely]] {
                // separator inside zero-padding
                const uint32_t len0 = sign_len + prefix_len + val_digits;
                if (min_width > len0 && val_digits > 0) {
                    const uint32_t sep_count = val_digits - digit_cnt;
                    const uint32_t len1 = min_width - sign_len - prefix_len;
                    pad_sep_count = (len1 - 1) / sep_gap - sep_count;
                    if ( sign_len + prefix_len + (val_digits + pad_sep_count) > min_width ) {
                        --pad_sep_count;  // fix down
                    }
                }
            }
        } else {
            const uint32_t len0 = sign_len + prefix_len + val_digits;
            space_left = min_width > len0 ? min_width - len0 : 0;
        }
        const uint32_t added_len = std::max(min_width, space_left + sign_len + prefix_len + (val_digits + pad_sep_count));
        // fprintf(stderr, "XXX: space_left %u, sign_len %u, prefix_len %u digits %u, sep_count %u; min_width %u; added_len %u\n",
        //         space_left, sign_len, prefix_len, val_digits, sep_count, min_width, added_len);
        if (!jau::reserve_append_string2(dest, added_len)) [[unlikely]] { // w/ EOS in capacity
            return dest;
        }
        char * const d_start = dest.data() + dest_start_len;
        char * const d_start_num = d_start + space_left + sign_len + prefix_len;
        char *d = dest.data()+dest.size();
        *d = 0; // EOS (is reserved)

        // memcpy buffer
        char * const d_digits_end = d - val_digits;
        for (char * s = buf_end; d > d_digits_end; ) {
            *(--d) = *(--s);
        }
        // zero-padding
        if (!separator) [[likely]] {
            while (d > d_start_num) {
                *(--d) = '0';
            }
        } else {
            while (d > d_start_num) {
                if (0 == digit_cnt % sep_gap) {
                    *(--d) = separator;
                    if (d == d_start_num) [[unlikely]] {
                        break; // done
                    }
                }
                *(--d) = '0'; // zero-padding
                ++digit_cnt;
            }
        }
        if ( prefix_len && d > d_start ) {
            switch ( radix ) {  // NOLINT(bugprone-switch-missing-default-case, bugprone-unhandled-code-paths)
                case 16: *(--d) = 'x'; break;
                case 2:  *(--d) = 'b'; break;
            }
            if ( d > d_start ) {
                *(--d) = '0';
            }
        }
        if ( sign_len && d > d_start ) [[unlikely]] {
            *(--d) = '-';
        }
        return dest;
    }

    /**
     * Produces an integer string representation of an integral integer value with given radix.
     *
     * `[space][-][prefix][zero_padding+sep][digits+sep]`
     *
     * @tparam value_type an unsigned integral integer type
     * @param v the integral integer value
     * @param radix base of the number system, supported: 2 binary, 8 octal, 10 decimal, 16 hexadecimal
     * @param capitalization LoUpCase capitalization, default is LoUpCase::lower
     * @param prefix pass PrefixOpt::prefix (default) to add leading prefix for radix. Prefixes: `0x` hex, `0` octal and `0b` binary.
     * @param min_width the minimum number of characters to be printed including sign and prefix. Add padding if sign+prefix+val-digits are shorter.
     * @param separator separator character for each decimal 3 or other radix 4. Defaults to 0 for no separator.
     * @param padding padding character, defaults to '0'.
     *                Zero padding w/ '0' includes separator and comes before prefix, otherwise added to the left. See 'min_width' above.
     * @return the string representation of the integral integer value with given radix
     */
    template<std::integral value_type>
    requires (sizeof(value_type) <= 8)
    std::string to_string(value_type v, const uint32_t radix,
                          const LoUpCase capitalization = LoUpCase::lower,
                          const PrefixOpt prefix = PrefixOpt::prefix,
                          const uint32_t min_width = 0, const char separator = 0, const char padding = '0') noexcept
    {
        std::string str;
        appendIntString(str, v, radix, capitalization, prefix, min_width, separator, padding);
        return str;
    }

    /**
     * Appends a decimal integer string representation of an integral integer value with given radix.
     *
     * `[space][-][digits+sep]`
     *
     * @tparam value_type an integral integer type
     * @param dest the std::string to append to
     * @param val the unsigned integral integer value
     * @param separator separator character for each decimal 3. Pass zero for no separator. Defaults to `'`.
     * @param min_width the minimum number of characters to be printed including sign. Add left-space if sign+val-digits are shorter.
     * @return the given string buffer for concatenation
     */
    template<jau::req::integral value_type>
    requires (sizeof(value_type) <= 8)
    std::string& appendDecString(std::string &dest, const value_type &val, const char separator = '\'', const uint32_t min_width = 0) noexcept {
        const size_t dest_start_len = dest.size();
        uint32_t digit_cnt=0;
        char buf_[max_digits_64bit_num8_10_16_sep];
        char * const buf_end = buf_ + max_digits_64bit_num8_10_16_sep;
        char * buf_start;
        {
            using unsigned_value_type = std::make_unsigned_t<value_type>;
            unsigned_value_type v = jau::unsigned_value( val );
            if (!separator) [[likely]] {
                buf_start = jau::impl::fill_chars_10(buf_end, v);
            } else {
                buf_start = jau::impl::fill_chars_10_sep(buf_end, v, separator, digit_cnt);
            }
        }
        const uint32_t val_digits = buf_end - buf_start; //< contains digits and separator
        const uint32_t sign_len = jau::is_positive(val) ? 0 : 1;
        const uint32_t num_chars = sign_len + val_digits;
        const uint32_t added_len = std::max(min_width, num_chars);
        // const uint32_t space_left = added_len - num_chars;
        // fprintf(stderr, "XXX: space_left %u, sign_len %u, digits %u, sep_count %u; min_width %u; added_len %u\n",
        //         space_left, sign_len, val_digits, sep_count, min_width, added_len);
        if (!jau::reserve_append_string2(dest, added_len)) [[unlikely]] { // w/ EOS in capacity
            return dest;
        }
        char * const d_start = dest.data() + dest_start_len;
        char *d = dest.data()+dest.size();
        *d = 0; // EOS (is reserved)

        // memcpy buffer
        char * const d_digits_end = d - val_digits;
        for (char * s = buf_end; d > d_digits_end; ) {
            *(--d) = *(--s);
        }
        if ( sign_len && d > d_start ) [[unlikely]] {
            *(--d) = '-';
        }
        return dest;
    }

    /**
     * Produces a decimal integer string representation of an integral integer value with given radix.
     *
     * `[space][-][digits+sep]`
     *
     * @tparam value_type an integral integer type
     * @param v the unsigned integral integer value
     * @param separator separator character for each decimal 3. Pass zero for no separator. Defaults to `'`.
     * @param min_width the minimum number of characters to be printed including sign. Add left space if sign+val-digits are shorter.
     * @return the decimal string representation of the integral integer
     */
    template<jau::req::integral value_type>
    requires (sizeof(value_type) <= 8)
    std::string to_decstring(const value_type &v, const char separator = '\'', const nsize_t min_width = 0) noexcept {
        std::string str;
        appendDecString(str, v, separator, min_width);
        return str;
    }

    /**
    // *************************************************
    // *************************************************
    // *************************************************
     */

    template<class value_type>
    requires std::is_same_v<bool, std::remove_cv_t<value_type>>
    inline std::string to_string(const value_type &ref) {
        return ref ? "T" : "F";
    }

    template<typename CharT, std::size_t N>
    constexpr std::string to_string(const CharT (&ref)[N]) {
        return std::string(ref);
    }

    template<class value_type>
    requires std::is_same_v<jau::StringLiteral<value_type::size>, value_type> // jau::req::string_alike<value_type>
    constexpr std::string to_string(const value_type &ref) {
        return std::string(ref);
    }

    template<class value_type>
    requires jau::req::integer<value_type> ||
             jau::req::floating_point<value_type>
    inline std::string to_string(const value_type &ref) {
        return std::to_string(ref);
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             std::is_base_of_v<std::string, value_type>
    inline std::string to_string(const value_type &ref) {
        return ref;
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             std::is_base_of_v<std::string_view, value_type>
    inline std::string to_string(const value_type &ref) {
        return std::string(ref);
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             std::is_same_v<char*, jau::req::base_pointer<value_type>>
    inline std::string to_string(const value_type &ref) {
        return std::string(ref);
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!std::is_same_v<char*, jau::req::base_pointer<value_type>>) &&
             jau::req::pointer<value_type>
    inline std::string to_string(const value_type &ref) {
        return toHexString((void *)ref);  // NOLINT(bugprone-multi-level-implicit-pointer-conversion)
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             jau::req::has_toString_string<value_type>
    inline std::string to_string(const value_type &ref) {
        return ref.toString();
    }
    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             jau::req::has_toString_view<value_type>
    inline std::string to_string(const value_type &ref) {
        return std::string(ref.toString());
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             (!jau::req::has_toString_any<value_type>) &&
             jau::req::has_to_string_string<value_type>
    inline std::string to_string(const value_type &ref) {
        return ref.to_string();
    }
    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             (!jau::req::has_toString_any<value_type>) &&
             jau::req::has_to_string_view<value_type>
    inline std::string to_string(const value_type &ref) {
        return std::string(ref.to_string());
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             (!jau::req::has_toString_any<value_type>) &&
             (!jau::req::has_to_string_any<value_type>) &&
             jau::req::has_member_of_pointer<value_type>
    inline std::string to_string(const value_type &ref) {
        return toHexString((void *)ref.operator->());
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             (!jau::req::has_toString_any<value_type>) &&
             (!jau::req::has_to_string_any<value_type>) &&
             (!jau::req::has_member_of_pointer<value_type>) &&
             jau::req::has_free_to_string_view_other<value_type>
    inline std::string to_string(const value_type &ref) {
        return std::string(to_string(ref));
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             (!jau::req::has_toString_any<value_type>) &&
             (!jau::req::has_to_string_any<value_type>) &&
             (!jau::req::has_member_of_pointer<value_type>) &&
             (!jau::req::has_free_to_string_view_other<value_type>) &&
             jau::req::has_free_to_stringview<value_type>
    inline std::string to_string(const value_type &ref) {
        return std::string(to_stringview(ref));
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             (!jau::req::has_toString_any<value_type>) &&
             (!jau::req::has_to_string_any<value_type>) &&
             (!jau::req::has_member_of_pointer<value_type>) &&
             (!jau::req::has_free_to_string_view_other<value_type>) &&
             (!jau::req::has_free_to_stringview<value_type>) &&
             jau::req::has_free_to_string_string_other<value_type>
    inline std::string to_string(const value_type &ref) {
        return to_string(ref);
    }

    template<class value_type>
    requires (!jau::req::integral<value_type>) && (!jau::req::floating_point<value_type>) &&
             (!std::is_base_of_v<std::string, value_type>) &&
             (!std::is_base_of_v<std::string_view, value_type>) &&
             (!jau::req::pointer<value_type>) &&
             (!jau::req::wrapper<value_type>) &&
             (!jau::req::has_toString_any<value_type>) &&
             (!jau::req::has_to_string_any<value_type>) &&
             (!jau::req::has_member_of_pointer<value_type>) &&
             (!jau::req::has_free_to_stringview<value_type>) &&
             (!jau::req::has_free_to_string_any<value_type>)
    constexpr std::string to_string(const value_type &) {
        return "jau::to_string<T> n/a for type " + jau::make_ctti<value_type>().toString();
    }

    template<jau::req::wrapper T>
    inline std::string to_string(const T &ref) {
        return jau::to_string(jau::req::value_of(ref));
    }

    template<typename T>
    std::string to_string(std::vector<T> const &list, const std::string &delim) {
        if ( list.empty() ) {
            return std::string();
        }
        bool need_delim = false;
        std::string res;
        for ( const T &e : list ) {
            if ( need_delim ) {
                res.append(delim);
            }
            res.append(to_string(e));
            need_delim = true;
        }
        return res;
    }
    template<typename T>
    std::string to_string(std::vector<T> const &list) { return to_string<T>(list, ", "); }

    template<typename T>
    std::string to_string(std::vector<T> const &list, const std::string &delim, const nsize_t radix) {
        if ( list.empty() ) {
            return std::string();
        }
        bool need_delim = false;
        std::string res;
        for ( const T &e : list ) {
            if ( need_delim ) {
                res.append(delim);
            }
            res.append(to_string(e, radix));
            need_delim = true;
        }
        return res;
    }
    template<typename T>
    std::string to_string(std::vector<T> const &list, const nsize_t radix) { return to_string<T>(list, ", ", radix); }

    /**@}*/

}  // namespace jau

/** \example test_intdecstring01.cpp
 * This C++ unit test validates the jau::to_decstring implementation
 */

#endif /* JAU_STRING_UTIL_HPP_ */
