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

#ifndef JAU_VALIDITY_HPP_
#define JAU_VALIDITY_HPP_

#include <jau/type_info.hpp>
#include <jau/debug.hpp>

namespace jau {
    /**
     * CRTP Template specifying the lifecycle of an instance isValid()
     * and providing CTTI information via classType().
     *
     * After successful construction or data-retrieval, isValid() shall return true,
     * otherwise false.
     *
     * invalidate() may be called to clear all data and the valid-flag,
     * calling optional invalidate_impl() override to allow clearing implementation data.
     *
     * This pattern allows tracing validity of instances w/o nullptr or exceptions,
     * while allowing to release data.
     */
    template <class _Self>
    class Validity {
      public:
        typedef _Self           Type;
        typedef Validity<Type>  ValidityType;

      private:
        bool m_valid = false;

      protected:
        /// Logging of instance invalidation
        constexpr virtual void invalidate_log(std::string_view msg) noexcept {
            jau_DBG_PRINT("Invalidate: %s: %s", classType().name(), msg);
        }

        /// sets the instance valid and returns true
        constexpr bool setValid() noexcept { m_valid = true; return true; }

        /// Implementation of instance invalidation, i.e. clear all data and valid-flag
        constexpr virtual void invalidate_impl() noexcept { }

      public:
        constexpr Validity() noexcept = default;                // NOLINT(bugprone-crtp-constructor-accessibility): We want to keep private private for sub-class
        constexpr virtual ~Validity() noexcept = default;

        Validity(const Validity &) = default;                   // NOLINT(bugprone-crtp-constructor-accessibility): dito
        Validity &operator=(const Validity &) = default;
        Validity(Validity &&) noexcept = default;               // NOLINT(bugprone-crtp-constructor-accessibility): dito
        Validity &operator=(Validity &&) noexcept = default;

        /// Invalidates instance w/ optional logging, i.e. clear all data and valid-flag and returns false
        constexpr bool invalidate(std::string_view msg = "no message") noexcept {
            invalidate_log(msg);
            m_valid = false;
            invalidate_impl();
            return false;
        }

        /// Returns true if instance is valid
        constexpr bool isValid() const noexcept { return m_valid; }

        /// Returns true if instance is valid
        explicit constexpr operator bool() const noexcept { return isValid(); }

        /// Returns jau::type_info, compile time type information (CTTI)
        constexpr virtual jau::type_info classType() const noexcept { return jau::make_ctti<Type>(); }

        /// Returns a string representation of this Object.
        virtual std::string toString() const noexcept {
            std::string sb;
            jau::reserve_string(sb, jau::cfmt::default_string_capacity + 1);
            jau_append_string(sb, "%s{valid %s}", classType(), isValid());
            return sb;
        }
    };

    template <class _Self>
    inline std::ostream & operator << (std::ostream &out, const Validity<_Self> &v) {
        out << v.toString();
        return out;
    }


} // namespace jau

#endif // JAU_VALIDITY_HPP_
