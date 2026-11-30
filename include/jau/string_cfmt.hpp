/**
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2021-2026 Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this
 * file, You can obtain one at https://opensource.org/license/mit/.
 *
 */

#ifndef JAU_STRING_CFMT_HPP_
#define JAU_STRING_CFMT_HPP_

#include <sys/types.h>
#include <cassert>
#include <cerrno>
#include <concepts>
#include <cinttypes> // NOLINT(unused-includes): For user's PRIxYY macros
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <ostream>
#include <string>
#include <string_view>
#include <type_traits>
#include <iostream>

#include <jau/base_math.hpp>
#include <jau/byte_util.hpp>
#include <jau/cpp_lang_util.hpp>
#include <jau/int_math.hpp>
#include <jau/int_types.hpp>
#include <jau/exceptions.hpp>
#include <jau/float_types.hpp>
#include <jau/packed_attribute.hpp>
#include <jau/type_concepts.hpp>
#include <jau/string_util.hpp>
#include <jau/cpp_pragma.hpp>
#include <jau/enum_util.hpp>

namespace jau::cfmt {
    using namespace jau::enums;

    /** @defgroup StringCFormat jau::cfmt, a snprintf compliant string formatter
     *  jau::cfmt, a snprintf compliant runtime string format and compile-time validator
     *
     * @anchor jau_cfmt_header
     * ## jau::cfmt, a snprintf compliant runtime string format and compile-time validator
     *
     * jau::cfmt complements \ref StringUtils.
     *
     * ### Features
     * - Compatible with [fprintf](https://en.cppreference.com/w/cpp/io/c/fprintf)- and [snprintf](https://www.man7.org/linux/man-pages/man3/snprintf.3p.html)-formatting
     * - Compile type validation of arguments against the format string
     *   - Possible via `consteval` capable `constexpr` implementation
     *   - Live response via `static_assert` expressions within your IDE
     *   - Example using `jau_string_check(fmt, ...)` macro utilizing `jau::cfmt::check2`
     *     The macro resolves the passed arguments types via `decltype` to be utilized for `jau::cfmt::check2`
     *   ```
     *     auto &thing = ...; // assume template- or polymorphic-type
     *     jau_string_check("Hello %s %u, thing %?", "World", 2.0, thing); // shows static_assert() argument error for argument 2 (float, not unsigned integral)
     *     jau_string_checkLine("Hello %s %u, thing  %?", "World", 2.0, thing); // shows static_assert() source-line error for argument 2 (float, not unsigned integral)
     *   ```
     * - Runtime safe string formatting via `jau::cfmt::format`
     *   ```
     *     auto &thing = ...; // assume template- or polymorphic-type
     *     std::string s0 = "World";
     *     std::string s1 = jau::cfmt::format("Hello %s, %d + %d = %'d; thing %?", s0, 1, 1, 2000, thing);
     *     std::string s3 = jau::cfmt::format_h(100, "Hello %s, %d + %d = %'d; thing %?", s0, 1, 1, 2000, thing); // using a string w/ reserved size of 100
     *
     *     // string concatenation, each `formatR` appends to the given referenced string
     *     std::string concat;
     *     concat.reserve(1000);
     *     jau::cfmt::formatR(concat, "Hello %s, %d + %d = %'d, thing %?", s0, 1, 1, 2000, thing);
     *     ...
     *     jau::cfmt::formatR(concat, "%#b", 2U);
     *   ```
     * - Both, compile time check and runtime formatting via `jau_format_string` macro (the actual goal)
     *   ```
     *     std::string s1 = jau_format_string("Hello %s, %d + %d = %'d, thing %?", s0, 1, 1, 2000, thing);
     *     std::string s2 = jau_format_string_h(100, "Hello %s, %d + %d = %'d, thing %?", s0, 1, 1, 2000, thing); // using a string w/ reserved size of 100
     *   ```
     * - Offers certain [safety guarantees](#jau_cfmt_safety).
     *
     * @anchor jau_cfmt_type_conv
     * ### Type Conversion
     * Implementation follows type conversion rules compatible with
     * [variadic default conversion](https://en.cppreference.com/w/cpp/language/variadic_arguments#Default_conversions).
     *
     * Conversion behavior (see [conversion specifiers](#jau_cfmt_conv_spec) below):
     * - The [length modifier](#jau_cfmt_len_mods) is parsed, but *ignored* for argument type validation - (*Extension*)
     * - [Automatic type conversion](#jau_cfmt_auto_conv) is supported, i.e. having the argument type determine the conversion using specifier `?`- (*C++ Extension*)
     * - Wrapper type acceptance for integrals and enumerations using the underlying type, see `jau::req::wrapper` - (*C++ Extension*)
     * - Floating point promotion of float to double, see jau::cfmt::floating_point_promotion
     * - Promotion for integral conversion of integrals, unscoped-enumerations and non-*stringifiable* scoped-enumerations
     *   - signed: `int32_t` or `int64_t`, see jau::cfmt::signed_integral_promotion32 and jau::cfmt::signed_integral_promotion64
     *   - unsigned: `uint32_t` or `uint64_t`, see jau::cfmt::unsigned_integral_promotion32 and jau::cfmt::unsigned_integral_promotion64
     *   - boolean: `bool` (kept for potential string), reduced to values `0` and `1`
     *   - enumeration types - (*C++ Extension*)
     *     - signed underlying type and not-*stringifiable*: jau::cfmt::signed_integral_promotion32 or jau::cfmt::signed_integral_promotion64
     *     - unsigned underlying type and not-*stringifiable*: jau::cfmt::unsigned_integral_promotion32 or jau::cfmt::unsigned_integral_promotion64
     *   See also [va_arg](https://en.cppreference.com/w/cpp/utility/variadic/va_arg)
     * - Void pointer tolerance
     * - `nullptr` pointer tolerance similar to `glibc`
     *   - `%s` string conversion produces `(null)`
     *   - `%p` pointer conversion produces `(nil)`
     * - [String conversion types](#jau_cfmt_ext_arg_type_conv) - (*C++ Extension*)
     *   - `char*`, `std::string`, `std::string_view`, `bool`
     *   - Any *stringifiable* type producing `std::string_view` or `std::string`
     *     via member `toString` or free `to_string` or `to_string_view`
     * - Signedness conversion
     *   - Allows positive signed to unsigned type conversion
     *     - Value check at runtime only
     *   - Allows unsigned to signed type conversion if sizeof(unsigned type) < sizeof(signed_integral_promotion64)
     *     - Compile time check
     *   - Otherwise fails intentionally
     *   - Unified `char` formatting as `signed char` across all platforms
     *
     * #### Behavior
     * - No exceptions are thrown (see [safety](#jau_cfmt_safety) below)
     * - Neither static nor thread-local heap is used, only stack-space and user given objects
     * - Runtime Errors
     *   - Failed runtime checks will inject an error market,
     *     e.g. `<E#1@1234:Cnv>` where the 1st argument caused a conversion error (`Cnv`)
     *     as detected in `string_cfmt.hpp` line 1234.
     *   - Argument 0 indicated an error in the format string.
     *   - `Len` tags a length modifier error
     *   - `Prec` tags a missing precision number or `*` in format error
     *   - `CnvSpec` tags a conversion specifier error
     *   - `CnvArg` tags a conversion specifier argument mismatch error
     *
     * @anchor jau_cfmt_safety
     * ### Safety
     * - [Thread-safety](https://www.man7.org/linux/man-pages/man7/attributes.7.html): MT-Safe
     * - [Signal-safety](https://www.man7.org/linux/man-pages/man7/signal-safety.7.html)
     *   - `jau::cfmt::append_cap`: AS-Safe
     *   - `jau::cfmt::append` if passing `std::string` w/ `maxLen = capacity - 1`: AS-Safe
     * - All functions are `noexcept` safe
     *
     * #### Implementation Details
     * - Validates argument types against format string at compile time (consteval)
     * - Formats resulting string using argument values against format string at runtime
     * - Written in C++20 using template argument pack w/ save argument type checks
     * - Type erasure to wider common denominator, i.e. `uint64`, `const char* const`, `std::string_view`,
     *   reducing code footprint
     *
     * ### Supported Format String
     *
     * `%[flags][width][.precision][length modifier]conversion`
     *
     * #### Flags
     * The following flags are supported
     * - `#`: hash, C99. Adds leading prefix for `radix != 10`.
     * - `0`: zeropad, C99
     * - `-`: left, C99
     * - <code>&nbsp;</code>: space, C99
     * - `+`: plus, C99
     * - ``'``: thousands, POSIX (quotation mark)
     * - `,`: thousands, OpenJDK (comma, alias for Java users)
     *
     * #### Width and Precision
     * Width and precision also supports `*` to use the next argument for its value.
     *
     * However, `*m$` (decimal integer `m`) for the `m`-th argument is not yet supported.
     *
     * @anchor jau_cfmt_len_mods
     * #### Length Modifiers
     * The following length modifiers are supported
     * - `hh` [unsigned] char, ignored for floating point
     * - `h` [unsigned] short, ignored for floating point
     * - `l` [unsigned] long, ignored for floating point
     * - `ll` [unsigned] long long
     * - `q` deprecated synonym for `ll`
     * - `L` long double
     * - `j` uintmax_t or intmax_t
     * - `z` size_t or ssize_t
     * - `Z` deprecated synonym for `z`
     * - `t` ptrdiff_t
     *
     * The *length modifier* is parsed, but *ignored* for argument type validation, due to
     * - Not required for correctness as this implementation tracks argument types via template-paramter-packs
     * - Ignored with auto-conversion, see below
     * - Considerably increased performance of the implementation
     *
     * Hence you are allowed to not pass the length modifier in your format.
     *
     * @anchor jau_cfmt_conv_spec
     * #### Conversion Specifiers
     * The following standard conversion specifiers are supported (see [type conversion](#jau_cfmt_type_conv) above).
     *
     *  Spec | Alias | std | Argument Type (jau::req)               | cspec_t            | Notes                             |
     *  :----| :-----| :---| :--------------------------------------| :------------------| :---------------------------------|
     *  `c`  |       | S   | `character`                            | `character`        |                                   |
     *  `s`  |       | S/X | `stringifiable`                        | `string`           | incl. `boolean` and `enumeration` |
     *  `p`  |       | S   | `pointer`                              | `pointer`          | incl. `char_pointer`              |
     *  `d`  | `i`   | S   | `signed_integer`, `enumeration`        | `signed_integer`   | decimal, `enumeration` must be signed |
     *  `u`  |       | S   | `unsigned_integer`, `enumeration`      | `unsigned_integer` | decimal representation            |
     *  `o`  |       | S   | `unsigned_integer`, `enumeration`      | `unsigned_integer` | octal representation              |
     *  `x`  |       | S   | `unsigned_integer`, `enumeration`      | `unsigned_integer` | hexadecimal representation        |
     *  `b`  |       | X   | `unsigned_integer`, `enumeration`      | `unsigned_integer` | binary representation w/ prefix `0b` (`#`) |
     *  `f`  | `F`   | S   | `floating-point`                       | `floating_point`   | double floatint-point             |
     *  `e`  | `E`   | S   | `floating-point`                       | `floating_point`   | double, exponential low- and capital `E` |
     *  `g`  | `G`   | S   | `floating-point`                       | `floating_point`   | double, alternate exponential low- and capital `E` |
     *  `a`  | `A`   | S   | `floating-point`                       | `floating_point`   | double, hexadecimal low- and capital chars |
     *  `?`  |       | X   | [auto-conversion](#jau_cfmt_auto_conv) | `any`              | see auto-conversion below         |
     *
     * `std` values: **S** for C99 or POSIX standard and **X** for our own extension.
     *
     * @anchor jau_cfmt_auto_conv
     * #### Auto-Conversion
     * The auto conversion specifier `?` can be used to pass template- and polymorphic-types.
     * The argument-type defines the used conversion (see table below).
     *
     * This is a convenient way to pass template- and polymorphic-types w/o knowing them exactly,
     * similar to the C++ streamout API.
     *
     * Auto conversion supports jau::req::wrapper type arguments like regular defined arguments.
     *
     * The length modifier is set to plength_t::any, i.e. no value length restriction applies.
     *
     *  Argument Type (jau::req)           | Spec | cspec_t            | Notes                             |
     *  :----------------------------------| :----| :------------------| :---------------------------------|
     *  `plain_character`                  | `c`  | `character`        |                                   |
     *  `signed_integer`                   | `d`  | `signed_integer`   | !`boolean`, !`plain_character`    |
     *  `unsigned_integer`                 | `u`  | `unsigned_integer` | !`boolean`, !`plain_character`    |
     *  `enumeration` / `signed_integer`   | `d`  | `signed_integer`   | !`stringifiable`                  |
     *  `enumeration` / `unsigned_integer` | `u`  | `unsigned_integer` | !`stringifiable`                  |
     *  `floating-point`                   | `f`  | `floating_point`   |                                   |
     *  `pointer`                          | `p`  | `pointer`          | !`char_pointer`                   |
     *  `boolean`                          | `s`  | `string`           | `true` or `false`                 |
     *  `enumeration`                      | `s`  | `string`           | if `stringifiable`                |
     *  `stringifiable`                    | `s`  | `string`           | incl. `boolean` and `enumeration` |
     *
     * @anchor jau_cfmt_ext_arg_type_conv
     * #### Extended Argument-Types for Conversion Specifier
     *   - `s` string
     *     - `char *`
     *       - `nullptr` produces `(null)`
     *     - `std::string`, `std::string_view`
     *     - `bool`
     *     - any type w/ a free function 'to_string', producing either `std::string` or `std::string_view`
     *       - including enum types, instrumented via `JAU_MAKE_ENUM_STRING` or `JAU_MAKE_BITFIELD_ENUM_STRING`
     *     - any class exposing toString() or to_string() method _and_ a well formed default ctor
     *       - for compile time checks, the default ctor must be constexpr
     * - Integral
     *   - `enum` types
     *     - only supported if not `stringifiable`, i.e. if no free `to_string` method is provided
     *     - If underlying type is `unsigned`, it can't be used for signed integer conversion
     *   - `bool` as integral (number `0` or `1`)
     *
     * ### Build Specific Notes
     * #### JAU_CFMT_TRACK_FORMAT_OPTS_FMT
     * You may define compile-time macro `JAU_CFMT_TRACK_FORMAT_OPTS_FMT` to enable `std::string_view FormatOpts::fmt`
     * to track the original conversion specifier for debugging.
     * Disabled by default to save memory footprint and runtime costs.
     *
     * Example
     * ```
     * #define JAU_CFMT_TRACK_FORMAT_OPTS_FMT 1
     * ```
     *
     * #### JAU_CFMT_TRACK_FORMAT_OPTS_LEN
     * You may define compile-time macro `JAU_CFMT_TRACK_FORMAT_OPTS_LEN` to enable `plength_t FormatOpts::length_mod`
     * to track the passed plength_t modifier for debugging.
     * Disabled by default to save memory footprint and runtime costs.
     *
     * Example
     * ```
     * #define JAU_CFMT_TRACK_FORMAT_OPTS_LEN 1
     * ```
     *
     * ### Special Thanks
     * To the project [A printf / sprintf Implementation for Embedded Systems](https://github.com/mpaland/printf)
     * worked on by Marco Paland and many others. I have used their `test_suite.cpp` code within our unit test
     * `test_stringfmt_format.cpp` and also utilized their floating point parsing within
     * `append_float` and `append_efloat`.
     *
     * ### Further Documentation
     * - [C++ fprintf Reference](https://en.cppreference.com/w/cpp/io/c/fprintf)
     * - [Linux snprintf(3) man page](https://www.man7.org/linux/man-pages/man3/snprintf.3p.html)
     * - [FreeBSD snprintf(3) man page](https://man.freebsd.org/cgi/man.cgi?snprintf(3))
     * - [C++20 idioms for parameter packs](https://www.scs.stanford.edu/~dm/blog/param-pack.html)
     * - [A printf / sprintf Implementation for Embedded Systems](https://github.com/mpaland/printf)
     *
     *  @{
     */

    /// `int64_t` signed integral promotion type
    using signed_integral_promotion64 = int64_t;
    /// `uint64_t` unsigned integral promotion type
    using unsigned_integral_promotion64 = uint64_t;
    /// `int32_t` signed integral promotion type
    using signed_integral_promotion32 = int32_t;
    /// `uint32_t` unsigned integral promotion type
    using unsigned_integral_promotion32 = uint32_t;
    /// `double` floating-point promotion type
    using floating_point_promotion = double;

    /// Maximum net integral number decimal digits, up to uint64_t max() or int64_t min()
    constexpr inline size_t integral_max_digits10 = 20;

    /// Maximum net integral or floating-point number string len w/o EOS, including all double, 64-bit decimal, hexadecimal and octal presentations.
    constexpr inline uint32_t number_max_strlen = 32;

    /// Default floating-point precision, value 6
    constexpr inline uint32_t default_float_precision = 6;

    /// Default string reserved capacity w/o EOS (511)
    constexpr inline size_t default_string_capacity = 511;

    constexpr inline char auto_conversion_spec = '?';

    /// Global jau::cfmt configuration
    struct Config {
        /// Default ``'`` thousand's separator, see flags_t::thousands
        inline static constexpr char default_thousand_separator = '\'';
    };

    enum class pstate_t : uint8_t {
        error,
        outside,
        start,
        field_width,
        precision
    };
    constexpr static const char *to_string(pstate_t s) noexcept {
        switch( s ) {
            case pstate_t::outside:     return "outside";
            case pstate_t::start:       return "start";
            case pstate_t::field_width: return "width";
            case pstate_t::precision:   return "precision";
            default:                    return "error";
        }
    }

    /// Format flags
    enum class flags_t : uint8_t {
        none        = 0,                ///< no flag

        hash        = 1_u8 << 0, ///< actual flag `#`, C99
        zeropad     = 1_u8 << 1, ///< actual flag `0`, C99
        left        = 1_u8 << 2, ///< actual flag `-`, C99
        space       = 1_u8 << 3, ///< actual flag ` `, C99
        plus        = 1_u8 << 4, ///< actual flag `+`, C99
        thousands   = 1_u8 << 5, ///< actual flag `\'`, POSIX

        uppercase   = 1_u8 << 7  ///< uppercase, via conversion spec
    };
    JAU_MAKE_BITFIELD_ENUM_STRING_DECL(flags_t);

    /// Format length modifiers
    enum class plength_t : uint8_t {
        none,
        hh,  ///< char integer
        h,   ///< short integer
        l,   ///< long integer
        ll,  ///< long long integer
        L,   ///< long double float
        j,   ///< intmax_t or uintmax_t integer
        z,   ///< size_t or ssize_t integer
        t,   ///< ptrdiff_t
        any  ///< any size
    };
    JAU_MAKE_ENUM_STRING_DECL(plength_t);

    /// Format conversion specifier (fully defined w/ radix)
    enum class cspec_t : uint8_t {
        none,             ///< none
        any,              ///< `?` auto-conversion
        character,        ///< `c`
        string,           ///< `s`
        pointer,          ///< `p`
        signed_int,       ///< `d` or `i`
        unsigned_int,     ///< `o`, `x` or `X`, `u`, `b`
        floating_point,   ///< `f` or `F`
        exp_float,        ///< `e` or `E`
        alt_float,        ///< `g` or `G`
        hex_float         ///< `a` or `A`
    };
    JAU_MAKE_ENUM_STRING_DECL(cspec_t);

    constexpr char to_fmt_spec(cspec_t conversion) noexcept {
        switch( conversion ) {
            case cspec_t::any:              return '?';
            case cspec_t::character:        return 'c';
            case cspec_t::string:           return 's';
            case cspec_t::pointer:          return 'p';
            case cspec_t::signed_int:       return 'd';
            case cspec_t::unsigned_int:     return 'u'; // radix 10, 'x' radix 16, o' radix 8, 'b' radix 2
            case cspec_t::floating_point:   return 'f';
            case cspec_t::exp_float:        return 'e';
            case cspec_t::hex_float:        return 'a';
            case cspec_t::alt_float:        return 'g';
            default:                        return '!';
        }
    }

    template <typename T>
    requires jau::req::plain_character<T>
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::character;
    }
    template <typename T>
    requires jau::req::unsigned_integer<T> && (!jau::req::plain_character<T>)
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::unsigned_int;
    }
    template <typename T>
    requires jau::req::signed_integer<T> && (!jau::req::plain_character<T>)
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::signed_int;
    }
    template <typename T>
    requires jau::req::floating_point<T>
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::floating_point;
    }
    template <typename T>
    requires jau::req::pointer<T> && (!jau::req::char_pointer<T>)
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::pointer;
    }
    template <typename T>
    requires jau::req::stringifiable<T> || jau::req::boolean<T>
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::string;
    }
    template <typename T>
    requires jau::req::enumeration<T> && jau::req::unsigned_integral<std::underlying_type_t<T>>
             && (!jau::req::stringifiable<T>)
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::unsigned_int;
    }
    template <typename T>
    requires jau::req::enumeration<T> && jau::req::signed_integral<std::underlying_type_t<T>>
             && (!jau::req::stringifiable<T>)
    consteval cspec_t to_cspec() noexcept {
        return cspec_t::signed_int;
    }

    struct FormatOpts {
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_FMT
        std::string_view fmt;
#endif
        uint32_t width;
        uint32_t precision;
        uint32_t radix;
        flags_t flags;
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_LEN
        plength_t length_mod;
#endif
        cspec_t conversion;
        bool width_set;
        bool precision_set;

        constexpr FormatOpts() noexcept
        :
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_FMT
          fmt(),
#endif
          width(0), precision(0), radix(10),
          flags(flags_t::none),
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_LEN
          length_mod(plength_t::none),
#endif
          conversion(cspec_t::none),
          width_set(false), precision_set(false)
          { }

        constexpr void setWidth(uint32_t v) noexcept { width = v; width_set = true; }
        constexpr void setPrecision(uint32_t v) noexcept { precision = v; precision_set = true; }

        constexpr bool addFlag(char c) noexcept {
            switch( c ) {
                case '#':  flags |= flags_t::hash; break;
                case '0':  flags |= flags_t::zeropad; break;
                case '-':  flags |= flags_t::left; break;
                case ' ':  flags |= flags_t::space; break;
                case '+':  flags |= flags_t::plus; break;
                case '\'': flags |= flags_t::thousands; break;
                case ',':  flags |= flags_t::thousands; break;
                default:   return false;  // done, not a flag
            }
            return true; // a flag
        }

        CXX_ALWAYS_INLINE
        constexpr void validateFlags() noexcept {
            switch (conversion) {
                case cspec_t::unsigned_int:
                    // plus or space flag only for signed conversions
                    flags &= ~(flags_t::plus | flags_t::space);
                    [[fallthrough]];
                case cspec_t::signed_int:
                    if (precision_set) {
                        flags &= ~flags_t::zeropad;
                    }
                    break;
                default:
                    break;
            }  // switch( fmt_literal )
            if (is_set(flags, flags_t::left)) {
                flags &= ~flags_t::zeropad;
            }
            if (is_set(flags, flags_t::plus)) {
                flags &= ~flags_t::space;
            }
            if( 10 == radix ) {
                flags &= ~flags_t::hash;
            }
        }

        CXX_NO_INLINE
        constexpr bool setConversion(char fmt_literal) noexcept {
            radix = 10; // default
            switch (fmt_literal) {
                case auto_conversion_spec:
                    conversion = cspec_t::any;
                    break;
                case 'c':
                    conversion = cspec_t::character;
                    break;
                case 's':
                    conversion = cspec_t::string;
                    break;
                case 'p':
                    radix = 16;
                    flags |= flags_t::hash;
                    conversion = cspec_t::pointer;
                    break;

                case 'd':
                case 'i':
                    conversion = cspec_t::signed_int;
                    break;

                case 'o':
                    radix = 8;
                    conversion = cspec_t::unsigned_int;
                    break;

                case 'X':
                    flags |= flags_t::uppercase;
                    [[fallthrough]];
                case 'x':
                    radix = 16;
                    conversion = cspec_t::unsigned_int;
                    break;

                case 'u':
                    conversion = cspec_t::unsigned_int;
                    break;
                case 'b':
                    radix = 2;
                    conversion = cspec_t::unsigned_int;
                    break;

                case 'F':
                    flags |= flags_t::uppercase;
                    [[fallthrough]];
                case 'f':
                    conversion = cspec_t::floating_point;
                    break;

                case 'E':
                    flags |= flags_t::uppercase;
                    [[fallthrough]];
                case 'e':
                    conversion = cspec_t::exp_float;
                    break;

                case 'G':
                    flags |= flags_t::uppercase;
                    [[fallthrough]];
                case 'g':
                    conversion = cspec_t::alt_float;
                    break;

                case 'A':
                    flags |= flags_t::uppercase;
                    [[fallthrough]];
                case 'a':
                    conversion = cspec_t::hex_float;
                    break;

                default:
                    return false;
            }  // switch( fmt_literal )
            validateFlags();
            return true;
        }

        CXX_NO_INLINE
        constexpr void reset() noexcept {
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_FMT
            fmt = std::string_view();
#endif
            width = 0;
            precision = 0;
            radix = 10;
            flags = flags_t::none;
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_LEN
            length_mod = plength_t::none;
#endif
            conversion = cspec_t::none;
            width_set = false;
            precision_set = false;
        }

        /// Reconstructs format string
        std::string toFormat() const;

        std::string toString() const;
    };

    inline std::ostream &operator<<(std::ostream &out, const FormatOpts &o) {
        return out << o.toString();
    }

    class Result {
      private:
        std::string_view m_fmt;
        std::string_view::const_iterator m_pos; ///< position of next fmt character to be read
        ssize_t m_arg_count;
        int m_line;
        FormatOpts m_opts;
        bool m_success:1; ///< true if operation was successful, otherwise indicates error

      public:
        constexpr Result(std::string_view f, FormatOpts o, std::string_view::const_iterator pos, ssize_t acount, int line, bool ok) noexcept
        : m_fmt(f), m_pos(pos), m_arg_count(acount), m_line(line), m_opts(o), m_success(ok) {}

        /// true if operation was successful, otherwise indicates error
        constexpr bool success() const noexcept { return m_success; }

        /// Arguments processed
        constexpr ssize_t argumentCount() const noexcept { return m_arg_count; }

        /// format string_view
        constexpr const std::string_view& fmt() const noexcept { return m_fmt; }

        /// Last argument FormatOpts (error analysis)
        constexpr const FormatOpts& opts() const noexcept { return m_opts; }
        /// Position of next fmt character to be read (error analysis)
        constexpr std::string_view::const_iterator pos() const noexcept { return m_pos; }
        /// Index of next fmt character to be read (error analysis)
        constexpr size_t index() const noexcept { return m_pos-m_fmt.cbegin(); }
        /// error line of implementation source code or zero if success (error analysis)
        constexpr int errorLine() const noexcept { return m_line; }

        std::string toString() const noexcept;
    };

    inline std::ostream &operator<<(std::ostream &out, const Result &pc) {
        return out << pc.toString();
    }

    namespace impl {
        inline constexpr double_t max_append_float = (double_t)1e9;

        /// append w/ layout using opts.precision_set and opts.width_set and opts flags {left, zeropad}
        void append_rev(std::string &dest, const size_t dest_maxlen, std::string_view src, bool prec_cut, bool reverse, const FormatOpts &opts) noexcept;
        CXX_ALWAYS_INLINE
        void append_string(std::string &dest, const size_t dest_maxlen, std::string_view src, const FormatOpts &opts) noexcept {
            if (!opts.width_set && !opts.precision_set) {
                jau::append_string(dest, dest_maxlen, src);
            } else {
                append_rev(dest, dest_maxlen, src, true /*prec*/, false /*rev**/, opts);
            }
        }

        void append_integral64Generic(std::string &dest, const size_t dest_maxlen, uint64_t v, const bool negative, const FormatOpts &opts, const bool inject_dot=false) noexcept;
        void append_integral64Radix10(std::string &dest, const size_t dest_maxlen, uint64_t v, const bool negative, const FormatOpts &opts) noexcept;
        void append_integral64RadixXX(std::string &dest, const size_t dest_maxlen, uint64_t v, const bool negative, const FormatOpts &opts, const bool inject_dot=false) noexcept;
        // no width, nor precision, nor inject_dot
        void append_integral64Simple(std::string &dest, const size_t dest_maxlen, uint64_t v, const bool negative, const FormatOpts &opts) noexcept;
        CXX_ALWAYS_INLINE
        void append_integral64(std::string &dest, const size_t dest_maxlen, uint64_t v, const bool negative, const FormatOpts &opts) noexcept {
            if (!opts.width_set && !opts.precision_set) {
                impl::append_integral64Simple(dest, dest_maxlen, v, negative, opts);
            } else if (opts.radix == 10 ) {
                append_integral64Radix10(dest, dest_maxlen, v, negative, opts);
            } else {
                append_integral64RadixXX(dest, dest_maxlen, v, negative, opts);
            }
        }
        void append_integral32Generic(std::string &dest, const size_t dest_maxlen, uint32_t v, const bool negative, const FormatOpts &opts, const bool inject_dot=false) noexcept;
        void append_integral32Radix10(std::string &dest, const size_t dest_maxlen, uint32_t v, const bool negative, const FormatOpts &opts) noexcept;
        void append_integral32RadixXX(std::string &dest, const size_t dest_maxlen, uint32_t v, const bool negative, const FormatOpts &opts, const bool inject_dot=false) noexcept;
        // no width, nor precision, nor inject_dot
        void append_integral32Simple(std::string &dest, const size_t dest_maxlen, uint32_t v, const bool negative, const FormatOpts &opts) noexcept;
        CXX_ALWAYS_INLINE
        void append_integral32(std::string &dest, const size_t dest_maxlen, uint32_t v, const bool negative, const FormatOpts &opts) noexcept {
            if (!opts.width_set && !opts.precision_set) {
                impl::append_integral32Simple(dest, dest_maxlen, v, negative, opts);
            } else if (opts.radix == 10 ) {
                append_integral32Radix10(dest, dest_maxlen, v, negative, opts);
            } else {
                append_integral32RadixXX(dest, dest_maxlen, v, negative, opts);
            }
        }

        // check for NaN and special values
        bool is_float_validF64(std::string &dest, const size_t dest_maxlen, const double value, const FormatOpts &opts) noexcept;
        void append_floatF64(std::string &dest, const size_t dest_maxlen, const double value, const FormatOpts &opts) noexcept;
        void append_efloatF64(std::string &dest, const size_t dest_maxlen, const double ivalue, const FormatOpts &iopts) noexcept;
        void append_afloatF64(std::string &dest, const size_t dest_maxlen, const double ivalue, const size_t ivalue_size, const FormatOpts &iopts) noexcept;

        template <jau::req::signed_integral T>
        constexpr unsigned_integral_promotion64 unsigned_int64(const T x) noexcept
        {
            return jau::unsigned_value(x);
        }
        template<typename T>
        requires (!jau::req::signed_integral<T>)
        constexpr unsigned_integral_promotion64 unsigned_int64(const T& x) noexcept {
            return x;
        }

        template <jau::req::signed_integral T>
        constexpr unsigned_integral_promotion32 unsigned_int32(const T x) noexcept
        {
            return jau::unsigned_value(x);
        }
        template<typename T>
        requires (!jau::req::signed_integral<T>)
        constexpr unsigned_integral_promotion32 unsigned_int32(const T& x) noexcept {
            return x;
        }

        template<typename T>
        requires jau::req::signed_integral<T>
        constexpr bool is_positive(const T a) noexcept {
            return a >= 0;
        }

        template<typename T>
        requires std::floating_point<T>
        constexpr bool is_positive(const T a) noexcept {
            return a >= 0;
        }

        template<typename T>
        requires (!jau::req::signed_integral<T>) && (!std::floating_point<T>)
        constexpr bool is_positive(const T&) noexcept {
            return true;
        }

        /// Returns a simple `const char * const` if: `char *`, otherwise returns orig type
        template<typename T>
        using make_char_pointer_t = typename std::conditional_t<jau::req::char_pointer<T>, std::type_identity<const char * const>, std::type_identity<T>>::type;  // NOLINT

        /// Returns a simple `const void * const` if: pointer, otherwise returns orig type
        template<typename T>
        using make_void_pointer_t = typename std::conditional_t<jau::req::pointer<T>, std::type_identity<const void * const>, std::type_identity<T>>::type;  // NOLINT

        template<typename T>
        concept OutputType = requires(T t) {
            { t.error() }   -> std::same_as<bool>;
            { t.maxLen() }      -> std::same_as<size_t>;
            { t.get() }     -> std::same_as<std::string_view>;

            { t.appendFormatted(FormatOpts(), std::string_view()) } -> std::same_as<void>;
            { t.appendFormattedAPointer(FormatOpts(), (void*)nullptr) } -> std::same_as<void>;
            { t.appendFormattedInt32(FormatOpts(), unsigned_integral_promotion32(), true) } -> std::same_as<void>;
            { t.appendFormattedInt64(FormatOpts(), unsigned_integral_promotion32(), true) } -> std::same_as<void>;
            { t.appendFormattedFloat(FormatOpts(), double(), 0) } -> std::same_as<void>;
            { t.appendText((char)0) } -> std::same_as<void>;
            { t.appendText((const char*)nullptr, (const char*)nullptr) } -> std::same_as<void>;
            { t.appendError((size_t)0, 0, std::string_view()) } -> std::same_as<void>;
        };

        /// A null OutputType for `constexpr` and `consteval` formatting dropping all output
        class NullOutput {
          public:
            constexpr NullOutput() noexcept = default;

            constexpr bool error() const noexcept { return false; }
            constexpr size_t maxLen() const noexcept { return 0; }

            std::string_view get() const noexcept { return "(nil)"; }

            template<typename T>
            requires jau::req::stringifiable<T>
            constexpr void appendFormatted(const FormatOpts&, const T&) noexcept { }

            constexpr void appendFormattedAPointer(const FormatOpts&, void*) noexcept { }

            constexpr void appendFormattedInt32(const FormatOpts&, const unsigned_integral_promotion32, bool) noexcept { }
            constexpr void appendFormattedInt64(const FormatOpts&, const unsigned_integral_promotion64, bool) noexcept { }

            template<typename T>
            requires std::is_floating_point_v<T>
            constexpr void appendFormattedFloat(const FormatOpts&, const T&, nsize_t) noexcept {}

            constexpr void appendText(const char) noexcept { }
            constexpr void appendText(const char *, const char *) noexcept { }
            constexpr void appendError(size_t, int , const std::string_view) noexcept {}
        };

        /// A std::string OutputType for runtime formatting into a std::string
        class StringOutput {
          private:
            /** maximum resulting string length w/o EOS */
            size_t m_maxLen;
            std::string &m_s;
            bool m_error;

          public:
            /**
             * @param initCap initial string capacity w/o EOS for appended content or zero for none
             * @param maxLen maximum resulting string length w/o EOS
             * @param s destination string to append the formatted string
             */
            constexpr StringOutput(size_t initCap, size_t maxLen, std::string &s) noexcept // NOLINT(bugprone-exception-escape): rethrow handled
            : m_maxLen(maxLen), m_s(s), m_error(false) {
                if (maxLen <= s.length()) [[unlikely]] {
                    m_error = true; // full already, explicit -EOS
                } else if (initCap) {
                    const size_t newCap = jau::min(s.size() + initCap, maxLen)+1; // +EOS
                    if (newCap > s.capacity()) {
                        try {
                            s.reserve(newCap);
                        } catch (...) {
                            jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
                            m_error = true;
                        }
                    }
                }
            }

            constexpr bool error() const noexcept { return m_error; }

            constexpr size_t maxLen() const noexcept { return m_maxLen; }

            std::string_view get() const noexcept { return m_s; }

            // Note: `appendFormatted` is covering all `jau::req::stringifiable` cases

            template<typename T>
            requires jau::req::has_toString_any<T>
            void appendFormatted(const FormatOpts& opts, const T& v) noexcept {
                impl::append_string(m_s, m_maxLen, v.toString(), opts);
            }
            template<typename T>
            requires jau::req::has_to_string_any<T>
            void appendFormatted(const FormatOpts& opts, const T& v) noexcept {
                impl::append_string(m_s, m_maxLen, v.to_string(), opts);
            }
            template<typename T>
            requires jau::req::has_free_to_string_any<T>
            void appendFormatted(const FormatOpts& opts, const T& v) noexcept {
                impl::append_string(m_s, m_maxLen, to_string(v), opts);
            }
            template<typename T>
            requires jau::req::string_literal<T> || jau::req::string_class<T>
            void appendFormatted(const FormatOpts& opts, const T& v) noexcept {
                impl::append_string(m_s, m_maxLen, v, opts);
            }
            template<typename T>
            requires jau::req::char_pointer<T>
            void appendFormatted(const FormatOpts& opts, const T v) noexcept {
                if( nullptr != v ) {
                    impl::append_string(m_s, m_maxLen, std::string_view(v), opts);
                } else {
                    impl::append_string(m_s, m_maxLen, "(null)", opts);
                }
            }
            void appendFormattedAPointer(const FormatOpts& opts, void *v) noexcept {
                if( nullptr != v ) {
                    const uintptr_t v_le = jau::cpu_to_le(reinterpret_cast<uintptr_t>(v));
                    if constexpr (sizeof(uintptr_t) > sizeof(uint32_t)) {
                        impl::append_integral64(m_s, m_maxLen, v_le, false, opts);
                    } else {
                        impl::append_integral32(m_s, m_maxLen, v_le, false, opts);
                    }
                } else {
                    impl::append_string(m_s, m_maxLen, "(nil)", opts);
                }
            }
            CXX_ALWAYS_INLINE
            constexpr void appendFormattedInt32(const FormatOpts &opts, const unsigned_integral_promotion32 v, bool negative) noexcept {
                impl::append_integral32(m_s, m_maxLen, v, negative, opts);
            }
            CXX_ALWAYS_INLINE
            constexpr void appendFormattedInt64(const FormatOpts &opts, const unsigned_integral_promotion64 v, bool negative) noexcept {
                impl::append_integral64(m_s, m_maxLen, v, negative, opts);
            }

            template<typename T>
            requires std::is_floating_point_v<T>
            void appendFormattedFloat(const FormatOpts& opts, const T& v, nsize_t floatSize) noexcept {
                if( opts.conversion == cspec_t::floating_point ) {
                    impl::append_floatF64(m_s, m_maxLen, v, opts);
                } else if( opts.conversion == cspec_t::hex_float ) {
                    impl::append_afloatF64(m_s, m_maxLen, v, floatSize, opts);
                } else {
                    // cspec_t::exp_float, cspec_t::alt_float
                    impl::append_efloatF64(m_s, m_maxLen, v, opts);
                }
            }
            constexpr void appendText(const char c) noexcept {
                if (m_maxLen > m_s.size()) {
                    try {
                        m_s.append(1, c);
                    } catch (...) {
                        jau::fput_exception(stderr, std::current_exception(), E_FILE_LINE);
                    }
                }
            }
            CXX_ALWAYS_INLINE
            constexpr void appendText(const char *vbegin, const char *vend) noexcept {
                jau::append_string(m_s, m_maxLen, vbegin, vend);
            }
            void appendError(size_t argIdx, int line, const std::string_view tag) noexcept;
        };

        template<OutputType Output>
        class Parser;  // fwd

        class no_type_t {};

        template<OutputType Output>
        class FResult {
          public:
            std::string_view fmt;
            std::string_view::const_iterator pos;  ///< position of next fmt character to be read
            std::string_view::const_iterator end;  ///< position of end
            ssize_t arg_count;
            int line;
            FormatOpts opts;
            pstate_t state;

          private:
            Output m_out;
            unsigned int m_argtype_size;
            cspec_t m_arg_aconvert; //< auto conversion type of parseOne Type
            bool m_argtype_signed:1;
            bool m_argval_negative:1;

          public:
            constexpr FResult(Output &&p, std::string_view fmt_) noexcept
            : fmt(fmt_), pos(fmt_.cbegin()), end(fmt_.cend()), arg_count(0), line(0), opts(),
              state(pstate_t::outside),
              m_out(std::move(p)),
              m_argtype_size(0),
              m_arg_aconvert(cspec_t::none),
              m_argtype_signed(false),
              m_argval_negative(false)
            {
                if(m_out.error()) {
                    setError(__LINE__); // maxLen reached or string-reserve failure (out of memory)
                }
            }

            constexpr FResult(const FResult &pre) noexcept = default;
            constexpr FResult &operator=(const FResult &x) noexcept = default;

            constexpr operator Result() const noexcept {
                return Result(fmt, opts, pos, arg_count, line, pstate_t::outside == state);
            }

            CXX_ALWAYS_INLINE
            constexpr size_t index() const noexcept { return pos - fmt.cbegin(); }

            CXX_ALWAYS_INLINE
            constexpr bool hasNext() const noexcept {
                return !error() && pos < end;
            }

            CXX_ALWAYS_INLINE
            constexpr ssize_t argCount() const noexcept { return arg_count; }
            CXX_ALWAYS_INLINE
            constexpr bool error() const noexcept { return pstate_t::error == state; }

            std::string toString() const {
                const char c = pos < end ? *pos : '@';
                std::string s = "args ";
                s.append(std::to_string(arg_count))
                .append(", state ")
                .append(to_string(state))
                .append(", line ")
                .append(std::to_string(line))
                .append(", idx ")
                .append(std::to_string(index()))
                .append(", char `")
                .append(std::string(1, c))
                .append("`, last[")
                .append(opts.toString())
                .append("`, type[aconv ")
                .append(jau::to_string(m_arg_aconvert))
                .append(", signed ")
                .append(jau::to_string(m_argtype_signed))
                .append(", size ")
                .append(std::to_string(m_argtype_size))
                .append("], negative ")
                .append(jau::to_string(m_argval_negative))
                .append("], fmt `")
                .append(fmt)
                .append("`, out `")
                .append(m_out.get())
                .append("`");
                return s;
            }

          private:
            friend class impl::Parser<Output>;

            CXX_ALWAYS_INLINE
            constexpr void reset() noexcept {
                opts.reset();
            }

            template <typename T>
            requires (!std::is_same_v<no_type_t, T>)
            CXX_NO_INLINE
            constexpr void set_arg(const T &val) noexcept {
                m_argtype_size = sizeof(T); // NOLINT(bugprone-sizeof-expression)
                m_arg_aconvert = to_cspec<T>();
                m_argtype_signed = std::is_signed_v<T>;
                m_argval_negative = !is_positive(val);
            }

            template <typename T>
            requires std::is_same_v<no_type_t, T>
            CXX_NO_INLINE
            constexpr void set_arg(const T &) noexcept {
                m_argtype_size = 0; // NOLINT(bugprone-sizeof-expression)
                m_arg_aconvert = cspec_t::none;
                m_argtype_signed = false;
                m_argval_negative = false;
            }

            CXX_ALWAYS_INLINE
            constexpr bool nextSymbol(char &c) noexcept {
                if (pos < end) [[likely]] {
                    c = *pos++;
                    return true;
                } else {
                    return false;
                }
            }

            CXX_NO_INLINE
            constexpr bool toConversion() noexcept {
                if (pstate_t::outside != state) {
                    return true;  // inside conversion specifier
                } else if (*pos == '%') [[likely]] {
                    state = pstate_t::start;  // just at start of conversion specifier
                    ++pos;
                    reset();
                    return true;
                } else if (pos < end) {
                    // seek next conversion specifier
                    std::string_view::const_iterator q=pos+1;  ///< position of next fmt character to be read
                    while(q < end) {
                        if (*q == '%') {
                            // new conversion specifier found
                            appendText(&*pos, &*q);
                            state = pstate_t::start;
                            pos = q + 1;
                            reset();
                            return true;
                        }
                        ++q;
                    }
                    // no conversion specifier found, end of format
                    appendText(&*pos, &*end);
                    pos = end;
                    return false;
                } else {
                    // end of format
                    return false;
                }
            }

#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_FMT
            constexpr void setLastSpec(size_t endpos) noexcept {
                if (endpos > pos_lstart) {
                    opts.fmt = fmt.substr(pos_lstart, endpos - pos_lstart);
                }
            }
#endif

            CXX_NO_INLINE
            constexpr void setError(int l) noexcept {
                line = l;
                state = pstate_t::error;
                if (0 == arg_count) {
                    arg_count = std::numeric_limits<ssize_t>::min();
                } else if (0 < arg_count) {
                    arg_count *= -1;
                }
            }

            template<typename T>
                requires jau::req::stringifiable<T>
            constexpr void appendFormatted(const T &v) noexcept {
                m_out.appendFormatted(opts, v);
            }

            CXX_ALWAYS_INLINE
            constexpr void appendFormattedAPointer(void *v) noexcept {
                m_out.appendFormattedAPointer(opts, v);
            }

            CXX_ALWAYS_INLINE
            constexpr void appendFormattedInt64(const unsigned_integral_promotion64 v) noexcept {
                m_out.appendFormattedInt64(opts, v, m_argval_negative);
            }
            CXX_ALWAYS_INLINE
            constexpr void appendFormattedInt32(const unsigned_integral_promotion32 v) noexcept {
                m_out.appendFormattedInt32(opts, v, m_argval_negative);
            }

            template<typename T>
            requires jau::req::boolean<T>
            constexpr void appendFormatted(const T &v) noexcept {
                m_out.appendFormatted(opts, v ? "true" : "false");
            }

            template<typename T>
                requires std::floating_point<T>
            constexpr void appendFormatted(const T &v) noexcept {
                m_out.appendFormattedFloat(opts, v, m_argtype_size);
            }

            constexpr void appendText(const char c) noexcept {
                m_out.appendText(c);
            }
            constexpr void appendText(const char *vbegin, const char *vend) noexcept {
                m_out.appendText(vbegin, vend);
            }

            CXX_NO_INLINE
            constexpr void appendError(const std::string_view tag) noexcept {
                const ssize_t c = arg_count == std::numeric_limits<ssize_t>::min() ? 0 : arg_count;
                m_out.appendError(jau::abs(c), line, tag);
            }
        };

        // A NullOutput formatting result, capable of `constexpr` and `consteval`
        typedef FResult<NullOutput> CheckResult;

        /// A StringOutput formatting result for runtime formatting into a std::string
        typedef FResult<StringOutput> StringResult;

        template<OutputType Output>
        class Parser {
          public:
            typedef FResult<Output> Result;
            constexpr Parser() noexcept = delete;

            // Note: parseOne using StringResult is not consteval nor noexcept (string ops)
            // Note: checkOne using CheckResult is consteval and noexcept (zero string ops)

            //
            // Parse (runtime)
            //

            template <typename T>
            requires jau::req::any_boolean<T>
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept{
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(value_of(val));
                parseOneImpl<bool>(pc, value_of(val)); // pass-through
            }

            template <typename T>
            requires jau::req::plain_character<T>
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                using namespace jau::req;
                const signed char sc = static_cast<signed char>( val );
                pc.template set_arg<signed char>(sc); // Unified `signed char` for same `char` formatting across platforms
                pc.m_arg_aconvert = cspec_t::character;
                parseOneImpl<unsigned_integral_promotion32>(pc, unsigned_int32(sc));
            }

            template <typename T>
            requires jau::req::any_integer<T> && (!jau::req::plain_character<T>) &&
                     (sizeof(jau::req::type_of<T>) <= sizeof(unsigned_integral_promotion32))
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(value_of(val));
                parseOneImpl<unsigned_integral_promotion32>(pc, unsigned_int32(value_of(val)));
            }

            template <typename T>
            requires jau::req::any_integer<T> && (!jau::req::plain_character<T>) &&
                     (sizeof(jau::req::type_of<T>) > sizeof(unsigned_integral_promotion32))
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(value_of(val));
                parseOneImpl<unsigned_integral_promotion64>(pc, unsigned_int64(value_of(val)));
            }

            template <typename T>
            requires jau::req::any_floating_point<T>
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(value_of(val));
                parseOneImpl<floating_point_promotion>(pc, floating_point_promotion(value_of(val)));
            }

            template <typename T>
            requires jau::req::pointer<T> && (!jau::req::char_pointer<T>)
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<const void * const>(nullptr);
                parseOneImpl<const void * const>(pc, (const void * const)val); // pass-through
            }

            template <typename T>
            requires jau::req::char_pointer<T> // also allows passing `%s` and `%p`
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                using U = make_char_pointer_t<T>; // aliasing to 'const char * const'
                pc.template set_arg<U>(val);
                parseOneImpl<const char * const>(pc, U(val)); // pass-through
            }

            template <jau::req::string_literal T>
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, std::string_view(val)); // pass as string_view
            }
            template <typename T>
            requires jau::req::string_type<T> || jau::req::string_view_type<T>
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, val); // pass as string_view
            }
            template <typename T>
            requires jau::req::has_toString_any<T> && (!jau::req::string_alike<T>) && (!jau::req::any_enum<T>)
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, val.toString());
            }
            template <typename T>
            requires jau::req::has_to_string_any<T> && (!jau::req::string_alike<T>) && (!jau::req::any_enum<T>)
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, val.to_string());
            }
            template <typename T>
            requires jau::req::has_free_to_stringview<T>
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, to_stringview(val));
            }
            template <typename T>
            requires jau::req::has_free_to_string_any<T> && (!
                     (jau::req::has_free_to_stringview<T> || jau::req::has_toString_any<T> || jau::req::string_alike<T> ||
                      jau::req::any_boolean<T> || jau::req::any_integral<T> || jau::req::any_floating_point<T> || jau::req::pointer<T>))
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, to_string(val));
            }

            template <typename T>
            requires jau::req::any_enum<T> && (!jau::req::has_free_to_string_any<T>) &&
                     (sizeof(std::underlying_type_t<jau::req::type_of<T>>) <= sizeof(unsigned_integral_promotion32))
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                using WT2 = std::underlying_type_t<WT>;
                pc.template set_arg<WT2>(jau::enums::number(value_of(val)));
                parseOneImpl<unsigned_integral_promotion32>(pc, unsigned_int32(jau::enums::number(value_of(val))));
            }
            template <typename T>
            requires jau::req::any_enum<T> && (!jau::req::has_free_to_string_any<T>) &&
                     (sizeof(std::underlying_type_t<jau::req::type_of<T>>) > sizeof(unsigned_integral_promotion32))
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                using WT2 = std::underlying_type_t<WT>;
                pc.template set_arg<WT2>(jau::enums::number(value_of(val)));
                parseOneImpl<unsigned_integral_promotion64>(pc, unsigned_int64(jau::enums::number(value_of(val))));
            }

            template <typename T>
            requires std::is_same_v<no_type_t, T>
            CXX_NO_INLINE
            static constexpr void parseOne(Result &pc, const T &val) noexcept {
                pc.template set_arg<T>(val);
                parseOneImpl<no_type_t>(pc, val); // pass-through
            }

            //
            // Check (compile time only)
            //

            template <typename T>
            requires jau::req::any_boolean<T>
            static consteval void checkOne(CheckResult &pc) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(WT());
                parseOneImpl<bool>(pc, WT()); // pass-through
            }

            template <typename T>
            requires jau::req::any_integer<T> && (sizeof(jau::req::type_of<T>) <= sizeof(unsigned_integral_promotion32))
            static consteval void checkOne(CheckResult &pc) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(WT());
                parseOneImpl<unsigned_integral_promotion32>(pc, unsigned_integral_promotion32());
            }

            template <typename T>
            requires jau::req::any_integer<T> && (sizeof(jau::req::type_of<T>) > sizeof(unsigned_integral_promotion32))
            static consteval void checkOne(CheckResult &pc) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(WT());
                parseOneImpl<unsigned_integral_promotion64>(pc, unsigned_integral_promotion64());
            }

            template <typename T>
            requires jau::req::any_floating_point<T>
            static consteval void checkOne(CheckResult &pc) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                pc.template set_arg<WT>(WT());
                parseOneImpl<double>(pc, double()); // double
            }

            template <typename T>
            requires jau::req::pointer<T> && (!jau::req::char_pointer<T>)
            static consteval void checkOne(CheckResult &pc) noexcept {
                using U = make_void_pointer_t<T>; // aliasing to 'const void * const'
                pc.template set_arg<const void * const>(nullptr);
                parseOneImpl<const void * const>(pc, U()); // pass-through
            }

            template <typename T>
            requires jau::req::char_pointer<T> // also allows passing `char*` for `%p`
            static consteval void checkOne(CheckResult &pc) noexcept {
                using U = make_char_pointer_t<T>; // aliasing to 'const char * const'
                pc.template set_arg<U>(nullptr);
                parseOneImpl<const char * const>(pc, U()); // pass-through
            }

            template <typename T>
            requires jau::req::string_literal<T> || jau::req::string_class<T> || jau::req::string_view_type<T>
            static consteval void checkOne(CheckResult &pc) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, std::string_view()); // pass as string_view
            }

            template <typename T>
            requires jau::req::has_toString_any<T> && (!jau::req::string_alike<T>) && (!jau::req::any_enum<T>)
            static consteval void checkOne(CheckResult &pc) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, std::string_view()); // pass as string_view
            }
            template <typename T>
            requires jau::req::has_to_string_any<T> && (!jau::req::string_alike<T>) && (!jau::req::any_enum<T>)
            static consteval void checkOne(CheckResult &pc) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, std::string_view()); // pass as string_view
            }
            template <typename T>
            requires jau::req::has_free_to_string_any<T> && (!
                     (jau::req::has_toString_any<T> || jau::req::string_alike<T> || jau::req::any_boolean<T> ||
                      jau::req::any_integral<T> || jau::req::any_floating_point<T> || jau::req::pointer<T>))
            static consteval void checkOne(CheckResult &pc) noexcept {
                pc.template set_arg<std::string_view>("");
                parseOneImpl<std::string_view>(pc, std::string_view()); // pass as string_view
            }

            template <typename T>
            requires jau::req::any_enum<T> && (!jau::req::has_free_to_string_any<T>)
            static consteval void checkOne(CheckResult &pc) noexcept {
                using namespace jau::req;
                using WT = type_of<T>;
                using WT2 = std::underlying_type_t<WT>;
                pc.template set_arg<WT2>(WT2());
                parseOneImpl<unsigned_integral_promotion64>(pc, unsigned_integral_promotion64());
            }

            template <typename T>
            requires std::is_same_v<no_type_t, T>
            static consteval void checkOne(CheckResult &pc) noexcept {
                pc.template set_arg<T>(T());
                parseOneImpl<no_type_t>(pc, no_type_t()); // pass-through
            }

          private:

            /**
             * Parse the given argument against the current conversion specifier of the format string.
             *
             * Multiple rounds of parsing calls might be required, each passing the next argument or null.
             *
             * Parsing is completed when method returns false, either signaling an error() or completion.
             *
             * Caller only checks error status in the end, since all arguments will be processed due to folding parameter pack
             *
             * Hidden in private to only access via public constrained template buddies!
             *
             * @tparam T The type of the given argument
             * @return true if no error _and_ not complete, i.e. further calls with subsequent parameter required. Otherwise parsing ended due to error or completeness.
             */
            template <typename T>
            requires std::is_same_v<bool, T>
                  || std::is_same_v<unsigned_integral_promotion64, T>
                  || std::is_same_v<unsigned_integral_promotion32, T>
                  || std::is_same_v<double, T>
                  || std::is_same_v<const void * const, T>
                  || std::is_same_v<const char * const, T>
                  || std::is_same_v<std::string_view, T>
                  || std::is_same_v<no_type_t, T>
            CXX_NO_INLINE
            static constexpr void parseOneImpl(Result &pc, const T &val) noexcept {
                if( !pc.hasNext() ) [[unlikely]] {
                    return;  // done or error
                }

                bool loop_next;
                char c;
                do {
                    if( !pc.toConversion() ) {
                        return;  // done
                    }
                    // pstate_t::outside != _state

                    /* skip '%' or previous `*` */
                    if( !pc.nextSymbol(c) ) [[unlikely]] {
                        pc.setError(__LINE__);
                        return;  // error
                    }

                    if( pstate_t::start == pc.state ) [[likely]] {
                        pc.state = pstate_t::field_width;

                        while (pc.opts.addFlag(c)) {
                            if (!pc.nextSymbol(c)) [[unlikely]] {
                                pc.setError(__LINE__); // missing flag followup
                                return; // error
                            }
                        }

                        /* parse field width */
                        if( c != '*' ) [[likely]] {
                            if( !parseFmtWidthPrecision(true, pc, c) ) [[unlikely]] {
                                return;
                            }
                        } else {
                            // error or continue with next argument for same conversion -> field_width
                            parseArgWidthPrecision<T>(true, pc, val);
                            return;
                        }
                    }

                    if( pstate_t::field_width == pc.state ) [[likely]] {
                        /* parse precision */
                        pc.state = pstate_t::precision;
                        if( c == '.' ) {
                            if( !pc.nextSymbol(c) ) [[unlikely]] {
                                pc.setError(__LINE__); // missing number + spec
                                pc.appendError("Prec");
                                return; // error
                            }
                            if( c != '*' ) [[likely]] {
                                if( !parseFmtWidthPrecision(false, pc, c) ) [[unlikely]] {
                                    return;
                                }
                            } else {
                                // error or continue with next argument for same conversion -> field_width
                                parseArgWidthPrecision<T>(false, pc, val);
                                return;
                            }
                        }
                    }

                    if( !parseLengthMods(pc, c) ) [[unlikely]] {
                        pc.appendError("Len");
                        return;  // error
                    }
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_FMT
                    pc.setLastSpec(pc.pos);
#endif

                    if( c != '%' ) [[likely]] {
                        loop_next = false;
                        if (c == auto_conversion_spec) {
                            c = to_fmt_spec(pc.m_arg_aconvert);
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_LEN
                            pc.opts.length_mod = plength_t::any;
#endif
                        }
                        if( !pc.opts.setConversion(c) ) [[unlikely]] {
                            pc.setError(__LINE__);
                            pc.appendError("CnvSpec");
                            return; // error
                        }
                        if( !parseFmtSpec<T>(pc, val) ) [[unlikely]] {
                            pc.appendError("CnvArg");
                            return;  // error
                        }
                    } else {
                        loop_next = true;
                        pc.appendText('%');
                    }

                    // next conversion specifier
                    pc.state = pstate_t::outside;

                } while (loop_next);

                // return pc.hasNext(); // true: no-error and not-complete
            }

            /// Parse argument field width or precision, returns false on error. Otherwise next argument is required.
            template <typename T>
            requires (!std::is_same_v<unsigned_integral_promotion32, T>)
            CXX_ALWAYS_INLINE
            static constexpr void parseArgWidthPrecision(bool, Result &pc, const T &) noexcept {
                pc.setError(__LINE__);
            }

            /// Parse argument field width or precision, returns false on error. Otherwise next argument is required.
            template <typename T>
            requires std::is_same_v<unsigned_integral_promotion32, T>
            CXX_ALWAYS_INLINE
            static constexpr void parseArgWidthPrecision(bool is_width, Result &pc, const T &val) noexcept {
                ++pc.arg_count;
                if ( pc.m_argtype_size > sizeof(int) ) { // NOLINT(bugprone-sizeof-expression)
                    pc.setError(__LINE__);
                    return;  // error
                }
                if( pc.m_argval_negative ) {
                    if( is_width ) {
                        pc.opts.flags |= flags_t::left; // reverse padding
                        pc.opts.setWidth((uint32_t)val);
                    } else {
                        pc.opts.setPrecision(0);
                    }
                } else {
                    if( is_width ) {
                        pc.opts.setWidth((uint32_t)val);
                    } else {
                        pc.opts.setPrecision((uint32_t)val);
                    }
                }
                // next argument is required
            }

            CXX_ALWAYS_INLINE
            static constexpr bool is_digit(const char c) noexcept {
                return '0' <= c && c <= '9';
            }
            CXX_ALWAYS_INLINE
            static constexpr int32_t digit(const uint8_t c) noexcept {
                if ('0' <= c && c <= '9') {
                    return c - '0';
                }
                return -1;
            }
            static constexpr int32_t fromIntString(std::string_view str) noexcept {
                using namespace jau::int_literals;

                // no tailing garbage: `str` is trimmed
                std::string_view::const_iterator iter = str.cend();
                std::string_view::const_iterator begin = str.cbegin(); // begin of digits

                // no leading whitespace: `str` is trimmed
                // no sign
                // no prefix for radix 10
                if (begin == iter || !is_digit(*begin)) {
                    return -1; // no number (empty or no digit)
                }

                int32_t multiplier = 1;
                int32_t result = 0;
                while( iter > begin && result >= 0) {
                    const int32_t d = digit(*(--iter));
                    if ( 0 > d ) {
                        return -1; // not a number
                    }
                    result += d * multiplier; // result < 0: overflow
                    multiplier *= 10;
                }
                return result;
            }

            /// Parse format field width or precision, returns true if field is consumed or parsing can continue
            /// or false on definite error
            CXX_NO_INLINE
            static constexpr bool parseFmtWidthPrecision(bool is_width, Result &pc, char &c) noexcept {
                const std::string_view::const_iterator p_begin = pc.pos-1; // move back to 'c' position (-1)
                std::string_view::const_iterator p_i = p_begin;
                const std::string_view::const_iterator p_end = pc.end;
                while( is_digit(c) ) {
                    ++p_i;
                    if (p_i == p_end) {
                        pc.pos = p_i;
                        pc.setError(__LINE__);  // no digit nor spec
                        return false;
                    }
                    c = *p_i;
                }
                pc.pos = p_i+1; // next-char to be read, c contains current char (non-digit)
                if( p_i == p_begin ) {
                    if (!is_width) {
                        // no explicit precision -> zero precision
                        pc.opts.setPrecision(0);
                    }
                    return true; // no digits, may continue
                }
                const int32_t num = fromIntString(std::string_view(&*p_begin, p_i - p_begin));
                if( num < 0 ) {
                    // number syntax or overflow
                    pc.setError(__LINE__);
                    return false;
                }
                if( is_width ) {
                    pc.opts.setWidth(num);
                } else {
                    pc.opts.setPrecision(num);
                }
                return true;  // continue with current argument
            }

#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_LEN
            /* parse length modifier, returns true if parsing can continue or false on error. */
            CXX_ALWAYS_INLINE
            static constexpr bool parseLengthMods(Result &pc, char &c) noexcept {
                switch(c) {
                    case 'h':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        if( 'h' == c ) [[unlikely]] {
                            if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                            pc.opts.length_mod = plength_t::hh;
                        } else {
                            pc.opts.length_mod = plength_t::h;
                        }
                        break;

                    case 'l':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        if( 'l' == c ) {
                            if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                            pc.opts.length_mod = plength_t::ll;
                        } else {
                            pc.opts.length_mod = plength_t::l;
                        }
                        break;
                    case 'q':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        pc.opts.length_mod = plength_t::ll;
                        break;
                    case 'L':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        pc.opts.length_mod = plength_t::L;
                        break;
                    case 'j':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        pc.opts.length_mod = plength_t::j;
                        break;
                    case 'z':
                        [[fallthrough]];
                    case 'Z':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        pc.opts.length_mod = plength_t::z;
                        break;
                    case 't':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        pc.opts.length_mod = plength_t::t;
                        break;
                    default:
                        pc.opts.length_mod = plength_t::none;
                        break;

                }
                return true;
            }
#else
            /* parse length modifier, returns true if parsing can continue or false on error. */
            CXX_ALWAYS_INLINE
            static constexpr bool parseLengthMods(Result &pc, char &c) noexcept {
                const char pre = c;
                switch(pre) {
                    case 'h':
                        [[fallthrough]];
                    case 'l':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        if( pre == c && !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        break;
                    case 'q':
                        [[fallthrough]];
                    case 'L':
                        [[fallthrough]];
                    case 'j':
                        [[fallthrough]];
                    case 'z':
                        [[fallthrough]];
                    case 'Z':
                        [[fallthrough]];
                    case 't':
                        if( !pc.nextSymbol(c) ) [[unlikely]] { return false; }
                        break;
                    default:
                        break;

                }
                return true;
            }
#endif

            template <typename T>
            requires std::is_same_v<no_type_t, T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseFmtSpec(Result &pc, const T &) noexcept {
                pc.setError(__LINE__);
                return false;
            }

            template <typename T>
            requires (!std::is_same_v<no_type_t, T>)
            CXX_ALWAYS_INLINE
            static constexpr bool parseFmtSpec(Result &pc, const T &val) noexcept {
                switch( pc.opts.conversion ) {
                    case cspec_t::character:
                        return parseCharFmtSpec<T>(pc, val);
                    case cspec_t::string:
                        return parseStringFmtSpec<T>(pc, val);
                    case cspec_t::pointer:
                        return parseAPointerFmtSpec<T>(pc, val);
                    case cspec_t::signed_int:
                        return parseSignedFmtSpec<T>(pc, val);
                    case cspec_t::unsigned_int:
                        return parseUnsignedFmtSpec<T>(pc, val);
                    case cspec_t::floating_point:
                    case cspec_t::exp_float:
                    case cspec_t::hex_float:
                    case cspec_t::alt_float:
                        return parseFloatFmtSpec<T>(pc, val);
                    default:
                        pc.setError(__LINE__);
                        return false;
                }  // switch( fmt_literal )
            }

            template <typename T>
            requires (!std::is_same_v<unsigned_integral_promotion32, T>)
            CXX_ALWAYS_INLINE
            static constexpr bool parseCharFmtSpec(Result &pc, const T &) noexcept {
                ++pc.arg_count;
                pc.setError(__LINE__);
                return false;
            }

            template <typename T>
            requires std::is_same_v<unsigned_integral_promotion32, T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseCharFmtSpec(Result &pc, const T &val0) noexcept {
                ++pc.arg_count;

                const signed_integral_promotion32 val = signed_integral_promotion32(val0);
                const signed_integral_promotion32 sign = pc.m_argval_negative ? -1 : 1;

                char buf[] = { (char)(val*sign), 0 };
                pc.appendFormatted(std::string_view(buf, 1));  // FIXME: Support UTF16? UTF8 default
                return true;
            }

            template <typename T>
            requires (!(jau::req::stringifiable<T> || jau::req::boolean<T>))
            CXX_ALWAYS_INLINE
            static constexpr bool parseStringFmtSpec(Result &pc, const T &) noexcept {
                ++pc.arg_count;
                pc.setError(__LINE__);
                return false;
            }
            template <typename T>
            requires jau::req::stringifiable<T> || jau::req::boolean<T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseStringFmtSpec(Result &pc, const T &val) noexcept {
                ++pc.arg_count;
                pc.appendFormatted(val);
                return true;
            }

            template <typename T>
            requires (!jau::req::pointer<T>) // <const void* const> or <const char* const>
            CXX_ALWAYS_INLINE
            static constexpr bool parseAPointerFmtSpec(Result &pc, const T &) noexcept {
                ++pc.arg_count;
                pc.setError(__LINE__);
                return false;
            }
            template <typename T>
            requires jau::req::pointer<T> // <const void* const> or <const char* const>
            CXX_ALWAYS_INLINE
            static constexpr bool parseAPointerFmtSpec(Result &pc, const T &val) {
#ifdef JAU_CFMT_TRACK_FORMAT_OPTS_LEN
                pc.opts.length_mod = plength_t::none;
#endif
                ++pc.arg_count;
                pc.appendFormattedAPointer((void *)const_cast<std::remove_const_t<T>>(val)); // force pointer type
                return true;
            }

            template <typename T>
            requires (!(std::is_same_v<unsigned_integral_promotion64, T> || std::is_same_v<unsigned_integral_promotion32, T> || jau::req::any_boolean<T>))
            CXX_ALWAYS_INLINE
            static constexpr bool parseSignedFmtSpec(Result &pc, const T &) noexcept {
                ++pc.arg_count;
                pc.setError(__LINE__);
                return false;
            }
            template <typename T>
            requires std::is_same_v<unsigned_integral_promotion64, T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseSignedFmtSpec(Result &pc, const T &val) noexcept {
                ++pc.arg_count;

                if (jau::is_zero(val)) {
                    pc.opts.flags &= ~flags_t::hash;  // no hash for 0 values
                }

                // Only accepting unsigned -> signed, if sizeof(unsigned) < sizeof(signed_integral_promotion)
                const unsigned int signed_argtype_size = pc.m_argtype_signed ? pc.m_argtype_size : pc.m_argtype_size + 1;
                if ( signed_argtype_size > sizeof(signed_integral_promotion64) ) { // NOLINT(bugprone-sizeof-expression)
                    pc.setError(__LINE__);
                    return false;
                }

                pc.appendFormattedInt64(val);
                return true;
            }
            template <typename T>
            requires std::is_same_v<unsigned_integral_promotion32, T> || jau::req::any_boolean<T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseSignedFmtSpec(Result &pc, const T &val) noexcept {
                ++pc.arg_count;

                if (jau::is_zero(val)) {
                    pc.opts.flags &= ~flags_t::hash;  // no hash for 0 values
                }

                // Only accepting unsigned -> signed, if sizeof(unsigned) < sizeof(signed_integral_promotion)
                const unsigned int signed_argtype_size = pc.m_argtype_signed ? pc.m_argtype_size : pc.m_argtype_size + 1;
                if ( signed_argtype_size > sizeof(signed_integral_promotion64) ) { // NOLINT(bugprone-sizeof-expression)
                    pc.setError(__LINE__);
                    return false;
                }

                if constexpr (jau::req::boolean<T>) {
                    pc.appendFormattedInt32((unsigned_integral_promotion32)val);
                } else {
                    pc.appendFormattedInt32(val);
                }
                return true;
            }

            template <typename T>
            requires (!(std::is_same_v<unsigned_integral_promotion64, T> || std::is_same_v<unsigned_integral_promotion32, T> || jau::req::any_boolean<T>))
            CXX_ALWAYS_INLINE
            static constexpr bool parseUnsignedFmtSpec(Result &pc, const T &) noexcept {
                ++pc.arg_count;
                pc.setError(__LINE__);
                return false;
            }
            template <typename T>
            requires std::is_same_v<unsigned_integral_promotion64, T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseUnsignedFmtSpec(Result &pc, const T &val) noexcept {
                ++pc.arg_count;

                // Accepting signed, but not negative
                if( pc.m_argval_negative ) {
                    pc.setError(__LINE__);
                    return false;
                }

                if (jau::is_zero(val)) {
                    pc.opts.flags &= ~flags_t::hash;  // no hash for 0 values
                }

                pc.appendFormattedInt64(val);
                return true;
            }
            template <typename T>
            requires std::is_same_v<unsigned_integral_promotion32, T> || jau::req::any_boolean<T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseUnsignedFmtSpec(Result &pc, const T &val) noexcept {
                ++pc.arg_count;

                // Accepting signed, but not negative
                if( pc.m_argval_negative ) {
                    pc.setError(__LINE__);
                    return false;
                }

                if (jau::is_zero(val)) {
                    pc.opts.flags &= ~flags_t::hash;  // no hash for 0 values
                }

                if constexpr (jau::req::boolean<T>) {
                    pc.appendFormattedInt32((unsigned int)val);
                } else {
                    pc.appendFormattedInt32(val);
                }
                return true;
            }

            template <typename T>
            requires (!std::is_same_v<floating_point_promotion, T>)
            CXX_ALWAYS_INLINE
            static constexpr bool parseFloatFmtSpec(Result &pc, const T &) noexcept {
                ++pc.arg_count;
                pc.setError(__LINE__);
                return false;
            }
            template <typename T>
            requires std::is_same_v<floating_point_promotion, T>
            CXX_ALWAYS_INLINE
            static constexpr bool parseFloatFmtSpec(Result &pc, const T &val) noexcept {
                ++pc.arg_count;
                pc.appendFormatted(val);
                return true;
            }
        };

        typedef Parser<NullOutput> CheckParser;
        typedef Parser<StringOutput> FormatParser;
    }  // namespace impl

    //
    // Public format functions
    //

    /**
     * Strict format with type validation of arguments against the format string.
     *
     * Resulting string uses an initial capacity of `strLenHint` and
     * variable number of arguments following the `fmt` argument.
     *
     * Resulting string is truncated to `min(maxLen, formatLen)`,
     * with `formatLen` being the given formatted string length of output w/o limitation
     * and its capacity is left unchanged.
     *
     * Use `std::string::shrink_to_fit()` on the returned string,
     * if you desire efficiency for longer lifecycles (assuming `maxLen` hasn't been reached)
     * or pass zero for `strLenHint`.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack for the given arguments `args`
     * @param strLenHint initial string capacity w/o EOS or zero for none
     * @param maxLen maximum resulting string length w/o EOS
     * @param fmt the snprintf compliant format string
     * @param args arguments matching the format string
     */
    template <typename... Targs>
    std::string format_hn(const size_t strLenHint, size_t maxLen, std::string_view fmt, const Targs &...args) noexcept {
        std::string s;
        maxLen = jau::min(maxLen, s.max_size()-1);
        impl::StringResult ctx(impl::StringOutput(strLenHint, maxLen, s), fmt);

        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::FormatParser::parseOne<Targs>(ctx, args), ...);
        }
        impl::FormatParser::parseOne<impl::no_type_t>(ctx, impl::no_type_t());
        return s;
    }

    /**
     * Strict format with type validation of arguments against the format string.
     *
     * Resulting string uses an initial capacity of jau::cfmt::default_string_capacity and
     * variable number of arguments following the `fmt` argument.
     *
     * Resulting string is truncated to `min(maxLen, formatLen)`,
     * with `formatLen` being the given formatted string length of output w/o limitation.
     *
     * Use `std::string::shrink_to_fit()` on the returned string,
     * if you desire efficiency for longer lifecycles.
     *
     * See @ref jau_cfmt_header for details
     *
     * @param maxLen maximum resulting string length w/o EOS
     * @param fmt the snprintf compliant format string
     * @param args arguments matching the format string
     * @see jau::cfmt::append to append a formatted string
     */
    template<typename... Args>
    CXX_ALWAYS_INLINE
    std::string format_n(const size_t maxLen, std::string_view fmt, const Args &...args) noexcept {
        return format_hn(jau::cfmt::default_string_capacity, maxLen, fmt, args...);
    }

    /**
     * Strict format with type validation of arguments against the format string.
     *
     * Resulting string (non-truncated) uses an initial capacity of `strLenHint` and
     * variable number of arguments following the `fmt` argument.
     *
     * Resulting string size matches formated output w/o limitation
     * and its capacity is left unchanged.
     *
     * Use `std::string::shrink_to_fit()` on the returned string,
     * if you desire efficiency for longer lifecycles.
     *
     * See @ref jau_cfmt_header for details
     *
     * @param strLenHint initially string capacity w/o EOS or zero for none
     * @param fmt the snprintf compliant format string
     * @param args arguments matching the format string
     * @see jau::cfmt::append to append a formatted string
     */
    template <typename... Args>
    CXX_ALWAYS_INLINE
    std::string format_h(const size_t strLenHint, std::string_view fmt, const Args &...args) noexcept {
        return format_hn(strLenHint, std::numeric_limits<size_t>::max(), fmt, args...);
    }

    /**
     * Strict format with type validation of arguments against the format string.
     *
     * Resulting string (non-truncated) uses an initial capacity of jau::cfmt::default_string_capacity and
     * variable number of arguments following the `fmt` argument.
     *
     * Resulting string size matches formated output w/o limitation
     * and its capacity is left unchanged.
     *
     * Use `std::string::shrink_to_fit()` on the returned string,
     * if you desire efficiency for longer lifecycles.
     *
     * See @ref jau_cfmt_header for details
     *
     * @param fmt the snprintf compliant format string
     * @param args arguments matching the format string
     */
    template <typename... Args>
    CXX_ALWAYS_INLINE
    std::string format(std::string_view fmt, const Args &...args) noexcept {
        return format_hn(jau::cfmt::default_string_capacity, std::numeric_limits<size_t>::max(), fmt, args...);
    }

    /**
     * Strict format with type validation of arguments against the format string,
     * appending to the given destination.
     *
     * Resulting string is truncated to `min(maxLen, formatLen)`,
     * with `formatLen` being the given formatted string length of output w/o limitation
     * and its capacity is left unchanged.
     *
     * Use `std::string::shrink_to_fit()` on the returned string,
     * if you desire efficiency for longer lifecycles (assuming `maxLen` hasn't been reached)
     * or pass zero for `strLenHint`.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack for the given arguments `args`
     * @param strLenHint initial string capacity w/o EOS for appended content or zero for none
     * @param s destination string to append the formatted string
     * @param maxLen maximum resulting string length w/o EOS
     * @param fmt the snprintf compliant format string
     * @param args passed arguments, used for template type deduction only
     * @return the given destination string for concatenation
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    std::string& append(const size_t strLenHint, std::string &s, size_t maxLen, std::string_view fmt, const Targs &...args) noexcept {
        maxLen = jau::min(maxLen, s.max_size()-1);
        impl::StringResult ctx(impl::StringOutput(strLenHint, maxLen, s), fmt);

        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::FormatParser::parseOne<Targs>(ctx, args), ...);
            // (unused(ctx, args), ...);
        }
        impl::FormatParser::parseOne<impl::no_type_t>(ctx, impl::no_type_t());
        return s;
    }

    /**
     * Strict format with type validation of arguments against the format string,
     * appending to the given destination.
     *
     * Resulting string is truncated to `min(maxLen, formatLen)`,
     * with `formatLen` being the given formatted string length of output w/o limitation
     * and its capacity is left unchanged.
     *
     * This method *may be* [AS-Safe](https://www.man7.org/linux/man-pages/man7/signal-safety.7.html)
     * if passed string `s` has `maxLen = s.capacity() - 1`.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack for the given arguments `args`
     * @param s destination string to append the formatted string
     * @param maxLen maximum resulting string length w/o EOS
     * @param fmt the snprintf compliant format string
     * @param args passed arguments, used for template type deduction only
     * @return the given destination string for concatenation
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    CXX_ALWAYS_INLINE
    std::string& append(std::string &s, size_t maxLen, std::string_view fmt, const Targs &...args) noexcept {
        return append(0, s, maxLen, fmt, args...);
    }

    /**
     * Strict format with type validation of arguments against the format string
     * appending to the given destination.
     *
     * Resulting string size matches formated output w/o limitation
     * and its capacity is left unchanged.
     *
     * `maxLen` is set to the string maximum.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack for the given arguments `args`
     * @param s destination string to append the formatted string
     * @param fmt the snprintf compliant format string
     * @param args passed arguments, used for template type deduction only
     * @return the given destination string for concatenation
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    CXX_ALWAYS_INLINE
    std::string& append(std::string &s, std::string_view fmt, const Targs &...args) noexcept {
        return append(s, std::numeric_limits<size_t>::max(), fmt, args...);
    }

    /**
     * Strict format with type validation of arguments against the format string,
     * appending to the given destination.
     *
     * `maxLen` w/o EOS is derived by given destination string's remaining space, i.e. `maxLen = s.capacity() - 1`.
     *
     * Resulting string is truncated to `min(maxLen, formatLen)`,
     * with `formatLen` being the given formatted string length of output w/o limitation
     * and its capacity is left unchanged.
     *
     * This method *is* [AS-Safe](https://www.man7.org/linux/man-pages/man7/signal-safety.7.html),
     * it returns early if passed string `s` has not `maxLen` capacity.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack for the given arguments `args`
     * @param s destination string to append the formatted string
     * @param fmt the snprintf compliant format string
     * @param args passed arguments, used for template type deduction only
     * @return the given destination string for concatenation
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    CXX_ALWAYS_INLINE
    std::string& append_cap(std::string &s, std::string_view fmt, const Targs &...args) noexcept {
        return append(0, s, s.capacity() - 1, fmt, args...);
    }

    /**
     * Strict format with type validation of arguments against the format string,
     * appending to the given destination.
     *
     * Resulting string is truncated to `min(maxLen, formatLen)`,
     * with `formatLen` being the given formatted string length of output w/o limitation
     * and its capacity is left unchanged.
     *
     * Use `std::string::shrink_to_fit()` on the returned string,
     * if you desire efficiency for longer lifecycles (assuming `maxLen` hasn't been reached).
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack for the given arguments `args`
     * @param strLenHint initial string capacity w/o EOS for appended content or zero for none
     * @param s destination string to append the formatted string
     * @param maxLen maximum resulting string length w/o EOS
     * @param fmt the snprintf compliant format string
     * @param args arguments matching the format string
     */
    template <typename... Targs>
    Result formatR(const size_t strLenHint, std::string &s, size_t maxLen, std::string_view fmt, const Targs &...args) noexcept {
        maxLen = jau::min(maxLen, s.max_size()-1);
        impl::StringResult ctx(impl::StringOutput(strLenHint, maxLen, s), fmt);

        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::FormatParser::parseOne<Targs>(ctx, args), ...);
        }
        impl::FormatParser::parseOne<impl::no_type_t>(ctx, impl::no_type_t());
        return ctx;
    }

    /**
     * Strict format with type validation of arguments against the format string,
     * appending to the given destination.
     *
     * Resulting string is truncated to `min(maxLen, formatLen)`,
     * with `formatLen` being the given formatted string length of output w/o limitation
     * and its default capacity is left unchanged.
     *
     * Use `std::string::shrink_to_fit()` on the returned string,
     * if you desire efficiency for longer lifecycles (assuming `maxLen` hasn't been reached).
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack for the given arguments `args`
     * @param s destination string to append the formatted string
     * @param fmt the snprintf compliant format string
     * @param args arguments matching the format string
     */
    template <typename... Targs>
    CXX_ALWAYS_INLINE
    Result formatR(std::string &s, std::string_view fmt, const Targs &...args) noexcept {
        return formatR(jau::cfmt::default_string_capacity, s, std::numeric_limits<size_t>::max(), fmt, args...);
    }

    //
    // Public check functions
    //

    /**
     * Strict compile-time type validation of deduced argument-types against the format string.
     *
     * In case your can't provide constexpr arguments,
     * use `check2()`. Types can always be produced, see macro `jau_string_checkLine()`.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack to be validated against the format string
     * @param fmt the snprintf compliant format string
     * @param args passed arguments, used for template type deduction only
     * @return number of parser format arguments if successfully, otherwise negative number indicates first failed argument starting with -1
     *         w/ min(ssize_t) denoting the format string
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    consteval_cxx20 ssize_t check(std::string_view fmt, const Targs &...) noexcept {
        impl::CheckResult ctx(impl::NullOutput(), fmt);
        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::CheckParser::checkOne<Targs>(ctx), ...);
        }
        impl::CheckParser::checkOne<impl::no_type_t>(ctx);
        return ctx.arg_count;
    }
    /**
     * Strict compile-time type validation of deduced argument-types against the format string.
     *
     * In case your can't provide constexpr arguments,
     * use `check2Line()`. Types can always be produced, see macro `jau_string_checkLine()`.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack to be validated against the format string
     * @param fmt the snprintf compliant format string
     * @param args passed arguments, used for template type deduction only
     * @return 0 if successfully, otherwise the source code line number detecting the failure
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    consteval_cxx20 int checkLine(std::string_view fmt, const Targs &...) noexcept {
        impl::CheckResult ctx(impl::NullOutput(), fmt);
        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::CheckParser::checkOne<Targs>(ctx), ...);
        }
        impl::CheckParser::checkOne<impl::no_type_t>(ctx);
        return ctx.line;
    }

    /**
     * Strict compile-time type validation of explicit argument-types against the format string.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack to be validated against the format string
     * @param fmt the snprintf compliant format string
     * @return number of parser format arguments if successfully, otherwise negative number indicates first failed argument starting with -1
     *         w/ min(ssize_t) denoting the format string
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    consteval_cxx20 ssize_t check2(std::string_view fmt) noexcept {
        impl::CheckResult ctx(impl::NullOutput(), fmt);
        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::CheckParser::checkOne<Targs>(ctx), ...);
        }
        impl::CheckParser::checkOne<impl::no_type_t>(ctx);
        return ctx.arg_count;
    }

    /**
     * Strict compile-time type validation of explicit argument-types against the format string.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack to be validated against the format string
     * @param fmt the snprintf compliant format string
     * @return 0 if successfully, otherwise the source code line number detecting the failure
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    consteval_cxx20 int check2Line(std::string_view fmt) noexcept {
        impl::CheckResult ctx(impl::NullOutput(), fmt);
        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::CheckParser::checkOne<Targs>(ctx), ...);
        }
        impl::CheckParser::checkOne<impl::no_type_t>(ctx);
        return ctx.line;
    }

    /**
     * Strict compile-time type validation of deduced argument-types against the format string.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack to be validated against the format string
     * @param fmt the snprintf compliant format string
     * @param args passed arguments, used for template type deduction only
     * @return jau::cfmt::Result instance for further inspection
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    consteval_cxx20 Result checkR(std::string_view fmt, const Targs &...) noexcept {
        impl::CheckResult ctx(impl::NullOutput(), fmt);
        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::CheckParser::checkOne<Targs>(ctx), ...);
        }
        impl::CheckParser::checkOne<impl::no_type_t>(ctx);
        return ctx;
    }

    /**
     * Strict compile-time type validation of explicit argument-types against the format string.
     *
     * See @ref jau_cfmt_header for details
     *
     * @tparam Targs the argument template type pack to be validated against the format string
     * @param fmt the snprintf compliant format string
     * @return jau::cfmt::Result instance for further inspection
     * @see @ref jau_cfmt_header
     */
    template <typename... Targs>
    consteval_cxx20 Result checkR2(std::string_view format) noexcept {
        impl::CheckResult ctx(impl::NullOutput(), format);
        if constexpr( 0 < sizeof...(Targs) ) {
            (impl::CheckParser::checkOne<Targs>(ctx), ...);
        }
        impl::CheckParser::checkOne<impl::no_type_t>(ctx);
        return ctx;
    }

    /**@}*/

}  // namespace jau::cfmt

/** \addtogroup StringCFormat
 *
 *  @{
 */

// Explicit instantiation declaration of template function
extern template class jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>;
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<bool>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, bool const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<jau::cfmt::unsigned_integral_promotion64>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, jau::cfmt::unsigned_integral_promotion64 const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<jau::cfmt::unsigned_integral_promotion32>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, jau::cfmt::unsigned_integral_promotion32 const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<double>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, double const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<const void * const>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, void const* const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<const char * const>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, char const* const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<std::string_view>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, std::string_view const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOneImpl<jau::cfmt::impl::no_type_t>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, jau::cfmt::impl::no_type_t const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<jau::cfmt::impl::no_type_t>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, jau::cfmt::impl::no_type_t const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<bool>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, bool const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<char>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, char const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<short>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, short const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<int>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, int const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<long>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, long const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<unsigned char>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, unsigned char const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<unsigned short>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, unsigned short const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<unsigned int>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, unsigned int const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<unsigned long>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, unsigned long const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<double>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, double const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<float>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, float const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<char const*>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, char const* const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<char*>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, char* const&);
extern template void jau::cfmt::impl::Parser<jau::cfmt::impl::StringOutput>::parseOne<std::string_view>(jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>&, std::string_view const&);
extern template class jau::cfmt::impl::FResult<jau::cfmt::impl::StringOutput>;

/**
 * Macro, safely returns a (non-truncated) string according to `snprintf()` formatting rules
 * using an initial capacity of jau::cfmt::default_string_capacity and
 * variable number of arguments following the `fmt` argument.
 *
 * This macro also produces compile time validation using a `static_assert`
 * against jau::cfmt::check2.
 *
 * jau::cfmt::format() is utilize to validate `fmt` against given arguments at *runtime*.
 *
 * Resulting string size matches formated output w/o limitation
 * and its capacity is left unchanged.
 *
 * Use `std::string::shrink_to_fit()` on the returned string,
 * if you desire efficiency for longer lifecycles.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_format_string(fmt, ...) \
    jau::cfmt::format((fmt) __VA_OPT__(,) __VA_ARGS__);  \
    static_assert(0 <= jau::cfmt::check2< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**
 * Macro, safely returns a (non-truncated) string according to `snprintf()` formatting rules
 * and variable number of arguments following the `fmt` argument.
 *
 * This macro also produces compile time validation using a `static_assert`
 * against jau::cfmt::check2.
 *
 * jau::cfmt::format() is utilize to validate `fmt` against given arguments at *runtime*.
 *
 * Resulting string size matches formated output w/o limitation
 * and its capacity is left unchanged.
 *
 * Use `std::string::shrink_to_fit()` on the returned string,
 * if you desire efficiency for longer lifecycles.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param strLenHint initially string capacity w/o EOS or zero for none
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_format_string_h(strLenHint, fmt, ...) \
    jau::cfmt::format_h((strLenHint), (fmt) __VA_OPT__(,) __VA_ARGS__);  \
    static_assert(0 <= jau::cfmt::check2< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**
 * Macro, safely returns a (non-truncated) string according to `snprintf()` formatting rules
 * using an initial capacity of jau::cfmt::default_string_capacity and
 * variable number of arguments following the `fmt` argument.
 *
 * This macro also produces compile time validation using a `static_assert`
 * against jau::cfmt::check2Line.
 *
 * jau::cfmt::format() is utilize to validate `fmt` against given arguments at *runtime*.
 *
 * Resulting string size matches formated output w/o limitation
 * and its capacity is left unchanged.
 *
 * Use `std::string::shrink_to_fit()` on the returned string,
 * if you desire efficiency for longer lifecycles.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_format_string2(fmt, ...) \
    jau::cfmt::format((fmt) __VA_OPT__(,) __VA_ARGS__);  \
    static_assert(0 == jau::cfmt::check2Line< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**
 * Macro, safely appends a (non-truncated) string according to `snprintf()` formatting rules
 * using a variable number of arguments following the `fmt` argument.
 *
 * This macro also produces compile time validation using a `static_assert`
 * against jau::cfmt::check2.
 *
 * jau::cfmt::append() is utilize to validate `fmt` against given arguments at *runtime*.
 *
 * Resulting string size matches formated output w/o limitation
 * and its capacity is left unchanged.
 *
 * `maxLen` is set to the string maximum.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_append_string(s, fmt, ...) \
    jau::cfmt::append((s), (fmt) __VA_OPT__(,) __VA_ARGS__);  \
    static_assert(0 <= jau::cfmt::check2< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**
 * Macro, safely appends a truncated string according to `snprintf()` formatting rules
 * using a variable number of arguments following the `fmt` argument.
 *
 * This macro also produces compile time validation using a `static_assert`
 * against jau::cfmt::check2.
 *
 * jau::cfmt::append() is utilize to validate `fmt` against given arguments at *runtime*.
 *
 * Resulting string is truncated to `min(maxLen, formatLen)`,
 * with `formatLen` being the given formatted string length of output w/o limitation
 * and its capacity is left unchanged.
 *
 * This method *may be* [AS-Safe](https://www.man7.org/linux/man-pages/man7/signal-safety.7.html)
 * if passed string `s` has `maxLen <= s.capacity() - 1`.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param s destination string to append the formatted string
 * @param maxLen maximum resulting string length w/o EOS
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_append_string_m(s, maxlen, fmt, ...) \
    jau::cfmt::append((s), (maxlen), (fmt) __VA_OPT__(,) __VA_ARGS__);  \
    static_assert(0 <= jau::cfmt::check2< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**
 * Macro, safely appends a truncated string according to `snprintf()` formatting rules
 * using a variable number of arguments following the `fmt` argument.
 *
 * This macro also produces compile time validation using a `static_assert`
 * against jau::cfmt::check2.
 *
 * jau::cfmt::append_cap() is utilize to validate `fmt` against given arguments at *runtime*.
 *
 * `maxLen` w/o EOS is derived by given destination string's remaining space, i.e. `maxLen = s.capacity() - 1`.
 *
 * Resulting string is truncated to `min(maxLen, formatLen)`,
 * with `formatLen` being the given formatted string length of output w/o limitation
 * and its capacity is left unchanged.
 *
 * This method *is* [AS-Safe](https://www.man7.org/linux/man-pages/man7/signal-safety.7.html),
 * it returns early if passed string `s` has not `maxLen` capacity.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param s destination string to append the formatted string
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_append_string_cap(s, fmt, ...) \
    jau::cfmt::append_cap((s), (fmt) __VA_OPT__(,) __VA_ARGS__);  \
    static_assert(0 <= jau::cfmt::check2< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**
 * Macro produces compile time validation using a `static_assert`
 * against jau::cfmt::check2.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_format_check(fmt, ...) \
    static_assert(0 <= jau::cfmt::check2< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**
 * Macro produces compile time validation using a `static_assert`
 * against jau::cfmt::check2Line.
 *
 * See @ref jau_cfmt_header for details
 *
 * @param fmt `printf()` compliant format string
 * @param args arguments matching the format string
 */
#define jau_format_checkLine(fmt, ...) \
    static_assert(0 == jau::cfmt::check2Line< JAU_FOR_EACH1_LIST(JAU_NOREF_DECLTYPE_VALUE, __VA_ARGS__) >(fmt)); // compile time validation!

/**@}*/

/** \example test_stringfmt_format.cpp
 * This C++ unit test validates most of the supported format specifiers against its arguments.
 */

/** \example test_stringfmt_perf.cpp
 * This C++ unit test benchmarks the jau::cfmt implementation against `snprintf` and `std::ostringstream`.
 */

/** \example test_stringfmt_check.cpp
 * This C++ unit test validates specific aspects of the implementation.
 */

#endif  // JAU_STRING_CFMT_HPP_
