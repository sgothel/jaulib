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
#include <cassert>
#include <cstring>

#include <jau/validity.hpp>

#include <jau/test/catch2_ext.hpp>

namespace jautest {
    class EmptyShell : public jau::Validity<EmptyShell> // NOLINT(misc-use-internal-linkage): We need a clean name for testing
    {
        public:
          using ValidityType::classType;
          using ValidityType::setValid;
    };
}

TEST_CASE( "Validity Type Test 00", "[ctti][validity]" ) {
    {
        jautest::EmptyShell v;
        jau_fprintf(stderr, "01.a: %s\n", v);
        REQUIRE_FALSE(v);
        if (v) {
            REQUIRE(false);  // should not reach
        } else {
            REQUIRE(true);
        }
        v.setValid();
        REQUIRE(v);
        if (v) {
            REQUIRE(true);
        } else {
            REQUIRE(false); // should not reach
        }
        jau_fprintf(stderr, "01.b: %s\n", v);
        REQUIRE("jautest::EmptyShell" == v.classType().name());
    }
    {
        // Invalid CRTP usage: bugprone-crtp-constructor-accessibility
        // We can't change valid here - good!
        jau::Validity<int> v;
        jau_fprintf(stderr, "02.a: %s\n", v);
        REQUIRE_FALSE(v);
        if (v) {
            REQUIRE(false);  // should not reach
        } else {
            REQUIRE(true);
        }
        REQUIRE("int" == v.classType().name());
    }
}
