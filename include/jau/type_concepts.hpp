/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2025 Gothel Software e.K.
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

#ifndef JAU_TYPE_CONCEPTS_HPP_
#define JAU_TYPE_CONCEPTS_HPP_

#include <concepts>
#include <string>
#include <tuple>
#include <type_traits>

#include <jau/cpp_lang_util.hpp>
#include <jau/string_literal.hpp>
#include <jau/cstring_view.hpp>

/** Requirement (concept) Definitions */
namespace jau::req {

    /** \addtogroup CppLang
     *
     *  @{
     */

    template<typename... Ts>
    using first_type = std::tuple_element_t<0, std::tuple<Ts...>>;

    template<typename... Ts>
    concept is_all_same = std::conjunction_v<std::is_same<first_type<Ts...>, Ts>...>;

    template<typename T1, typename... Ts>
    concept is_first_same = std::conjunction_v<std::is_same<T1, Ts>...>;

    /** Concept of type, able to evaluate `std::declval<T>()` */
    template<typename T>
    concept has_decltype = requires {
        { std::declval<T>() };
    };

    /** Type Wrapper for `value_type`: `typedef value_type` and conversion operator to `value_type`.  */
    template<typename T>
    concept wrapper = requires(T t) {
        typename T::value_type;

        { t.operator typename T::value_type() } -> std::same_as<typename T::value_type>;
    };

    namespace impl {
        /// Conditional w/ default implementation (false) for direct type
        template<bool Cond, typename T>
        struct wrapped_type {
            using type = T;
        };
        /// Partial specialization for true, i.e. wrapped-type
        template<typename T>
        struct wrapped_type<true, T> {
            using type = T::value_type;
        };
    }

    /** Wrapper: Evaluates the underlying wrapped type, or the direct type if not a wrapper (identity). */
    template<typename T>
    using type_of = impl::wrapped_type<wrapper<T>, T>::type;

    /** Wrapper: Returns trivial copy of value of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires wrapper<T> && std::is_trivially_copyable_v<T>
    CXX_ALWAYS_INLINE
    T::value_type value_of(const T &ref) noexcept {
        return ref.operator typename T::value_type();
    }

    /** Wrapper: Returns trivial copy of value of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires (!wrapper<T>) && std::is_trivially_copyable_v<T>
    CXX_ALWAYS_INLINE
    constexpr T value_of(const T &ref) noexcept {
        return ref;
    }

    /** Wrapper: Returns non-trivial copy of value of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires wrapper<T> && (!std::is_trivially_copyable_v<T>)
    CXX_ALWAYS_INLINE
    T::value_type value_of(const T &ref) {
        return ref.operator typename T::value_type();
    }

    /** Wrapper: Returns non-trivial copy of value of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires (!wrapper<T>) && (!std::is_trivially_copyable_v<T>)
    CXX_ALWAYS_INLINE
    constexpr T value_of(const T &ref) {
        return ref;
    }

    /** Wrapper: Returns mutable value reference of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires wrapper<T>
    CXX_ALWAYS_INLINE
    T::value_type& reference_of(T &ref) noexcept {
        return ref.operator typename T::value_type&();
    }

    /** Wrapper: Returns mutable value reference of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires (!wrapper<T>)
    CXX_ALWAYS_INLINE
    constexpr T& reference_of(T &ref) noexcept {
        return ref;
    }

    /** Wrapper: Returns immutable value reference of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires wrapper<T>
    CXX_ALWAYS_INLINE
    const T::value_type& reference_of(const T &ref) noexcept {
        return ref.operator typename T::value_type&();
    }

    /** Wrapper: Returns immutable value reference of underlying wrapped type, or the direct value if not a wrapper (identity). */
    template<typename T>
    requires (!wrapper<T>)
    CXX_ALWAYS_INLINE
    constexpr const T& reference_of(const T &ref) noexcept {
        return ref; // NOLINT(bugprone-return-const-ref-from-parameter)
    }

    /** Concept of type-trait std::is_pointer */
    template<typename T>
    concept pointer = std::is_pointer_v<T>;

    /** Concept of type w/ member of pointer '->' operator with convertible pointer return, no arguments */
    template<typename T>
    concept has_member_of_pointer = requires(T t) {
        { t.operator->() } -> pointer;
    };

    /** Concept of type-trait std::is_standard_layout */
    template<typename T>
    concept standard_layout = std::is_standard_layout_v<T>;

    /** Concept of type wrapper holding an standard_layout type. */
    template<typename T>
    concept wrapped_standard_layout  = wrapper<T> && standard_layout<typename T::value_type>;

    /** Concept of any standard_layout, either a direct standard_layout or wrapped_standard_layout. */
    template<typename T>
    concept any_standard_layout  = standard_layout<T> || wrapped_standard_layout<T>;

    /** Concept of type-trait std::is_trivially_copyable */
    template<typename T>
    concept trivially_copyable = std::is_trivially_copyable_v<T>;

    /** Concept of type-trait for `bool` type */
    template<typename T>
    concept boolean = std::is_same_v<bool, std::remove_cv_t<T>>;

    /** Concept of type wrapper holding an boolean type. */
    template<typename T>
    concept wrapped_boolean  = wrapper<T> && boolean<typename T::value_type>;

    /** Concept of any boolean, either a direct boolean or wrapped_boolean. */
    template<typename T>
    concept any_boolean  = boolean<T> || wrapped_boolean<T>;

    /** Concept of type-trait for a plain `char`, not `signed char` nor `unsigned char`. */
    template<typename T>
    concept plain_character = std::is_same_v<char, std::remove_cv_t<T>>;

    /** Concept of type-trait for `char`, `signed char` or `unsigned char` type, similar to `integer`. */
    template<typename T>
    concept character = std::is_same_v<char, std::remove_cv_t<T>> ||
                        std::is_same_v<signed char, std::remove_cv_t<T>> ||
                        std::is_same_v<unsigned char, std::remove_cv_t<T>>;

    /** Concept of type wrapper holding an character type. */
    template<typename T>
    concept wrapped_character  = wrapper<T> && character<typename T::value_type>;

    /** Concept of any character, either a direct character or wrapped_character. */
    template<typename T>
    concept any_character  = character<T> || wrapped_character<T>;

    /** Concept of type-trait std::is_arithmetic */
    template<typename T>
    concept arithmetic = std::is_arithmetic_v<T>;

    /** Concept of type-trait std::is_unsigned and std::is_arithmetic */
    template<typename T>
    concept unsigned_arithmetic = std::is_arithmetic_v<T> && std::is_unsigned_v<T>;

    /** Concept of type-trait std::is_signed and std::is_arithmetic */
    template<typename T>
    concept signed_arithmetic = std::is_arithmetic_v<T> && std::is_signed_v<T>;

    /** Concept of type wrapper holding an arithmetic type. */
    template<typename T>
    concept wrapped_arithmetic  = wrapper<T> && arithmetic<typename T::value_type>;

    /** Concept of type wrapper holding an unsigned arithmetic type. */
    template<typename T>
    concept wrapped_unsigned_arithmetic  = wrapper<T> && unsigned_arithmetic<typename T::value_type>;

    /** Concept of type wrapper holding an signed arithmetic type. */
    template<typename T>
    concept wrapped_signed_arithmetic  = wrapper<T> && signed_arithmetic<typename T::value_type>;

    /** Concept of any arithmetic, either a direct arithmetic or wrapped_arithmetic. */
    template<typename T>
    concept any_arithmetic  = arithmetic<T> || wrapped_arithmetic<T>;

    /** Concept of any unsigned arithmetic, either a direct unsigned_arithmetic or wrapped_unsigned_arithmetic. */
    template<typename T>
    concept any_unsigned_arithmetic  = unsigned_arithmetic<T> || wrapped_unsigned_arithmetic<T>;

    /** Concept of any signed arithmetic, either a direct signed_arithmetic or wrapped_signed_arithmetic. */
    template<typename T>
    concept any_signed_arithmetic  = signed_arithmetic<T> || wrapped_signed_arithmetic<T>;

    /** Concept of arithmetic || pointer */
    template<typename T>
    concept arithmetic_or_pointer = arithmetic<T> || pointer<T>;

    /** Concept of type-trait std::is_floating_point */
    template<typename T>
    concept floating_point = std::is_floating_point_v<T>;

    /** Concept of 32bit type-trait std::is_floating_point */
    template<typename T>
    concept float32_point = std::is_floating_point_v<T> && 4 == sizeof(T);

    /** Concept of 64bit type-trait std::is_floating_point */
    template<typename T>
    concept float64_point = std::is_floating_point_v<T> && 8 == sizeof(T);

    /** Concept of type wrapper holding an floating_point type. */
    template<typename T>
    concept wrapped_floating_point  = wrapper<T> && floating_point<typename T::value_type>;

    /** Concept of any floating_point, either a direct floating_point or wrapped_floating_point. */
    template<typename T>
    concept any_floating_point  = floating_point<T> || wrapped_floating_point<T>;

    /** Concept of type-trait std::is_integral */
    template<typename T>
    concept integral = std::is_integral_v<T>;

    /** Concept of type-trait std::is_unsigned and std::is_integral */
    template<typename T>
    concept unsigned_integral = integral<T> && std::is_unsigned_v<T>;

    /** Concept of type-trait std::is_signed and std::is_integral */
    template<typename T>
    concept signed_integral = integral<T> && std::is_signed_v<T>;

    /** Concept of type wrapper holding an integral type. */
    template<typename T>
    concept wrapped_integral  = wrapper<T> && integral<typename T::value_type>;

    /** Concept of type wrapper holding an unsigned integral type. */
    template<typename T>
    concept wrapped_unsigned_integral  = wrapped_integral<T> && std::is_unsigned_v<typename T::value_type>;

    /** Concept of type wrapper holding an signed integral type. */
    template<typename T>
    concept wrapped_signed_integral  = wrapped_integral<T> && std::is_signed_v<typename T::value_type>;

    /** Concept of any integral, either a direct integral or wrapped_integral. */
    template<typename T>
    concept any_integral  = integral<T> || wrapped_integral<T>;

    /** Concept of any unsigned integral, either a direct unsigned_integral or wrapped_unsigned_integral. */
    template<typename T>
    concept any_unsigned_integral  = unsigned_integral<T> || wrapped_unsigned_integral<T>;

    /** Concept of any signed integral, either a direct signed_integral or wrapped_signed_integral. */
    template<typename T>
    concept any_signed_integral  = signed_integral<T> || wrapped_signed_integral<T>;

    /** Concept of type-trait std::is_integral and sizeof(T) == alignof(T) (packed) */
    template<typename T>
    concept packed_integral = integral<T> && sizeof(T) == alignof(T);

    /** Concept of type-trait std::is_floating_point and sizeof(T) == alignof(T) (packed) */
    template <typename T>
    concept packed_floating_point = std::is_floating_point_v<T> && sizeof(T) == alignof(T);

    /** Concept of integer, i.e. like integral but excluding boolean. */
    template <typename T>
    concept integer = integral<T> && !boolean<T>;

    /** Concept of signed integer, i.e. like signed_integral but excluding boolean. */
    template <typename T>
    concept signed_integer = integral<T> && std::is_signed_v<T> && !boolean<T>;

    /** Concept of unsigned integer, i.e. like unsigned_integral but excluding boolean. */
    template <typename T>
    concept unsigned_integer = integral<T> && std::is_unsigned_v<T> && !boolean<T>;

    /** Concept of type wrapper holding an integer type. */
    template<typename T>
    concept wrapped_integer  = wrapper<T> && integer<typename T::value_type>;

    /** Concept of type wrapper holding an unsigned integer type. */
    template<typename T>
    concept wrapped_unsigned_integer  = wrapped_integer<T> && std::is_unsigned_v<typename T::value_type>;

    /** Concept of type wrapper holding an signed integer type. */
    template<typename T>
    concept wrapped_signed_integer  = wrapped_integer<T> && std::is_signed_v<typename T::value_type>;

    /** Concept of any integer, either a direct integer or wrapped_integer. */
    template<typename T>
    concept any_integer  = integer<T> || wrapped_integer<T>;

    template <typename T>
    concept enumeration = std::is_enum_v<T>;

    /** Concept of type wrapper holding an enumeration type. */
    template<typename T>
    concept wrapped_enum  = jau::req::wrapper<T> && jau::req::enumeration<typename T::value_type>;

    /** Concept of any enumeration, either a direct enum or wrapped_enum. */
    template<typename T>
    concept any_enum  = enumeration<T> || wrapped_enum<T>;

    /** Returns underlying pointer type w/o constant'ness */
    template<class T>
    requires pointer<T>
    using underlying_pointer_type = std::remove_const_t<std::remove_pointer_t<std::remove_cv_t<T>>>;

    /** Returns base pointer type w/o constant'ness in pointer nor value */
    template<class T>
    requires pointer<T>
    using base_pointer = std::add_pointer_t<underlying_pointer_type<T>>;

    /** Returns all const pointer type w/ constant'ness in pointer and value */
    template<class T>
    requires pointer<T>
    using const2_pointer = std::add_const_t<std::add_pointer_t<std::add_const_t<underlying_pointer_type<T>>>>;

    /// A `char*`
    template<typename T>
    concept char_pointer = std::is_same_v<char*, base_pointer<T>>;

    /**
     * A string literal: `char (&)[N]`, jau::StringLiteral
     */
    template<typename T>
    concept string_literal = std::constructible_from<decltype(jau::StringLiteral(T{})), T>
                          && (!integral<std::remove_reference_t<T>>)
                          && (!floating_point<std::remove_reference_t<T>>)
                          && (!enumeration<std::remove_reference_t<T>>);

    /// A std::string
    template<typename T>
    concept string_type = std::is_base_of_v<std::string, std::remove_reference_t<T>>;

    /// A std::string_view or jau::cstring_view
    template<typename T>
    concept string_view_type = std::is_base_of_v<std::string_view, std::remove_reference_t<T>> ||
                               std::is_base_of_v<jau::cstring_view, std::remove_reference_t<T>>;

    /// A std::string_view or jau::cstring_view convertible, may also be a std::string_view or jau::cstring_view itself
    template<typename T>
    concept string_view_convertible = std::is_convertible_v<const T&, std::string_view> ||
                                      std::is_convertible_v<const T&, jau::cstring_view>;

    /// A std::string, std::string_view or jau::cstring_view
    template<typename T>
    concept string_or_view_type = string_type<T> || string_view_type<T>;

    /// A type T w/ T t; t.toString() -> string_or_stringview_type
    template<typename T>
    concept has_toString_any = requires(T t) {
        { t.toString() } -> string_or_view_type;
    };
    /// A type T w/ T t; t.toString() -> string_or_stringview_type
    template<typename T>
    concept has_toString_view = requires(T t) {
        { t.toString() } -> string_view_type;
    };
    /// A type T w/ T t; t.toString() -> string_or_stringview_type
    template<typename T>
    concept has_toString_string = requires(T t) {
        { t.toString() } -> string_type;
    };

    /// A type T w/ T t; t.to_string() -> string_or_stringview_type
    template<typename T>
    concept has_to_string_any = requires(T t) {
        { t.to_string() } -> string_or_view_type;
    };
    /// A type T w/ T t; t.to_string() -> string_view_type
    template<typename T>
    concept has_to_string_view = requires(T t) {
        { t.to_string() } -> string_view_type;
    };
    /// A type T w/ T t; t.to_string() -> string_view_type
    template<typename T>
    concept has_to_string_string = requires(T t) {
        { t.to_string() } -> string_type;
    };

    /// A type T w/ T t; jau::to_string(t) -> string_view_type
    template<typename T>
    concept has_free_to_string_view_jau = requires(T t) {
        { jau::to_string(t) } -> string_view_type;
    };
    /// A type T w/ T t; <NS>::to_string(t) -> string_view_type, w/ NS other than `jau`
    template<typename T>
    concept has_free_to_string_view_other = (!has_free_to_string_view_jau<T>) && requires(T t) {
        { to_string(t) } -> string_view_type;
    };
    /// A type T w/ T t; to_string(t) -> string_view_type
    template<typename T>
    concept has_free_to_string_view = requires(T t) {
        { to_string(t) } -> string_view_type;
    };
    /// A type T w/ T t; to_stringview(t) -> string_view_type
    template<typename T>
    concept has_free_to_stringview = requires(T t) {
        { to_stringview(t) } -> string_view_type;
    };

    /// A type T w/ T t; jau::to_string(t) -> string_type
    template<typename T>
    concept has_free_to_string_string_jau = requires(T t) {
        { jau::to_string(t) } -> string_type;
    };
    /// A type T w/ T t; <NS>::to_string(t) -> string_type, w/ NS other than `jau`
    template<typename T>
    concept has_free_to_string_string_other = (!has_free_to_string_string_jau<T>) && requires(T t) {
        { to_string(t) } -> string_type;
    };
    /// A type T w/ T t; to_string(t) -> string_type
    template<typename T>
    concept has_free_to_string_string = requires(T t) {
        { to_string(t) } -> string_type;
    };

    /// A type T w/ T t; jau::to_string(t) -> string_or_stringview_type
    template<typename T>
    concept has_free_to_string_any_jau = requires(T t) {
        { jau::to_string(t) } -> string_or_view_type;
    };
    /// A type T w/ T t; <NS>::to_string(t) -> string_or_stringview_type, w/ NS other than `jau`
    template<typename T>
    concept has_free_to_string_any_other = (!has_free_to_string_any_jau<T>) && requires(T t) {
        { to_string(t) } -> string_or_view_type;
    };
    /// A type T w/ T t; to_string(t) -> string_or_stringview_type
    template<typename T>
    concept has_free_to_string_any = requires(T t) {
        { to_string(t) } -> string_or_view_type;
    };

    /// A string class, i.e. std::string, std::string_view, jau::cstring_view or jau::StringLiteral
    template<typename T>
    concept string_class = string_type<T>
                        || string_view_type<T>
                        || std::is_same_v<decltype(jau::StringLiteral(T{})), T>;

    /**
     * Like a string:
     * - string literal:
     *   - `CharT (&)[N]`
     *   - jau::StringLiteral
     * - string_class:
     *   - std::string<CharT>
     *   - std::string_view<CharT>
     *   - jau::cstring_view
     * - char_pointer: `char*`
     * @param string_literal
     * @param string_class
     * @param char_pointer
     */
    template<typename T>
    concept string_alike = string_literal<T> || string_class<T> || char_pointer<T>;

    /**
     * A strict convertible type to `std::string_view`, `jau::cstring_view` or `std::string` via `jau::to_string(T)` w/o free functions,
     * while not being a `std::string_view` or `std::string` itself.
     * - has member `toString()`  -> string || string_view || jau::cstring_view
     * - has member `to_string()` -> string || string_view || jau::cstring_view
     * @see has_toString_any
     * @see has_to_string_any
     */
    template<typename T>
    concept stringorview_convertible_member = has_toString_any<T> ||
                                              has_to_string_any<T>;

    /**
     * A strict convertible type to `std::string` or `std::string_view` via `jau::to_string(T)` or `to_string(T)` (custom free function),
     * while not being a `std::string_view` or `std::string` itself.
     * - has member `toString()`          -> string || string_view || jau::cstring_view
     * - has member `to_string()`         -> string || string_view || jau::cstring_view
     * - has free function `to_string(T)` -> string || string_view || jau::cstring_view
     * @see has_toString_any
     * @see has_to_string_any
     * @see has_free_to_string_any
     */
    template<typename T>
    concept stringorview_convertible = has_toString_any<T> ||
                                       has_to_string_any<T> ||
                                       has_free_to_string_any<T>;

    /**
     * A strict convertible type to `std::string_view` via `jau::to_string(T)` or `to_string(T)` (custom free function),
     * while not being a `std::string_view` itself.
     * - has member `toString()`          -> string_view || jau::cstring_view
     * - has member `to_string()`         -> string_view || jau::cstring_view
     * - has free function `to_string(T)` -> string_view || jau::cstring_view
     * @see has_toString_view
     * @see has_to_string_view
     * @see has_free_to_string_view
     */
    template<typename T>
    concept stringview_convertible = has_toString_view<T> ||
                                     has_to_string_view<T> ||
                                     has_free_to_string_view<T>;

    /**
     * A strict convertible type to `std::string` via `jau::to_string(T)` or `to_string(T)` (custom free function),
     * while not being a `std::string` itself.
     * - has member `toString()`           -> string
     * - has member `to_string()`          -> string
     * - has free function `to_string(T)`  -> string
     * @see has_toString_string
     * @see has_to_string_string
     * @see has_free_to_string_string
     */
    template<typename T>
    concept string_convertible = has_toString_string<T> ||
                                 has_to_string_string<T> ||
                                 has_free_to_string_string<T>;

    /**
     * A strict convertible type to `std::string` or `std::string_view`, `jau::cstring_view` or a `std::string` itself.
     * - string_alike: std::string, std::string_view, jau::StringLiteral, `char (&)[N]`, `char*`
     * - stringorview_convertible
     *   - has member `toString()`
     *   - has member `to_string()`
     *   - has free function `to_string(T)`
     *
     * Convertible to string via `jau::to_string(T)` or `to_string(T)` (custom free function)
     * @see string_alike
     * @see stringorview_convertible
     */
    template<typename T>
    concept stringifiable = string_alike<T>
                            || stringorview_convertible<T>;

    /**
     * A loose convertible type to `std::string` or `std::string_view` via `jau::to_string(T)` or `to_string(T)` (custom free function),
     * while not being a `std::string_view` or `std::string` itself.
     * - integral
     * - floating_point
     * - pointer
     *   - including has member function `operator->()`
     * - stringorview_convertible
     *   - has member `toString()`
     *   - has member `to_string()`
     *   - has free function `to_string(T)`
     *
     * Convertible to string via `std::to_string(T)` or `jau::to_string(T)`
     * @see integral
     * @see floating_point
     * @see pointer
     * @see has_member_of_pointer
     * @see stringorview_convertible
     */
    template<typename T>
    concept stringorview_convertible_loose = integral<T> ||
                                             floating_point<T> ||
                                             pointer<T> ||
                                             has_member_of_pointer<T> ||
                                             stringorview_convertible<T>;

    /**
     * A loose convertible type to `std::string`, `std::string_view`, `jau::cstring_view` or a `std::string` itself.
     * - string_alike: std::string, std::string_view, jau::StringLiteral, `char (&)[N]`, `char*`
     * - stringorview_convertible_loose
     *
     * Convertible to string via `jau::to_string(T)` or `to_string(T)` (custom free function)
     * @see string_alike
     * @see stringorview_convertible_loose
     */
    template<typename T>
    concept stringifiable_loose = string_alike<T>
                                  || stringorview_convertible_loose<T>;

    /**
     * A generic function type, w/o specifying the return value
     */
    template<typename T, typename... Args>
    concept function = requires(T t, Args&& ...args) {
        { t(args...) } ;
    };

    /**
     * A generic noexcept function type, i.e. w/ `noexcept` qualification
     */
    template<typename T, typename... Args>
    concept nothrow_function = requires(T t, Args&& ...args) {
        { t(args...) } noexcept;
    };

    /**
     * A generic throwing function type, i.e. no `noexcept` qualification
     */
    template<typename T, typename... Args>
    concept throw_function = function<T, Args...> && (!nothrow_function<T, Args...>);

    /**
     * A generic noexcept destructor type, i.e. destructor w/ `noexcept` qualification
     */
    template<typename T>
    concept nothrow_destructor = requires(T t) {
        { t.~T() } noexcept;
    };

    /**
     * A generic noexcept default-constructor type, i.e. destructor w/ `noexcept` qualification
     */
    template<typename T>
    concept nothrow_default_constructor = requires() {
        { T() } noexcept;
    };

    /**
     * A generic noexcept default-constructor and destructor type, i.e. both w/ `noexcept` qualification
     */
    template<typename T>
    concept nothrow_defctor_dtor = nothrow_default_constructor<T> && nothrow_destructor<T>;

    /** Determining whether the given template class contains `typedef std::true_type enforce_secmem`. */
    template<typename T >
    concept enforce_secmem = requires {
        typename T::enforce_secmem;
        { T::enforce_secmem::value } -> std::same_as<std::true_type>;
    };

    /** Determining whether the given template class contains `typedef std::true_type memmove_compliant`. */
    template< class T >
    concept memmove_compliant = requires {
        typename T::memmove_compliant;
        { T::memmove_compliant } -> std::same_as<std::true_type>;
    };

    /** C++ Named Requirement Container (partial) */
    template<typename T>
    concept container = requires(T t) {
        typename T::value_type;
        typename T::reference;
        typename T::const_reference;
        typename T::iterator;
        typename T::const_iterator;
        typename T::difference_type;
        typename T::size_type;

        { t.begin() } -> std::same_as<typename T::iterator>;
        { t.end() } -> std::same_as<typename T::iterator>;
        { t.size() } -> std::same_as<typename T::size_type>;
    };

    /** C++ Named Requirement ContiguousContainer (partial) */
    template<typename T>
    concept contiguous_container = container<T> && requires(T t) {
        typename T::pointer;
        typename T::const_pointer;

        { t.data() } -> std::same_as<typename T::pointer>;
    };

    /** CoW-Container (partial) */
    template<typename T>
    concept cow_container = requires(T t) {
        typename T::value_type;
        typename T::reference;
        typename T::const_reference;
        typename T::iterator;
        typename T::const_iterator;
        typename T::difference_type;
        typename T::size_type;
        typename T::cow_container_t;
        typename T::storage_ref_t;

        { t.begin() } -> std::same_as<typename T::iterator>;
        { t.snapshot() } -> std::same_as<typename T::storage_ref_t>;
        { t.size() } -> std::same_as<typename T::size_type>;
    };

    /**@}*/

} // namespace jau::req

/** \example test_type_concepts01.cpp
 * This C++ unit test validates the jau::req concepts
 */

#endif /* JAU_TYPE_CONCEPTS_HPP_ */
