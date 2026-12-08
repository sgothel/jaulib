/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2020-2026 Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this file,
 * you can obtain one at https://opensource.org/license/mit/.
 */

#ifndef JAU_INT_MATH_HPP_
#define JAU_INT_MATH_HPP_

#include <bit>
#include <climits>
#include <cmath>
#include <concepts>

#include <jau/base_math.hpp>
#include <jau/int_math_ct.hpp>
#include <jau/type_concepts.hpp>

namespace jau {

    /** \addtogroup Integer
     *
     *  @{
     */

    /**
     * base_math: arithmetic types, i.e. integral + floating point types
     * int_math: integral types
     * float_math: floating point types
    // *************************************************
    // *************************************************
    // *************************************************
     */

    // Remember: constexpr specifier used in a function or static data member (since C++17) declaration implies inline.

    /** Returns true of the given integer value is zero. */
    template<std::integral T>
    constexpr bool is_zero(const T& a) noexcept {
        return 0 == a;
    }

    /**
     * Returns true if both values are equal.
     *
     * @tparam T an integral type
     * @param a value to compare
     * @param b value to compare
     */
    template<std::integral T>
    constexpr bool equals(const T& a, const T& b) noexcept {
        return a == b;
    }

    /**
     * Returns true if both values are equal, i.e. their absolute delta <= `allowed_deviation`.
     *
     * @tparam T an integral type
     * @param a value to compare
     * @param b value to compare
     * @param allowed_deviation allowed deviation
     */
    template<std::integral T>
    constexpr bool equals(const T& a, const T& b, const T& allowed_deviation) noexcept {
        return std::abs(a - b) <= allowed_deviation;
    }

    /**
     * Round up w/ branching in O(1)
     *
     * @tparam T an unsigned integral number type
     * @tparam U an unsigned integral number type
     * @param n to be aligned number
     * @param align_to alignment boundary, must not be 0
     * @return n rounded up to a multiple of align_to
     */
    template<jau::req::unsigned_integral T, jau::req::unsigned_integral U>
    constexpr T round_up(const T n, const U align_to) {
        assert(align_to != 0);  // align_to must not be 0

        if ( n % align_to ) {
            return n + (align_to - (n % align_to));
        } else {
            return n;
        }
    }

    /**
     * Round down w/ branching in O(1)
     *
     * @tparam T an unsigned integral number type
     * @tparam U an unsigned integral number type
     * @param n to be aligned number
     * @param align_to alignment boundary
     * @return n rounded down to a multiple of align_to
     */
    template<jau::req::unsigned_integral T, jau::req::unsigned_integral U>
    constexpr T round_down(T n, U align_to) {
        return align_to == 0 ? n : (n - (n % align_to));
    }

    /**
     * Power of 2 test in O(1), i.e. test whether a single bit is set
     *
     * Uses either
     * - C++20: std::has_single_bit
     * - else: [bithacks Test PowerOf2](http://www.graphics.stanford.edu/~seander/bithacks.html#DetermineIfPowerOf2)
     *   - Branching may occur due to relational operator.
     *
     * @tparam T an unsigned integral number type
     * @param x the unsigned integral number
     * @return true if arg is 2^n for some x > 0
     * @see std::has_single_bit()
     */
    template<jau::req::unsigned_integral T>
    constexpr bool is_power_of_2(const T x) noexcept {
        if constexpr ( is_cxx20() ) {
            return std::has_single_bit(x);
        } else {
            return x && 0 == (x & (x - 1));
        }
    }

    /**
     * Returns the base-2 logarithmic of the given unsigned integral value using bit-operations.
     *
     * If v == 0, returns std::numeric_limits<unsigned int>::max()
     *
     * @param v, where 2^x=v
     * @return x of 2^x=v w/ v>0, or std::numeric_limits<unsigned int>::max() w/ v==0
     * @see std::bit_width
     * @see std::countl_zero
     */
    template<jau::req::unsigned_integral T>
    constexpr unsigned int log2i(T v) noexcept {
        return (unsigned int)std::bit_width<T>(v) - 1U;
    }

    /**
     * Returns log2i(bytesize*8), e.g. to bit-shift whole byte values
     *
     * If bytesize is not of power2, zero is returned.
     *
     * @param bytesize number of bytes
     * @return log2i(bytesize*8)
     * @see jau::log2i()
     */
    constexpr unsigned int log2_byteshift(const size_t bytesize) noexcept {
        if( !jau::is_power_of_2(bytesize) ) {
            return 0;
        }
        return jau::log2i(bytesize*8U);
    }

    /**
     * If the given {@code n} is not is_power_of_2() return next_power_of_2(),
     * otherwise return {@code n} unchanged.
     *
     * Uses either
     * - C++20: std::bit_ceil
     * - else: is_power_of_2 and ct_next_power_of_2
     *
     * @see std::bit_ceil()
     */
    template<jau::req::unsigned_integral T>
    constexpr T bit_ceil(const T n) noexcept {
        if constexpr ( is_cxx20() ) {
            return std::bit_ceil(n);
        } else if ( is_power_of_2(n) ) {
            return n;
        } else {
            return ct_next_power_of_2(n);
        }
    }

    /**
     * Return the index of the highest set bit w/ branching (loop) in O(n/2).
     *
     * @tparam T an unsigned integral number type
     * @param x value
     */
    template<jau::req::unsigned_integral T>
    constexpr nsize_t high_bit(T x) {
        nsize_t hb = 0;
        for ( nsize_t s = (CHAR_BIT * sizeof(T)) >> 1u; s > 0; s >>= 1u ) {
            const nsize_t z = s * ((~jau::ct_is_zero(x >> s)) & 1);
            hb += z;
            x >>= z;
        }
        return hb + x;
    }

    /**
     * Returns the number of set bits within given unsigned integral
     *
     * @tparam T an unsigned integral number type
     * @param n value
     */
    template<jau::req::unsigned_integral T>
    constexpr unsigned int bit_count(T n) noexcept {
        return (unsigned int)std::popcount(n);
    }

    /**
     * Query whether `__builtin_add_overflow` is available
     * via `__has_builtin(__builtin_add_overflow)`.
     */
    consteval_cxx20 bool has_builtin_add_overflow() noexcept {
        #if defined __has_builtin && __has_builtin(__builtin_add_overflow)
            return true;
        #else
            return false;
        #endif
    }
    /**
     * Query whether `__builtin_sub_overflow` is available
     * via `__has_builtin(__builtin_sub_overflow)`.
     */
    consteval_cxx20 bool has_builtin_sub_overflow() noexcept {
        #if defined __has_builtin && __has_builtin(__builtin_sub_overflow)
            return true;
        #else
            return false;
        #endif
    }
    /**
     * Query whether `__builtin_mul_overflow` is available
     * via `__has_builtin(__builtin_mul_overflow)`.
     */
    consteval_cxx20 bool has_builtin_mul_overflow() noexcept {
        #if defined __has_builtin && __has_builtin(__builtin_mul_overflow)
            return true;
        #else
            return false;
        #endif
    }

    /**
     * Integer overflow aware addition returning true if overflow occurred,
     * otherwise false having the result stored in res.
     *
     * Implementation uses [Integer Overflow Builtins](https://gcc.gnu.org/onlinedocs/gcc/Integer-Overflow-Builtins.html)
     * if available, otherwise its own implementation.
     *
     * @tparam T an integral integer type
     * @tparam
     * @param a operand a
     * @param b operand b
     * @param res storage for result
     * @return true if overflow, otherwise false
     */
    template<std::integral T>
    constexpr bool add_overflow(const T a, const T b, T& res) noexcept {
        if constexpr ( has_builtin_add_overflow() ) {
            return __builtin_add_overflow(a, b, &res);
        } else {
            // overflow:  a + b > R+ -> a > R+ - b, with b >= 0
            // underflow: a + b < R- -> a < R- - b, with b < 0
            if ( (b >= 0 && a > std::numeric_limits<T>::max() - b) ||
                 (b < 0 && a < std::numeric_limits<T>::min() - b) ) {
                return true;
            } else {
                res = a + b;
                return false;
            }
        }
    }

    /**
     * Integer overflow aware subtraction returning true if overflow occurred,
     * otherwise false having the result stored in res.
     *
     * Implementation uses [Integer Overflow Builtins](https://gcc.gnu.org/onlinedocs/gcc/Integer-Overflow-Builtins.html)
     * if available, otherwise its own implementation.
     *
     * @tparam T an integral integer type
     * @tparam
     * @param a operand a
     * @param b operand b
     * @param res storage for result
     * @return true if overflow, otherwise false
     */
    template<std::integral T>
    constexpr bool sub_overflow(const T a, const T b, T& res) noexcept {
        if constexpr ( has_builtin_sub_overflow() ) {
            return __builtin_sub_overflow(a, b, &res);
        } else {
            // overflow:  a - b > R+ -> a > R+ + b, with b < 0
            // underflow: a - b < R- -> a < R- + b, with b >= 0
            if ( (b < 0 && a > std::numeric_limits<T>::max() + b) ||
                 (b >= 0 && a < std::numeric_limits<T>::min() + b) ) {
                return true;
            } else {
                res = a - b;
                return false;
            }
        }
    }

    /**
     * Integer overflow aware multiplication returning true if overflow occurred,
     * otherwise false having the result stored in res.
     *
     * Implementation uses [Integer Overflow Builtins](https://gcc.gnu.org/onlinedocs/gcc/Integer-Overflow-Builtins.html)
     * if available, otherwise its own implementation.
     *
     * @tparam T an integral integer type
     * @tparam
     * @param a operand a
     * @param b operand b
     * @param res storage for result
     * @return true if overflow, otherwise false
     */
    template<std::integral T>
    constexpr bool mul_overflow(const T a, const T b, T& res) noexcept {
        if constexpr ( has_builtin_mul_overflow() ) {
            return __builtin_mul_overflow(a, b, &res);
        } else {
            // overflow: a * b > R+ -> a > R+ / b
            if ( (b > 0 && abs(a) > std::numeric_limits<T>::max() / b) ||
                 (b < 0 && abs(a) > std::numeric_limits<T>::min() / b) ) {
                return true;
            } else {
                res = a * b;
                return false;
            }
        }
    }

    /**
     * Returns the greatest common divisor (GCD) of the two given integer values following Euclid's algorithm from Euclid's Elements ~300 BC,
     * using the absolute positive value of given integers.
     *
     * Returns zero if a and b is zero.
     *
     * Note implementation uses modulo operator `(a/b)*b + a % b = a `,
     * i.e. remainder of the integer division - hence implementation uses `abs(a) % abs(b)`
     * in case the integral T is a signed type (dropped for unsigned).
     *
     * Implementation is similar to std::gcd(), however, it uses a fixed common type T
     * and a while loop instead of compile time evaluation via recursion.
     *
     * @tparam T integral type
     * @tparam
     * @param a integral value a
     * @param b integral value b
     * @return zero if a and b are zero, otherwise the greatest common divisor (GCD) of a and b,
     */
    template<jau::req::signed_integral T>
    constexpr T gcd(T a, T b) noexcept {
        T a_ = abs(a);
        T b_ = abs(b);
        while ( b_ != 0 ) {
            const T t = b_;
            b_ = a_ % b_;
            a_ = t;
        }
        return a_;
    }

    template<jau::req::unsigned_integral T>
    constexpr T gcd(T a, T b) noexcept {
        while ( b != 0 ) {
            const T t = b;
            b = a % b;
            a = t;
        }
        return a;
    }

    /**
     * Integer overflow aware calculation of least common multiple (LCM) following Euclid's algorithm from Euclid's Elements ~300 BC.
     * @tparam T integral type
     * @tparam
     * @param result storage for lcm result: zero if a and b are zero, otherwise lcm of a and b
     * @param a integral value a
     * @param b integral value b
     * @return true if overflow, otherwise false for success
     */
    template<std::integral T>
    constexpr bool lcm_overflow(const T a, const T b, T& result) noexcept {
        const T _gcd = gcd<T>(a, b);
        if ( 0 < _gcd ) {
            T r;
            if ( mul_overflow(a, b, r) ) {
                return true;
            } else {
                result = r / _gcd;
                return false;
            }
        } else {
            result = 0;
            return false;
        }
    }

    /**
     * Returns the number of decimal digits of the given uint8_t value using integer non-branching sum.
     * @param x the unsigned integral integer
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return decimal digit count
     */
    constexpr uint32_t digits10(uint8_t x, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        using namespace jau::int_literals;
        // 2 cmov/setcc ops for uint8_t
        return 1_u8 + (x >= 10_u8) + (x >= 100_u8) + (x >= 1'000_u8) + (x >= 10'000_u8);
    }

    /**
     * Returns the number of decimal digits of the given uint16_t value using integer non-branching sum.
     * @param x the unsigned integral integer
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return decimal digit count
     */
    constexpr uint32_t digits10(uint16_t x, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        using namespace jau::int_literals;
        // 4 cmov/setcc ops for uint16_t
        return 1_u16 + (x >= 10_u16) + (x >= 100_u16) + (x >= 1'000_u16) + (x >= 10'000_u16);
    }

    /**
     * Returns the number of decimal digits of the given uint32_t value using integer non-branching sum.
     * @param x the unsigned integral integer
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return decimal digit count
     */
    constexpr uint32_t digits10(uint32_t x, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        using namespace jau::int_literals;
        // 9 cmov/setcc ops for uint32_t
        return 1_u32 + (x >= 10_u32) + (x >= 100_u32) + (x >= 1'000_u32) + (x >= 10'000_u32)
            + (x >= 100'000_u32) + (x >= 1'000'000_u32) + (x >= 10'000'000_u32)
            + (x >= 100'000'000_u32) + (x >= 1'000'000'000_u32);
    }

    /**
     * Returns the number of decimal digits of the given uint64_t value using integer non-branching sum.
     * @param x the unsigned integral integer
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return decimal digit count
     */
    constexpr uint32_t digits10(uint64_t x, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        using namespace jau::int_literals;
        return x < 10'000'000'000_u64
         ? digits10(static_cast<std::uint32_t>(x)) // 1..10 digits
         : 10_u32 + digits10(static_cast<std::uint32_t>(x / 10'000'000'000_u64)); // x/1e10 < 2^32: single 64-bit multiply + shift
    }

    /**
     * Returns the number of decimal digits of the given signed integral value using integer non-branching sum.
     * @tparam T a signed integral integer type
     * @param x the signed integral integer
     * @param sign_is_digit if true (default), adds 1 if value is negative.
     * @return decimal digit count
     */
    template<jau::req::signed_integral T>
    requires(sizeof(T) <= sizeof(int64_t))
    constexpr uint32_t digits10(T x, bool sign_is_digit=true) noexcept {
        using namespace jau::int_literals;
        using U = std::make_unsigned_t<T>;
        if ( x >= 0 ) {
            return digits10(static_cast<U>(x));
        } else {
            return digits10(static_cast<U>( invert_sign(x) )) + (sign_is_digit ? 1_u32 : 0_u32);
        }
    }

    /**
     * Returns the number of hexadecimal digits of the given unsigned integral value using integer non-branching bit_width, add and shift.
     * @tparam T an unsigned integral integer type
     * @param x the unsigned integral integer
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return hexadecimal digit count
     */
    template<jau::req::unsigned_integral T>
    constexpr uint32_t digits16(T x, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        using namespace jau::int_literals;
        return std::max<uint32_t>(1_u32, (static_cast<uint32_t>(std::bit_width(x)) + 3_u32) >> 2_u32);
    }

    /**
     * Returns the number of hexadecimal digits of the given signed integral value using integer non-branching bit_width, add and shift.
     * @tparam T a signed integral integer type
     * @param x the signed integral integer
     * @param sign_is_digit if true (default), adds 1 if value is negative.
     * @return hexadecimal digit count
     */
    template<jau::req::signed_integral T>
    constexpr uint32_t digits16(T x, bool sign_is_digit=true) noexcept {
        using namespace jau::int_literals;
        using U = std::make_unsigned_t<T>;
        if ( x >= 0 ) {
            return digits16<U>(static_cast<U>(x));
        } else {
            return digits16<U>(static_cast<U>( invert_sign(x) )) + (sign_is_digit ? 1_u32 : 0_u32);
        }
    }

    /**
     * Returns the number of octal digits of the given unsigned integral value using integer non-branching bit_width, add and multiply-shift.
     * @tparam T an unsigned integral integer type
     * @param x the unsigned integral integer
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return octal digit count
     */
    template<jau::req::unsigned_integral T>
    constexpr uint32_t digits8(T x, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        using namespace jau::int_literals;
        // `bw / 3_u32` -> multiply-shift, i.e. `(bw + 2) * 0xAAAB_u32 >> 17`
        return std::max<uint32_t>(1_u32, (static_cast<uint32_t>(std::bit_width(x)) + 2_u32) / 3_u32);
    }

    /**
     * Returns the number of octal digits of the given signed integral value using integer non-branching bit_width, add and multiply-shift.
     * @tparam T a signed integral integer type
     * @param x the signed integral integer
     * @param sign_is_digit if true (default), adds 1 if value is negative.
     * @return octal digit count
     */
    template<jau::req::signed_integral T>
    constexpr uint32_t digits8(T x, bool sign_is_digit=true) noexcept {
        using namespace jau::int_literals;
        using U = std::make_unsigned_t<T>;
        if ( x >= 0 ) {
            return digits8<U>(static_cast<U>(x));
        } else {
            return digits8<U>(static_cast<U>( invert_sign(x) )) + (sign_is_digit ? 1_u32 : 0_u32);
        }
    }

    /**
     * Returns the number of binary digits of the given unsigned integral value using integer non-branching bit_width.
     * @tparam T an unsigned integral integer type
     * @param x the unsigned integral integer
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return binary digit count
     */
    template<jau::req::unsigned_integral T>
    constexpr uint32_t digits2(const T x, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        using namespace jau::int_literals;
        return std::max<uint32_t>(1_u32, std::bit_width(x));
    }

    /**
     * Returns the number of binary digits of the given signed integral value using integer non-branching bit_width.
     * @tparam T a signed integral integer type
     * @param x the signed integral integer
     * @param sign_is_digit if true (default), adds 1 if value is negative.
     * @return binary digit count
     */
    template<jau::req::signed_integral T>
    constexpr uint32_t digits2(T x, bool sign_is_digit=true) noexcept {
        using namespace jau::int_literals;
        using U = std::make_unsigned_t<T>;
        if ( x >= 0 ) {
            return digits2<U>(static_cast<U>(x));
        } else {
            return digits2<U>(static_cast<U>( invert_sign(x) )) + (sign_is_digit ? 1_u32 : 0_u32);
        }
    }

    /**
     * Returns the number of digits of the given unsigned integral value number and the given radix.
     *
     * Implementation uses high-performance integer versions for radix 2, 8, 10 and 16. Otherwise log10.
     *
     * @tparam T an unsigned integral integer type
     * @param x the unsigned integral integer
     * @param radix base of the number system, e.g. 2 binary, 8 octal, 10 decimal, 16 hexadecimal, ..
     * @param sign_is_digit defaults to false, non-functional for unsigned types but exists to match signed template overload.
     * @return digit count in given radix presentation
     */
    template<jau::req::unsigned_integral T>
    requires(sizeof(T) <= sizeof(uint64_t))
    constexpr uint32_t digits(const T x, const uint32_t radix, [[maybe_unused]] bool sign_is_digit=false) noexcept {
        switch ( radix ) {
            case 2:
                return digits2(x);
            case 8:
                return digits8(x);
            case 10:
                return digits10(x);
            case 16:
                return digits16(x);
            default:
                return 1 + static_cast<uint32_t>(std::log10<T>(x) / std::log10<T>(radix));
        }
    }

    /**
     * Returns the number of digits of the given signed integral value number and the given radix.
     *
     * Implementation uses high-performance integer versions for radix 2, 8, 10 and 16. Otherwise log10.
     *
     * @tparam T a signed integral integer type
     * @param x the signed integral integer
     * @param radix base of the number system, e.g. 2 binary, 8 octal, 10 decimal, 16 hexadecimal, ..
     * @param sign_is_digit if true (default), adds 1 if value is negative.
     * @return digit count in given radix presentation
     */
    template<jau::req::signed_integral T>
    requires(sizeof(T) <= sizeof(int64_t))
    constexpr uint32_t digits(const T x, const uint32_t radix, bool sign_is_digit=true) noexcept {
        using namespace jau::int_literals;
        switch ( radix ) {
            case 2:
                return digits2(x, sign_is_digit);
            case 8:
                return digits8(x, sign_is_digit);
            case 10:
                return digits10(x, sign_is_digit);
            case 16:
                return digits16(x, sign_is_digit);
            default:
                return 1 + static_cast<uint32_t>(std::log10<T>(x) / std::log10<T>(radix)) + (sign_is_digit ? 1_u32 : 0_u32);
        }
    }

    /**@}*/

}  // namespace jau

#endif /* JAU_INT_MATH_HPP_ */
