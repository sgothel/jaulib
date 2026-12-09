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
#include <bit>
#include <limits>
#include <cassert>
#include <cstring>

#include <jau/cpp_lang_util.hpp>
#include <jau/test/catch2_ext.hpp>

#include <jau/int_types.hpp>
#include <jau/int_math.hpp>

using namespace jau;
using namespace jau::int_literals;

TEST_CASE( "Int Math Test 00", "[sign][arithmetic][math]" ) {
    REQUIRE(  1 == jau::sign( 1) );
    REQUIRE(  0 == jau::sign( 0) );
    REQUIRE( -1 == jau::sign(-1) );
    REQUIRE(  1 == jau::sign( 1_i64) );
    REQUIRE(  0 == jau::sign( 0_i64) );
    REQUIRE( -1 == jau::sign(-1_i64) );
    REQUIRE(  1 == jau::sign( 1_u64) );
    REQUIRE(  0 == jau::sign( 0_u64) );

    REQUIRE(  1 == jau::sign( std::numeric_limits<uint64_t>::max() ) );
    REQUIRE(  1 == jau::sign( std::numeric_limits<int64_t>::max() ) );
    REQUIRE( -1 == jau::sign( std::numeric_limits<int64_t>::min() ) );
}
TEST_CASE( "Int Math Test 01", "[round][align][arithmetic][math]" ) {
    {
        REQUIRE(  0_u32 == jau::round_up( 0_u32, 1_u32) );
        REQUIRE(  1_u32 == jau::round_up( 1_u32, 1_u32) );
        REQUIRE(  2_u32 == jau::round_up( 2_u32, 1_u32) );

        REQUIRE(  0_u32 == jau::round_up( 0_u32, 8_u32) );
        REQUIRE(  8_u32 == jau::round_up( 1_u32, 8_u32) );
        REQUIRE(  8_u32 == jau::round_up( 7_u32, 8_u32) );
        REQUIRE(  8_u32 == jau::round_up( 8_u32, 8_u32) );
        REQUIRE( 16_u32 == jau::round_up( 9_u32, 8_u32) );
    }
    {
        REQUIRE(  0_u32 == jau::round_down( 0_u32, 1_u32) );
        REQUIRE(  1_u32 == jau::round_down( 1_u32, 1_u32) );
        REQUIRE(  2_u32 == jau::round_down( 2_u32, 1_u32) );

        REQUIRE(  0_u32 == jau::round_down( 0_u32, 8_u32) );
        REQUIRE(  0_u32 == jau::round_down( 1_u32, 8_u32) );
        REQUIRE(  0_u32 == jau::round_down( 7_u32, 8_u32) );
        REQUIRE(  8_u32 == jau::round_down( 8_u32, 8_u32) );
        REQUIRE(  8_u32 == jau::round_down( 9_u32, 8_u32) );
    }
}
TEST_CASE( "Int Math Test 02", "[abs][arithmetic][math]" ) {
    {
        // abs unsigned integral
        REQUIRE( 1_u64 == jau::abs( 1_u64) );
        REQUIRE(  std::numeric_limits<uint64_t>::max() == jau::abs( std::numeric_limits<uint64_t>::max() ) );

        // abs float
        REQUIRE( 1.0f == jau::abs( 1.0f ) );
        REQUIRE( 1.0f == jau::abs(-1.0f ) );
        REQUIRE(  std::numeric_limits<float>::max()  == jau::abs(  std::numeric_limits<float>::max() ) );
        REQUIRE(  std::numeric_limits<float>::min()  == jau::abs(  std::numeric_limits<float>::min() ) );
        REQUIRE(  std::numeric_limits<float>::max()  == jau::abs( -std::numeric_limits<float>::max() ) );
    }
    {
        // abs signed integral
        REQUIRE( 1 == jau::abs( 1) );
        REQUIRE( 1 == jau::abs(-1) );
        REQUIRE( 1 == jau::ct_abs( 1) );
        REQUIRE( 1 == jau::ct_abs(-1) );
        REQUIRE( 1_i64 == jau::abs( 1_i64) );
        REQUIRE( 1_i64 == jau::abs(-1_i64) );
        REQUIRE( 1_i64 == jau::ct_abs( 1_i64) );
        REQUIRE( 1_i64 == jau::ct_abs(-1_i64) );

        REQUIRE( std::numeric_limits<int64_t>::max()  == jau::abs( std::numeric_limits<int64_t>::max() ) );
        REQUIRE( std::numeric_limits<int64_t>::max()  == jau::abs( std::numeric_limits<int64_t>::min() ) );

        REQUIRE( std::numeric_limits<int64_t>::max()  == jau::ct_abs( std::numeric_limits<int64_t>::max() ) );
        // REQUIRE( std::numeric_limits<int64_t>::min()  == jau::ct_abs( std::numeric_limits<int64_t>::min() ) ); // UB

        REQUIRE( std::numeric_limits<int64_t>::max()  == std::abs( std::numeric_limits<int64_t>::max() ) );
        // REQUIRE( std::numeric_limits<int64_t>::max()  == std::abs( std::numeric_limits<int64_t>::min() ) ); // UB

        REQUIRE( INT32_MAX  == jau::abs( INT32_MAX ) );
        REQUIRE( INT32_MAX  == jau::abs( INT32_MAX ) );

        REQUIRE( INT32_MAX  == jau::ct_abs( INT32_MAX ) );
        // REQUIRE( INT32_MIN  == jau::ct_abs( INT32_MIN ) ); // UB

        REQUIRE( INT32_MAX  == std::abs( INT32_MAX ) );
        // REQUIRE( INT32_MAX  == std::abs( INT32_MIN ) ); // UB
    }
}

TEST_CASE( "Int Math Test 03a", "[min][max][clip][arithmetic][math]" ) {
    REQUIRE(         0  == jau::min( 0, INT32_MAX ) );
    REQUIRE( INT32_MAX  == jau::max( 0, INT32_MAX ) );
    REQUIRE( INT32_MAX-1== jau::min( INT32_MAX-1, INT32_MAX ) );
    REQUIRE( INT32_MAX  == jau::max( INT32_MAX-1, INT32_MAX ) );
    REQUIRE( INT32_MIN  == jau::min( 0, INT32_MIN ) );
    REQUIRE(         0  == jau::max( 0, INT32_MIN ) );
    REQUIRE( INT32_MIN  == jau::min( INT32_MIN+1, INT32_MIN ) );
    REQUIRE( INT32_MIN+1== jau::max( INT32_MIN+1, INT32_MIN ) );
    REQUIRE(         0  == jau::clamp( 0, -10, 10 ) );
    REQUIRE(       -10  == jau::clamp( INT32_MIN, -10, 10 ) );
    REQUIRE(        10  == jau::clamp( INT32_MAX, -10, 10 ) );
}

TEST_CASE( "Int Math Test 03b", "[ct_min][ct_max][clip2][arithmetic][math]" ) {
    REQUIRE(         0  == jau::ct_min( 0, INT32_MAX ) );
    REQUIRE( INT32_MAX  == jau::ct_max( 0, INT32_MAX ) );
    REQUIRE( INT32_MAX-1== jau::ct_min( INT32_MAX-1, INT32_MAX ) );
    REQUIRE( INT32_MAX  == jau::ct_max( INT32_MAX-1, INT32_MAX ) );
    REQUIRE( INT32_MIN+1  == jau::ct_min( 0, INT32_MIN+1 ) ); // limitation: `MIN <= x - y <= MAX`
    REQUIRE(         0  == jau::ct_max( 0, INT32_MIN+1 ) );   // limitation: `MIN <= x - y <= MAX`
    REQUIRE( INT32_MIN  == jau::ct_min( INT32_MIN+1, INT32_MIN ) );
    REQUIRE( INT32_MIN+1== jau::ct_max( INT32_MIN+1, INT32_MIN ) );
    REQUIRE(         0  == jau::ct_clamp( 0, -10, 10 ) );
    REQUIRE(       -10  == jau::ct_clamp( INT32_MIN+11, -10, 10 ) ); // limitation: `MIN <= x - y <= MAX`
    REQUIRE(        10  == jau::ct_clamp( INT32_MAX-11, -10, 10 ) ); // limitation: `MIN <= x - y <= MAX`
}


TEST_CASE( "Int Math Test 10", "[bits][arithmetic][math]" ) {
    {
        REQUIRE(  0b0000000000000000U == ct_masked_merge( 0b0000000000000000U, 0b0000000000000000U, 0b0000000000000000U ) );
        REQUIRE(  0b1100000000000011U == ct_masked_merge( 0b1111111100000000U, 0b1100000000000000U, 0b0000000000000011U ) );
        REQUIRE(               64_u32 == ct_masked_merge( 0b1111111111111111U,              64_u32, 256_u32 ) );
        REQUIRE(              256_u32 == ct_masked_merge( 0b0000000000000000U,              64_u32, 256_u32 ) );
    }
    {
        REQUIRE( true == is_power_of_2(  2_u32 ) );
        REQUIRE( true == is_power_of_2(  4_u32 ) );
        REQUIRE( true == is_power_of_2( 64_u32 ) );
    }
    {
        if( is_cxx20() ) {
            REQUIRE( 1u == std::bit_ceil(0u) );
            REQUIRE( 1u == std::bit_ceil(1u) );
            REQUIRE( 2u == std::bit_ceil(2u) );
            REQUIRE( 4u == std::bit_ceil(3u) );
            REQUIRE(64u == std::bit_ceil(63u) );
        }
        REQUIRE( 1 == bit_ceil(0_u32) );
        REQUIRE( 1 == bit_ceil(1_u32) );
        REQUIRE( 2 == bit_ceil(2_u32) );
        REQUIRE( 4 == bit_ceil(3_u32) );
        REQUIRE(64 == bit_ceil(63_u32) );
    }
    {
        REQUIRE(  0 == ct_bit_count( 0b00000000000000000000000000000000UL ) );
        REQUIRE(  1 == ct_bit_count( 0b00000000000000000000000000000001UL ) );
        REQUIRE(  1 == ct_bit_count( 0b10000000000000000000000000000000UL ) );
        REQUIRE( 16 == ct_bit_count( 0b10101010101010101010101010101010UL ) );
        REQUIRE( 16 == ct_bit_count( 0b01010101010101010101010101010101UL ) );
        REQUIRE( 32 == ct_bit_count( 0b11111111111111111111111111111111UL ) );

        REQUIRE(  0 == bit_count( 0b00000000000000000000000000000000UL ) );
        REQUIRE(  1 == bit_count( 0b00000000000000000000000000000001UL ) );
        REQUIRE(  1 == bit_count( 0b10000000000000000000000000000000UL ) );
        REQUIRE( 16 == bit_count( 0b10101010101010101010101010101010UL ) );
        REQUIRE( 16 == bit_count( 0b01010101010101010101010101010101UL ) );
        REQUIRE( 32 == bit_count( 0b11111111111111111111111111111111UL ) );
    }
    {
        REQUIRE( 0 == high_bit( 0b00000000U ) );
        REQUIRE( 1 == high_bit( 0b00000001U ) );
        REQUIRE( 2 == high_bit( 0b00000010U ) );
        REQUIRE( 2 == high_bit( 0b00000011U ) );
        REQUIRE( 8 == high_bit( 0b11000011U ) );

        REQUIRE( 64 == high_bit( 0b1100001111000011110000111100001111000011110000111100001111000011UL ) );
    }
}
TEST_CASE( "Int Math Test 20", "[add][sub][overflow][arithmetic][math]" ) {
    {
        {
            {
                uint64_t a = 1, b = 2, r;
                REQUIRE( false == jau::add_overflow(a, b, r) );
                REQUIRE( a + b == r );
            }
            {
                uint64_t a = std::numeric_limits<uint64_t>::max()-2, b = 2, r;
                REQUIRE( false == jau::add_overflow(a, b, r) );
                REQUIRE( a + b == r );
            }
            {
                uint64_t a = std::numeric_limits<uint64_t>::max(), b = 2, r;
                REQUIRE( true == jau::add_overflow(a, b, r) );
            }
        }
        {
            {
                uint64_t a = 2, b = 1, r;
                REQUIRE( false == jau::sub_overflow(a, b, r) );
                REQUIRE( a - b == r );
            }
            {
                uint64_t a = std::numeric_limits<uint64_t>::min()+2, b = 2, r;
                REQUIRE( false == jau::sub_overflow(a, b, r) );
                REQUIRE( a - b == r );
            }
            {
                uint64_t a = 1, b = 2, r;
                REQUIRE( true == jau::sub_overflow(a, b, r) );
            }
            {
                uint64_t a = std::numeric_limits<uint64_t>::min(), b = 2, r;
                REQUIRE( true == jau::sub_overflow(a, b, r) );
            }
        }
    }
    {
        {
            {
                int64_t a = 1, b = 2, r;
                REQUIRE( false == jau::add_overflow(a, b, r) );
                REQUIRE( a + b == r );
            }
            {
                int64_t a = std::numeric_limits<int64_t>::max()-2, b = 2, r;
                REQUIRE( false == jau::add_overflow(a, b, r) );
                REQUIRE( a + b == r );
            }
            {
                int64_t a = std::numeric_limits<int64_t>::max(), b = 2, r;
                REQUIRE( true == jau::add_overflow(a, b, r) );
            }
        }
        {
            {
                int64_t a = 2, b = 1, r;
                REQUIRE( false == jau::sub_overflow(a, b, r) );
                REQUIRE( a - b == r );
            }
            {
                int64_t a = std::numeric_limits<int64_t>::min()+2, b = 2, r;
                REQUIRE( false == jau::sub_overflow(a, b, r) );
                REQUIRE( a - b == r );
            }
            {
                int64_t a = 1, b = 2, r;
                REQUIRE( false == jau::sub_overflow(a, b, r) );
                REQUIRE( a - b == r );
            }
            {
                uint64_t a = std::numeric_limits<uint64_t>::min(), b = 2, r;
                REQUIRE( true == jau::sub_overflow(a, b, r) );
            }
        }
    }
}
TEST_CASE( "Int Math Test 21", "[mul][overflow][arithmetic][math]" ) {
    {
        {
            uint64_t a = 1, b = 2, r;
            REQUIRE( false == jau::mul_overflow(a, b, r) );
            REQUIRE( a * b == r );
        }
        {
            uint64_t a = std::numeric_limits<uint64_t>::max()/2, b = 2, r;
            REQUIRE( false == jau::mul_overflow(a, b, r) );
            REQUIRE( a * b == r );
        }
        {
            uint64_t a = std::numeric_limits<uint64_t>::max(), b = 2, r;
            REQUIRE( true == jau::mul_overflow(a, b, r) );
        }
    }
    {
        {
            int64_t a = 1, b = 2, r;
            REQUIRE( false == jau::mul_overflow(a, b, r) );
            REQUIRE( a * b == r );
        }
        {
            int64_t a = std::numeric_limits<int64_t>::max()/2, b = 2, r;
            REQUIRE( false == jau::mul_overflow(a, b, r) );
            REQUIRE( a * b == r );
        }
        {
            int64_t a = std::numeric_limits<int64_t>::max(), b = 2, r;
            REQUIRE( true == jau::mul_overflow(a, b, r) );
        }
    }
}

constexpr static size_t log2_byteshift2(const size_t bytesize) noexcept {
    size_t bitsize = bytesize * 8, r = 0;
    while ( bitsize >>= 1 ) {
        ++r;
    }
    return r;
}

TEST_CASE("Int Math Test 22", "[log2,log2_byteshift][arithmetic][math]") {
    for(size_t bytesz = 1; bytesz < 4096; bytesz<<=1) {
        size_t bitsz = bytesz*8;
        size_t l2f = (size_t)std::log2(bitsz);
        size_t l2i = jau::log2i(bitsz);
        size_t bits = std::bit_width(bitsz);
        size_t shift1 = jau::log2_byteshift(bytesz);
        size_t shift2 = log2_byteshift2(bytesz);
        fprintf(stderr, "bytesz %zu, bitsz %zu: log2(std %zu, jau %zu), bits %zu, shift[1 %zu, 2 %zu]\n",
            bytesz, bitsz, l2f, l2i, bits, shift1, shift2);
        REQUIRE( l2f == l2i );
        REQUIRE( l2i+1 == bits );
        REQUIRE( l2i == shift1 );
        REQUIRE( l2i == shift2 );
    }
    // log2i tests
    REQUIRE(3 == jau::log2i(8_u32));
    REQUIRE(2 == jau::log2i(4_u32));
    REQUIRE(1 == jau::log2i(2_u32));
    REQUIRE(0 == jau::log2i(1_u32));
    REQUIRE(std::numeric_limits<unsigned int>::max() == jau::log2i(0_u32));
    for(uint32_t v=0; v<=512; ++v) {
        // jau_fprintf(stderr, "XXX %u = %#bu = log2i %u, bits %d\n", v, v, jau::log2i(v), std::bit_width(v));
        REQUIRE(jau::log2i(v)+1U == (unsigned)std::bit_width(v));
    }

    // non-power2 tests
    REQUIRE(0 == jau::log2_byteshift(0));
    REQUIRE(0 == jau::log2_byteshift(3));
    REQUIRE(0 == jau::log2_byteshift(65));
    REQUIRE(0 == jau::log2_byteshift(257));
    REQUIRE(0 == jau::log2_byteshift(256+8));
}

// max_digits10: double: 17, float 9
// dec: 20: 18446744073709551615 (0xffffffffffffffff)
// dec: 26: 18'446'744'073'709'551'615 (0xffff'ffff'ffff'ffff)
// oct: 22: 1777777777777777777777
// oct: 27: 17'7777'7777'7777'7777'7777
// bin: 64: 1111111111111111111111111111111111111111111111111111111111111111
// bin: 79: 1111'1111'1111'1111'1111'1111'1111'1111'1111'1111'1111'1111'1111'1111'1111'1111

#if 0
static constexpr size_t a0 = std::numeric_limits<uint64_t>::max();
static constexpr size_t a1 = std::numeric_limits<uint64_t>::digits;
static constexpr size_t a2 = std::numeric_limits<uint64_t>::digits10;
static constexpr size_t a3 = std::numeric_limits<uint64_t>::max_digits10;
static constexpr size_t a5 = jau::digits10(std::numeric_limits<uint64_t>::max());

// -9223372036854775808 (0x8000000000000000)
static constexpr int64_t b0 = std::numeric_limits<int64_t>::min();
static constexpr size_t b5 = jau::digits10(std::numeric_limits<int64_t>::min());

// -9223372036854775808 (0x8000000000000000)
//  9223372036854775807
// 20
static constexpr int64_t b0 = std::numeric_limits<int64_t>::min();
static constexpr size_t b5 = jau::digits10(std::numeric_limits<int64_t>::min());

static constexpr int64_t b0 = std::numeric_limits<int64_t>::min();
static constexpr int64_t b1 = std::numeric_limits<int64_t>::max();
#endif

TEST_CASE("Int Math Test 31", "[digits][arithmetic][math]") {
    REQUIRE(std::numeric_limits<uint64_t>::digits10+1 == jau::digits(std::numeric_limits<uint64_t>::max(), 10));
    REQUIRE(std::numeric_limits< int64_t>::digits10+1 == jau::digits(std::numeric_limits< int64_t>::max(), 10));
    REQUIRE(std::numeric_limits< int64_t>::digits10+2 == jau::digits(std::numeric_limits< int64_t>::min(), 10));
}

static_assert(std::numeric_limits<uint64_t>::digits10+1 == jau::digits10(std::numeric_limits<uint64_t>::max()));
static_assert(std::numeric_limits< int64_t>::digits10+1 == jau::digits10(std::numeric_limits< int64_t>::max()));
static_assert(std::numeric_limits< int64_t>::digits10+2 == jau::digits10(std::numeric_limits< int64_t>::min()));

static_assert(std::numeric_limits<uint64_t>::digits10+1 == jau::digits(std::numeric_limits<uint64_t>::max(), 10));
static_assert(std::numeric_limits< int64_t>::digits10+1 == jau::digits(std::numeric_limits< int64_t>::max(), 10));
static_assert(std::numeric_limits< int64_t>::digits10+2 == jau::digits(std::numeric_limits< int64_t>::min(), 10));
