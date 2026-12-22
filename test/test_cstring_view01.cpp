/**
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2026 Gothel Software e.K.
 *
 * ***
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this
 * file, You can obtain one at https://opensource.org/license/mit/.
 *
 */
#include <sys/types.h>
#include <cassert>
#include <cstdio>
#include <cstring>

#include <jau/cstring_view.hpp>
#include <jau/string_util.hpp>

#include <jau/test/catch2_ext.hpp>

TEST_CASE("jau::cstring_view compile-time", "[jau][jau::cstring_view]") {
    {
        static_assert(sizeof(jau::cstring_view) == sizeof(std::string_view));
        static_assert(jau::cstring_view().data() != nullptr);
        static_assert(jau::cstring_view().data()[0] == '\0');
        static_assert(jau::cstring_view().empty());

        static_assert(jau::cstring_view::unchecked(std::string_view()).data() != nullptr);
        static_assert(jau::cstring_view::unchecked(std::string_view()).data()[0] == '\0');
        static_assert(jau::cstring_view::unchecked(std::string_view{ nullptr, 0 }).empty());

        // C++20-specific corner case: Empty view with non-null but unguaranteed-terminated data.
        static_assert(jau::cstring_view::unchecked(std::string_view(nullptr, 0)).data() != nullptr);
        static_assert(jau::cstring_view::unchecked(std::string_view(nullptr, 0)).data()[0] == '\0');
        static_assert(jau::cstring_view::unchecked(std::string_view(nullptr, 0)).empty());

        // OK:
        [[maybe_unused]] constexpr jau::cstring_view some_name = "ab";
        // Compile-time error:
        // constexpr char lala2[2] = { 'a', 'b' };
        // [[maybe_unused]] constexpr jau::cstring_view lala2_view   = lala2;
    }
    {
        constexpr jau::cstring_view hello_csv1 = "Hello";
        constexpr jau::cstring_view hello_csv2 = "Hello";
        constexpr jau::cstring_view world_csv  = "World";
        static_assert(hello_csv1 == hello_csv2);
        static_assert("Hello" == hello_csv1);
        static_assert(hello_csv1 == "Hello");

        static_assert(hello_csv1 != world_csv);
        static_assert("Hello"    != world_csv);
        static_assert(world_csv  != "Hello");
    }
    {
        constexpr jau::cstring_view hello_csv = "Hello";
        constexpr jau::cstring_view world_csv = "World";
        static_assert(hello_csv == hello_csv);  // (cstring_view, cstring_view)
        static_assert(hello_csv != world_csv);  // rewritten !=
        static_assert(hello_csv == "Hello");    // (cstring_view, const char*)
        static_assert("Hello"   == hello_csv);  // (const char*, cstring_view)
        static_assert("Hello"   != world_csv);  // (const char*, cstring_view)
        static_assert(hello_csv != "World");    // rewritten !=
        static_assert("World"   != hello_csv);  // rewritten !=

        constexpr std::string_view hello_sv = hello_csv;
        static_assert(hello_csv == hello_sv);  // stdlib via ADL
        static_assert(hello_sv  == hello_csv);
        static_assert(world_csv != hello_sv);  // stdlib via ADL
        static_assert(hello_sv  != world_csv);
    }
}

static std::string s_hello = "Hello"; // NOLINT
static std::string s_world = "World"; // NOLINT
static const std::string& getHello() noexcept { return s_hello; }
static const std::string& getWorld() noexcept { return s_world; }

TEST_CASE("jau::cstring_view runtime-time", "[jau][jau::cstring_view]") {
    {
        [[maybe_unused]] std::string s1 = jau::to_string("hello");
        constexpr jau::cstring_view csv = "Hello";
        [[maybe_unused]] std::string s2 = jau::to_string(csv);
    }
    {
        constexpr jau::cstring_view hello_csv = "Hello";
        constexpr std::string_view hello_sv = "Hello";
        std::string hello_s = "Hello";

        jau::cstring_view hello_csv_sv = jau::cstring_view::unchecked(hello_sv); // know what you are doing (null-terminated storage)
        jau::cstring_view hello_csv_s(hello_s);

        CHECK("Hello" == hello_csv);
        CHECK("Hello" == hello_csv_sv);
        CHECK("Hello" == hello_csv_s);
        CHECK("World" != hello_csv);
        CHECK("World" != hello_csv_sv);
        CHECK("World" != hello_csv_s);
    }
    {
        jau::cstring_view hello_csv = "Hello";
        jau::cstring_view world_csv = "World";
        CHECK(hello_csv == hello_csv);  // (cstring_view, cstring_view)
        CHECK(hello_csv != world_csv);  // rewritten !=
        CHECK(hello_csv == "Hello");    // (cstring_view, const char*)
        CHECK("Hello"   == hello_csv);  // (const char*, cstring_view)
        CHECK("Hello"   != world_csv);  // (const char*, cstring_view)
        CHECK(hello_csv != "World");    // rewritten !=
        CHECK("World"   != hello_csv);  // rewritten !=

        std::string_view hello_sv = hello_csv;
        CHECK(hello_csv == hello_sv);  // stdlib via ADL
        CHECK(hello_sv  == hello_csv);
        CHECK(world_csv != hello_sv);  // stdlib via ADL
        CHECK(hello_sv  != world_csv);
    }
    {
        constexpr jau::cstring_view hello_csv = "Hello";
        std::string hello_s = "Hello";
        std::string world_s = "World";
        CHECK(hello_csv == hello_s);  // (cstring_view, cstring_view) wins
        CHECK(hello_s   == hello_csv);
        CHECK(hello_csv != world_s);  // (cstring_view, cstring_view) wins
        CHECK(world_s   != hello_csv);
    }
    {
        constexpr jau::cstring_view hello_csv = "Hello";
        CHECK(hello_csv  == getHello()); // (cstring_view, cstring_view) wins
        CHECK(getHello() == hello_csv);
        CHECK(hello_csv  != getWorld()); // (cstring_view, cstring_view) wins
        CHECK(getWorld() != hello_csv);
    }
    {
        constexpr std::string_view sv(nullptr, 0);
        std::string s;
        constexpr jau::cstring_view csv;

        jau::cstring_view csv_sv = jau::cstring_view::unchecked(sv); // know what you are doing (null-terminated storage)
        jau::cstring_view csv_s(s);

        CHECK(csv.empty());
        CHECK(csv_sv.empty());
        CHECK(csv_s.empty());
        CHECK(csv.data() != nullptr);
        CHECK(csv_sv.data() != nullptr);
        CHECK(csv_s.data() != nullptr);
        CHECK(csv.size() == 0);
        CHECK(csv_sv.size() == 0);
        CHECK(csv_s.size() == 0);
    }
}
