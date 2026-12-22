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
#ifndef JAU_CSTRING_VIEW_HPP_
#define JAU_CSTRING_VIEW_HPP_

#include <cstddef>
#include <cstdlib>

#include <string_view>
#include <string>

namespace jau {

    /** @addtogroup StringUtils
     *
     *  @{
     */

    /**
     * String view with guaranteed null-terminated underlying storage,
     * constructible from null-terminated string literals and std::string.
     *
     * All operations are otherwise equivalent with std::string_view,
     * i.e. not including the null-byte termination.
     *
     * Composed of one std::string_view, hence it has the same memory footprint.
     */
    class cstring_view {
      public:
        using traits_type = std::string_view::traits_type;
        using value_type = std::string_view::value_type;
        using pointer = std::string_view::pointer;
        using const_pointer = std::string_view::const_pointer;
        using reference = std::string_view::reference;
        using const_reference = std::string_view::const_reference;
        using const_iterator = std::string_view::const_iterator;
        using iterator = std::string_view::iterator;
        using const_reverse_iterator = std::string_view::const_reverse_iterator;
        using reverse_iterator = std::string_view::reverse_iterator;
        using size_type = std::string_view::size_type;
        using difference_type = std::string_view::difference_type;
        static constexpr size_type npos = std::string_view::npos;

        /**
         * Binds only to compile-time string literals which always includes the terminating '\0'.
         *
         * Missing null-byte termination leads to a compile-time error.
         */
        template<std::size_t N>
        consteval cstring_view(const value_type (&str)[N]) noexcept
        : m_view(str, N - 1)
        {
            if (str[N - 1] != 0) {
                cstring_view_not_null_terminated(); // compile-time error
            }
        }

        /**
         * Default-constructed view points at a static empty string literal,
         * so that data()[size()] == '\0' holds for an empty view.
         *
         * (C++20's string_view::data() may return nullptr for an empty view;
         *  the null-terminated-array guarantee for data() only arrived in C++23.)
         */
        constexpr cstring_view() noexcept
        : m_view("", 0) // NOLINT(bugprone-string-constructor): intentional zero-length storage, null-byte terminated
        { }

        /**
         * View into a std::string, which guarantees data()[size()] == '\0'.
         *
         * The string must outlive this view.
         *
         * This compensates for the missing jau::cstring_view conversion operator inside std:string.
         */
        constexpr cstring_view(const std::string &s) noexcept
        : m_view(s.data(), s.size()) { }

        /// Deleted to avoid binding a temporary string, losing the underlying storage.
        cstring_view(const std::string &&) = delete;

        /**
         * Escape hatch for the rare case where the caller guarantees that
         * sv.data()[sv.size()] == '\0'. NOT verified — use with caution.
         */
        static constexpr cstring_view unchecked(std::string_view sv) noexcept {
            cstring_view r;
            if (!sv.empty()) {
                r.m_view = sv;
            }
            return r;
        }

        /// Guaranteed null-terminated: data()[size()] == '\0'.
        constexpr const value_type* data() const noexcept { return m_view.data(); }
        /// Guaranteed null-terminated: data()[size()] == '\0'.
        constexpr const value_type* c_str() const noexcept { return m_view.data(); }

        /// Not including the null-byte termination
        constexpr std::size_t size() const noexcept { return m_view.size(); }
        /// Not including the null-byte termination
        constexpr std::size_t length() const noexcept { return m_view.length(); }
        constexpr bool empty() const noexcept { return m_view.empty(); }

        constexpr const_iterator begin() const noexcept { return m_view.begin(); }
        constexpr const_iterator end() const noexcept { return m_view.end(); }

        value_type operator[]( size_type pos ) const noexcept { return pos < size() ? m_view[pos] : terminator; }
        value_type front() const noexcept { return m_view[0]; };
        value_type back() const noexcept { return empty() ? terminator : m_view[size()-1]; };

        /// Implicit conversion so it flows anywhere a string_view is expected.
        constexpr operator std::string_view() const noexcept { return m_view; }
        /// Explicit access to the underlying string_view, mostly to access specific string_view methods
        constexpr const std::string_view &view() const noexcept { return m_view; }

        /// std::string_view::substr
        constexpr std::string_view substr(size_type pos = 0, size_type count = npos) const noexcept {
            if (pos >= size() || pos+count > size()) {
                return std::string_view("", 0); // NOLINT(bugprone-string-constructor): intentional zero-length storage, null-byte terminated
            }
            return m_view.substr(pos, count);
        }

        // direct constexpr noexcept string_view mappings ...

        constexpr bool starts_with( std::string_view sv ) const noexcept { return m_view.starts_with(sv); }
        constexpr bool starts_with( value_type ch ) const noexcept { return m_view.starts_with(ch); }
        constexpr bool ends_with( std::string_view sv ) const noexcept { return m_view.ends_with(sv); }
        constexpr bool ends_with( value_type ch ) const noexcept { return m_view.ends_with(ch); }

        constexpr size_type find( std::string_view v, size_type pos = 0 ) const noexcept { return m_view.find(v, pos); }
        constexpr size_type find( value_type ch, size_type pos = 0 ) const noexcept { return m_view.find(ch, pos); }
        constexpr bool contains( std::string_view sv ) const noexcept { return npos != m_view.find(sv); }
        constexpr bool contains( value_type ch ) const noexcept { return npos != m_view.find(ch); }

        constexpr size_type rfind( std::string_view v, size_type pos = 0 ) const noexcept { return m_view.rfind(v, pos); }
        constexpr size_type rfind( value_type ch, size_type pos = 0 ) const noexcept { return m_view.rfind(ch, pos); }

        constexpr int compare( std::string_view v ) const noexcept { return m_view.compare(v); }
        constexpr int compare( cstring_view v ) const noexcept { return m_view.compare(v.m_view); }

        /// Free friend equality operator cstring_view == cstring_view, wins for all string/string_view/cstring_view combinations
        friend constexpr bool operator==(cstring_view a, cstring_view b) noexcept { return a.m_view == b.m_view; }
        /// Free friend equality operator cstring_view == `const char*`
        friend constexpr bool operator==(cstring_view a, const char* b) noexcept { return a.m_view == std::string_view(b); }
        /// Free friend equality operator `const char*` == cstring_view
        friend constexpr bool operator==(const char* a, cstring_view b) noexcept { return std::string_view(a) == b.m_view; }

      private:
        std::string_view m_view;

        /// compile-time error: Call during constant evaluation is ill-formed (not constexpr)
        [[noreturn]] static void cstring_view_not_null_terminated() {
            std::abort(); // std::terminate() would be fine too (C++23?)
        }

        static constexpr const value_type terminator = value_type(0); // null-byte terminator
    };

    static_assert(sizeof(cstring_view) == sizeof(std::string_view));

    /**@}*/

}  // namespace jau

/** \example test_cstring_view01.cpp
 * This C++ unit test validating jau::cstring_view with compile- and runtime-tests.
 */

#endif  // #define JAU_CSTRING_VIEW_HPP_
