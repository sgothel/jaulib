/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright (c) 2021-2026 Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this file,
 * you can obtain one at https://opensource.org/license/mit/.
 */
#include <algorithm>
#include <cassert>
#include <cstring>

#include <jau/basic_types.hpp>
#include <jau/byte_util.hpp>
#include <jau/cpp_lang_util.hpp>
#include <jau/debug.hpp>
#include <jau/int_types.hpp>
#include <jau/string_util.hpp>
#include <jau/string_cfmt.hpp>
#include <jau/type_cue.hpp>

#include <jau/test/catch2_ext.hpp>

extern "C" {
    // to test jau::endian_t::native against BYTE_ORDER macro
    #ifndef BYTE_ORDER
        #include <endian.h>
    #endif
}

static constexpr inline bool VERBOSE = false;

using namespace jau::int_literals;

/**
 * Test private impl namespace
 */
namespace test_impl {
    template<class Dummy_type>
    constexpr static bool isLittleEndian2_impl(std::enable_if_t<jau::has_endian_little_v<Dummy_type>, bool> = true) noexcept {
        return true;
    }

    template<class Dummy_type>
    constexpr static bool isLittleEndian2_impl(std::enable_if_t<!jau::has_endian_little_v<Dummy_type>, bool> = true) noexcept {
        return false;
    }
}  // namespace test_impl

/**
 * Just demonstrating usage of our type-traits
 * in a convenient API manner w/o requiring to add the dummy template type.
 */
constexpr static bool isLittleEndian2() noexcept {
    return test_impl::isLittleEndian2_impl<bool>();
}


TEST_CASE( "Endianess Test 00", "[endian]" ) {
    jau_fprintf_td(stderr, "********************************************************************************\n");
    jau_fprintf_td(stderr, "is_builtin_bit_cast_available: %d\n", jau::has_builtin_bit_cast());
    jau_fprintf_td(stderr, "endian: %s\n", jau::to_string(jau::endian_t::native));
    jau_fprintf_td(stderr, "********************************************************************************\n");

    const bool cpp_is_little =
        #if BYTE_ORDER == LITTLE_ENDIAN
            true;
        #else
            false;
        #endif
    const bool cpp_is_big =
        #if BYTE_ORDER == BIG_ENDIAN
            true;
        #else
            false;
        #endif
    const bool is_little = jau::endian_t::little == jau::endian_t::native;
    const bool is_big = jau::endian_t::big == jau::endian_t::native;
    REQUIRE( cpp_is_little == is_little );
    REQUIRE( cpp_is_little == jau::is_little_endian() );
    REQUIRE( cpp_is_big == is_big );
    REQUIRE( is_little == isLittleEndian2());
}

static std::string f( uint8_t v) { return "uint8_t, "+std::to_string(sizeof(v))+" bytes";}
static std::string f(  int8_t v) { return "int8_t, "+std::to_string(sizeof(v))+" bytes";}
static std::string f( char8_t v) { return "char8_t, "+std::to_string(sizeof(v))+" bytes";}
static std::string f( char v) { return "char, "+std::to_string(sizeof(v))+" bytes";}
// static std::string f( unsigned char v) { return "unsigned char, "+std::to_string(sizeof(v))+" bytes";}

static std::string f(uint16_t v) { return "uint16_t, "+std::to_string(sizeof(v))+" bytes";}
static std::string f( int16_t v) { return "int16_t, "+std::to_string(sizeof(v))+" bytes";}

static std::string f(uint32_t v) { return "uint32_t, "+std::to_string(sizeof(v))+" bytes";}
static std::string f( int32_t v) { return "int32_t, "+std::to_string(sizeof(v))+" bytes";}
static std::string f(unsigned long long int v) { return "unsigned long long int, "+std::to_string(sizeof(v))+" bytes";}
static std::string f(unsigned long int v) { return "unsigned long int, "+std::to_string(sizeof(v))+" bytes";}
// static std::string f(uint64_t v) { return "uint64_t, "+std::to_string(sizeof(v))+" bytes";}
// static std::string f( int64_t v) { return "int64_t, "+std::to_string(sizeof(v))+" bytes";}
static std::string f(long long int v) { return "long long int, "+std::to_string(sizeof(v))+" bytes";}
static std::string f(long int v) { return "long int, "+std::to_string(sizeof(v))+" bytes";}

template<typename T>
static void print_typeinfo(int line, const std::string& tname, const jau::TypeTraitGroup verbosity=jau::TypeTraitGroup::NONE) {
    constexpr jau::type_info t = jau::make_ctti<T>();
    std::cerr << tname << " @ " << line << "\n";
    std::cerr << "- ctti: " << t.toString() << "\n";
    jau::type_cue<T>::fprint(stderr, tname, verbosity);
    std::cerr << "------------------------------------------------------------------------------\n";
}

TEST_CASE( "Type Test 01", "[bytesize]" ) {
    jau::TypeTraitGroup verbosity = jau::TypeTraitGroup::TYPE_PROPERTIES; // | jau::TypeTraitGroup::PRIMARY_TYPE_CAT; // jau::TypeTraitGroup::ALL;
    print_typeinfo<char>(__LINE__, "char", verbosity);
    print_typeinfo<unsigned char>(__LINE__, "unsigned char", verbosity);
    print_typeinfo<int8_t>(__LINE__, "int8_t", verbosity);
    print_typeinfo<uint8_t>(__LINE__, "uint8_t", verbosity);
    print_typeinfo<char8_t>(__LINE__, "char8_t", verbosity);
    print_typeinfo<char16_t>(__LINE__, "char16_t", verbosity);
    print_typeinfo<char32_t>(__LINE__, "char32_t", verbosity);
}

TEST_CASE( "Type Test 02", "[wordsize]" ) {
    /**
     * wasm 32bit
     * - int: 32-bit, int32_t
     * - long: 32-bit, intptr_t, ssize_t
     * - long long: 64-bit, int64_t
     *
     * unix 64bit (LP64)
     * - int: 32-bit, int32_t
     * - long: 64-bit, long long, uint64_t, intptr_t, ssize_t
     *
     * Remark:
     *
     *  Complete integral overload w/o ambiguity can only be achieved via
     *  template concept types in byte_util.hpp.
     *
     *  Example:
     *  - A: wasm 32-bit
     *    - int32_t  -> 32-bit, int
     *    - int64_t  -> 64-bit, long long
     *    - long     -> 32-bit
     *    - intptr_t -> 32-bit, long
     *
     *  - B: unix 64-bit
     *    - int32_t  -> 32-bit, int
     *    - int64_t  -> 64-bit, long
     *    - long     -> 64-bit
     *    - intptr_t -> 64-bit, long
     *
     *  Overloading w/ concrete types can't cover all cases
     *  using sized types like `int32_t`, `int64_t`, ..
     *
     *  On wasm-32bit `intptr_t` is `long`,
     *  which is not mapped since `int32_t` is `int`.
     *
     *  On unix-64bit `intptr_t` is `long`,
     *  which is mapped as `int64_t`.
     *
     *  Hence a concrete overload for `intptr_t` or better `long`
     *  would end up ambiguous on unix-64bit.
     *
     *  Solution is to use template concepts for signed and unsigned integrals.
     */
    print_typeinfo<int>(__LINE__, "int");
    print_typeinfo<long>(__LINE__, "long");
    print_typeinfo<long long>(__LINE__, "long long");
    print_typeinfo<int32_t>(__LINE__, "int32_t");
    print_typeinfo<int64_t>(__LINE__, "int64_t");
    print_typeinfo<intptr_t>(__LINE__, "intptr_t");
    print_typeinfo<ssize_t>(__LINE__, "ssize_t");

    print_typeinfo<unsigned int>(__LINE__, "unsigned int");
    print_typeinfo<unsigned long>(__LINE__, "unsigned long");
    print_typeinfo<unsigned long long>(__LINE__, "unsigned long long");
    print_typeinfo<uint32_t>(__LINE__, "uint32_t");
    print_typeinfo<uint64_t>(__LINE__, "uint64_t");
    print_typeinfo<uintptr_t>(__LINE__, "uintptr_t");
    print_typeinfo<size_t>(__LINE__, "size_t");

    print_typeinfo<float>(__LINE__, "float");
    print_typeinfo<jau::float32_t>(__LINE__, "float32_t");
    print_typeinfo<double>(__LINE__, "double");
    print_typeinfo<jau::float64_t>(__LINE__, "float64_t");
}

TEST_CASE( "Type Overload Test 03", "[wordsize]" ) {
    char v_c = 'a';
    unsigned char v_uc = 'a';
    int8_t v_i8 = 'a';
    uint8_t v_u8 = 'a';
    char8_t v_c8 = 'a';

    int16_t v_i16 = 42;
    uint16_t v_u16 = 42;

    unsigned v_u = 17;
    int v_i = 17;
    unsigned long v_ul = 42;
    long v_l = 42;
    unsigned long long v_ull = 42;
    long long v_ll = 42;

    uint32_t v_u32 = 9;
    int32_t v_i32 = 9;
    uint64_t v_u64 = 135;
    int64_t v_i64 = 135;
    jau::nsize_t v_jau_n = 22;
    jau::snsize_t v_jau_sn = 23;
    size_t v_sz = 11;
    ssize_t v_ssz = 12;

    static_assert(sizeof(uint64_t) == sizeof(unsigned long) || sizeof(uint32_t) == sizeof(unsigned long));
    static_assert(sizeof(uint64_t) == sizeof(jau::nsize_t) || sizeof(uint32_t) == sizeof(jau::nsize_t));

    std::cout << "- unsigned char     : " << f(v_uc) << "\n"
              << "- char              : " << f(v_c) << "\n"
              << "- int8_t            : " << f(v_i8) << "\n"
              << "- uint8_t           : " << f(v_u8) << "\n"
              << "- char8_t           : " << f(v_c8) << "\n\n"

              << "- int16_t           : " << f(v_i16) << "\n"
              << "- uint16_t          : " << f(v_u16) << "\n\n"

              << "- unsigned          : " << f(v_u) << "\n"
              << "- int               : " << f(v_i) << "\n"
              << "- unsigned long     : "<< f(v_ul) << "\n"
              << "- long              : "<< f(v_l) << "\n"
              << "- unsigned long long: "<< f(v_ull) << "\n"
              << "- long long         : "<< f(v_ll) << "\n\n"

              << "- uint32_t          : " << f(v_u32) << "\n"
              << "-  int32_t          : " << f(v_i32) << "\n"
              << "- uint64_t          : " << f(v_u64) << "\n"
              << "-  int64_t          : " << f(v_i64) << "\n"
              << "- jau::nsize_t      : " << f(v_jau_n) << "\n"
              << "- jau::snsize_t     : " << f(v_jau_sn) << "\n"
              << "- size_t            : " << f(v_sz) << "\n"
              << "- ssize_t           : " << f(v_ssz) << "\n"
              << "\n";
}

template<typename Value_type>
static void print(const Value_type a) {
    const uint8_t *pa = reinterpret_cast<const uint8_t *>(&a);
    for ( std::size_t i = 0; i < sizeof(Value_type); i++ ) {
        fprintf(stderr, "a[%zu] 0x%X, ", i, pa[i]);
    }
}

template<typename Value_type>
static bool compare_values(const Value_type a, const Value_type b) {
    const uint8_t *pa = reinterpret_cast<const uint8_t *>(&a);
    const uint8_t *pb = reinterpret_cast<const uint8_t *>(&b);
    bool res = true;
    for ( std::size_t i = 0; i < sizeof(Value_type) && res; i++ ) {
        res = pa[i] == pb[i];
        if ( !res ) {
            fprintf(stderr, "pa[%zu] 0x%X != pb[%zu] 0x%X\n", i, pa[i], i, pb[i]);
        }
    }
    return res;
}

template<typename Value_type>
static void test_byteorder(const Value_type v_cpu,
                           const Value_type v_le,
                           const Value_type v_be)
{
    if( VERBOSE ) {
        fprintf(stderr, "test_byteorder: sizeof %zu; platform littleEndian %d", sizeof(Value_type), jau::is_little_endian());
        fprintf(stderr, "\ncpu: %s: ", jau::toHexString(v_cpu).c_str()); print(v_cpu);
        fprintf(stderr, "\nle_: %s: ", jau::toHexString(v_le).c_str()); print(v_le);
        fprintf(stderr, "\nbe_: %s: ", jau::toHexString(v_be).c_str()); print(v_be);
        fprintf(stderr, "\n");
    }
    {
        Value_type r1_le = jau::bswap(v_be);
        REQUIRE( r1_le == v_le );
        Value_type r1_be = jau::bswap(v_le);
        REQUIRE( r1_be == v_be );
    }
    {
        #if BYTE_ORDER == LITTLE_ENDIAN
            REQUIRE( compare_values(v_le, v_cpu) == true );
            Value_type r1_cpu = jau::bswap(v_be);
            REQUIRE( r1_cpu == v_cpu );
        #else
            REQUIRE( compare(v_be, v_cpu) == true );
            Value_type r1_cpu = jau::bswap(v_le);
            REQUIRE( r1_cpu == v_cpu );
        #endif
    }
    {
        Value_type r1_cpu = jau::le_to_cpu(v_le);
        Value_type r2_cpu = jau::be_to_cpu(v_be);
        REQUIRE( r1_cpu == v_cpu );
        REQUIRE( r2_cpu == v_cpu );
    }
    {
        Value_type r1_le = jau::cpu_to_le(v_cpu);
        Value_type r2_be = jau::cpu_to_be(v_cpu);
        REQUIRE( r1_le == v_le );
        REQUIRE( r2_be == v_be );
    }
}

static uint16_t composeU16(const uint8_t n1, const uint8_t n2) {
    uint16_t dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    p_dest[0] = n1;
    p_dest[1] = n2;
    return dest;
}
static int16_t composeI16(const uint8_t n1, const uint8_t n2) {
    int16_t dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    p_dest[0] = n1;
    p_dest[1] = n2;
    return dest;
}
static uint32_t composeU32(const uint8_t n1, const uint8_t n2, const uint8_t n3, const uint8_t n4) {
    uint32_t dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    p_dest[0] = n1;
    p_dest[1] = n2;
    p_dest[2] = n3;
    p_dest[3] = n4;
    return dest;
}
static int32_t composeI32(const uint8_t n1, const uint8_t n2, const uint8_t n3, const uint8_t n4) {
    int32_t dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    p_dest[0] = n1;
    p_dest[1] = n2;
    p_dest[2] = n3;
    p_dest[3] = n4;
    return dest;
}
static uint64_t composeU64(const uint8_t n1, const uint8_t n2, const uint8_t n3, const uint8_t n4,
                           const uint8_t n5, const uint8_t n6, const uint8_t n7, const uint8_t n8) {
    uint64_t dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    p_dest[0] = n1;
    p_dest[1] = n2;
    p_dest[2] = n3;
    p_dest[3] = n4;
    p_dest[4] = n5;
    p_dest[5] = n6;
    p_dest[6] = n7;
    p_dest[7] = n8;
    return dest;
}
static int64_t composeI64(const uint8_t n1, const uint8_t n2, const uint8_t n3, const uint8_t n4,
                          const uint8_t n5, const uint8_t n6, const uint8_t n7, const uint8_t n8) {
    int64_t dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    p_dest[0] = n1;
    p_dest[1] = n2;
    p_dest[2] = n3;
    p_dest[3] = n4;
    p_dest[4] = n5;
    p_dest[5] = n6;
    p_dest[6] = n7;
    p_dest[7] = n8;
    return dest;
}

template<typename T>
static T composeT(jau::lb_endian_t bo,
                  [[maybe_unused]] const uint8_t n1, [[maybe_unused]] const uint8_t n2,
                  [[maybe_unused]] const uint8_t n3, [[maybe_unused]] const uint8_t n4,
                  [[maybe_unused]] const uint8_t n5, [[maybe_unused]] const uint8_t n6,
                  [[maybe_unused]] const uint8_t n7, [[maybe_unused]] const uint8_t n8)
{
    T dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    if (jau::lb_endian_t::little == bo) {
        if constexpr (sizeof(T) >= 2) {
            p_dest[0] = n1;
            p_dest[1] = n2;
        }
        if constexpr (sizeof(T) >= 4) {
            p_dest[2] = n3;
            p_dest[3] = n4;
        }
        if constexpr (sizeof(T) >= 8) {
            p_dest[4] = n5;
            p_dest[5] = n6;
            p_dest[6] = n7;
            p_dest[7] = n8;
        }
    } else {
        if constexpr (sizeof(T) == 2) {
            p_dest[0] = n2;
            p_dest[1] = n1;
        } else if constexpr (sizeof(T) == 4) {
            p_dest[0] = n4;
            p_dest[1] = n3;
            p_dest[2] = n2;
            p_dest[3] = n1;
        } else if constexpr (sizeof(T) == 8) {
            p_dest[0] = n8;
            p_dest[1] = n7;
            p_dest[2] = n6;
            p_dest[3] = n5;
            p_dest[4] = n4;
            p_dest[5] = n3;
            p_dest[6] = n2;
            p_dest[7] = n1;
        }
    }
    return dest;
}

template<typename Value_type>
static Value_type compose(const uint8_t lowest_value, const jau::lb_endian_t le_or_be) {
    Value_type dest;
    uint8_t *p_dest = reinterpret_cast<uint8_t *>(&dest);
    uint8_t byte_value = lowest_value;
    if ( jau::is_little_endian(le_or_be) ) {
        for ( size_t i = 0; i < sizeof(dest); i++, byte_value++ ) {
            p_dest[i] = byte_value;
        }
    } else {
        for ( ssize_t i = sizeof(dest) - 1; i >= 0; i--, byte_value++ ) {
            p_dest[i] = byte_value;
        }
    }
    return dest;
}
template<typename Value_type>
static Value_type compose(const uint8_t lowest_value, const jau::endian_t le_or_be) {
    return compose<Value_type>(lowest_value, to_lb_endian(le_or_be));
}

TEST_CASE("Integer Type Byte Order Test 10", "[byteorder][bswap]") {
    {
        constexpr uint16_t cpu = 0x3210U;
        uint16_t le = composeU16(0x10, 0x32);  // stream: 1032
        uint16_t be = composeU16(0x32, 0x10);  // stream: 3210
        test_byteorder(cpu, le, be);
    }
    {
        constexpr uint16_t cpu = 0xFEDCU;
        uint16_t le = composeU16(0xDC, 0xFE);  // stream: DCFE
        uint16_t be = composeU16(0xFE, 0xDC);  // stream: FEDC
        test_byteorder(cpu, le, be);
    }
    {
        constexpr int16_t cpu = 0x3210;
        int16_t le = composeI16(0x10, 0x32);  // stream: 1032
        int16_t be = composeI16(0x32, 0x10);  // stream: 3210
        test_byteorder(cpu, le, be);
    }
    {
        constexpr int16_t cpu = -292_i16;     // int16_t(0xFEDC);
        int16_t le = composeI16(0xDC, 0xFE);  // stream: DCFE
        int16_t be = composeI16(0xFE, 0xDC);  // stream: FEDC
        test_byteorder(cpu, le, be);
    }
    {
        constexpr uint32_t cpu = 0x76543210U;
        uint32_t le = composeU32(0x10, 0x32, 0x54, 0x76);  // stream: 10325476
        uint32_t be = composeU32(0x76, 0x54, 0x32, 0x10);  // stream: 76543210
        test_byteorder(cpu, le, be);
    }
    {
        constexpr uint32_t cpu = 0xFEDCBA98U;
        uint32_t le = composeU32(0x98, 0xBA, 0xDC, 0xFE);  // stream: 98BADCFE
        uint32_t be = composeU32(0xFE, 0xDC, 0xBA, 0x98);  // stream: FEDCBA98
        test_byteorder(cpu, le, be);
    }
    {
        constexpr int32_t cpu = int32_t(0x76543210);
        int32_t le = composeI32(0x10, 0x32, 0x54, 0x76);  // stream: 10325476
        int32_t be = composeI32(0x76, 0x54, 0x32, 0x10);  // stream: 76543210
        test_byteorder(cpu, le, be);
    }
    {
        constexpr int32_t cpu = -19088744_i32;            // int32_t(0xFEDCBA98U);
        int32_t le = composeI32(0x98, 0xBA, 0xDC, 0xFE);  // stream: 98BADCFE
        int32_t be = composeI32(0xFE, 0xDC, 0xBA, 0x98);  // stream: FEDCBA98
        test_byteorder(cpu, le, be);
    }
    {
        constexpr uint64_t cpu = 0xfedcba9876543210_u64;
        uint64_t le = composeU64(0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: 1032547698badcfe
        uint64_t be = composeU64(0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10);  // stream: fedcba9876543210
        test_byteorder(cpu, le, be);
    }
    {
        constexpr int64_t cpu = -81985529216486896_i64;                           // int64_t(0xfedcba9876543210ULL);
        int64_t le = composeI64(0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: 1032547698badcfe
        int64_t be = composeI64(0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10);  // stream: fedcba9876543210
        test_byteorder(cpu, le, be);
    }
    {
        constexpr size_t cpu = static_cast<size_t>(0xfedcba9876543210_u64);
        size_t le = composeT<size_t>(jau::lb_endian_t::little, 0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: 1032547698badcfe
        size_t be = composeT<size_t>(jau::lb_endian_t::big,    0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: fedcba9876543210
        test_byteorder<size_t>(cpu, le, be);
    }
    {
        constexpr ssize_t cpu = static_cast<ssize_t>(0xfedcba9876543210_i64);
        ssize_t le = composeT<ssize_t>(jau::lb_endian_t::little, 0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: 1032547698badcfe
        ssize_t be = composeT<ssize_t>(jau::lb_endian_t::big,    0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: fedcba9876543210
        test_byteorder<ssize_t>(cpu, le, be);
    }
    {
        constexpr uintptr_t cpu = static_cast<uintptr_t>(0xfedcba9876543210_u64);
        uintptr_t le = composeT<uintptr_t>(jau::lb_endian_t::little, 0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: 1032547698badcfe
        uintptr_t be = composeT<uintptr_t>(jau::lb_endian_t::big,    0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: fedcba9876543210
        test_byteorder<uintptr_t>(cpu, le, be);
    }
    {
        constexpr intptr_t cpu = static_cast<intptr_t>(0xfedcba9876543210_i64);
        intptr_t le = composeT<intptr_t>(jau::lb_endian_t::little, 0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: 1032547698badcfe
        intptr_t be = composeT<intptr_t>(jau::lb_endian_t::big,    0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe);  // stream: fedcba9876543210
        test_byteorder<intptr_t>(cpu, le, be);
    }
    {
        jau::uint128dp_t le = compose<jau::uint128dp_t>(0x01, jau::lb_endian_t::little);
        jau::uint128dp_t be = compose<jau::uint128dp_t>(0x01, jau::lb_endian_t::big);
        jau::uint128dp_t cpu = jau::is_little_endian() ? le : be;
        test_byteorder(cpu, le, be);
    }
    {
        jau::uint192dp_t le = compose<jau::uint192dp_t>(0x01, jau::lb_endian_t::little);
        jau::uint192dp_t be = compose<jau::uint192dp_t>(0x01, jau::lb_endian_t::big);
        jau::uint192dp_t cpu = jau::is_little_endian() ? le : be;
        test_byteorder(cpu, le, be);
    }
    {
        jau::uint256dp_t le = compose<jau::uint256dp_t>(0x01, jau::lb_endian_t::little);
        jau::uint256dp_t be = compose<jau::uint256dp_t>(0x01, jau::lb_endian_t::big);
        jau::uint256dp_t cpu = jau::is_little_endian() ? le : be;
        test_byteorder(cpu, le, be);
    }
}

template<jau::req::unsigned_integral T>
static void bitorder_test(const std::string &prefix, T exp_def, T exp_rev) {
    const T has_rev = jau::rev_bits(exp_def);
    const T has_def = jau::rev_bits(exp_rev);
    if( false ) {
        std::cout << prefix << " exp a_rev " << jau::toBitString(exp_rev) << ", " << exp_rev << "\n";
        std::cout << prefix << " has a_rev " << jau::toBitString(has_rev) << ", " << has_rev << "\n";
        std::cout << prefix << " exp a_def " << jau::toBitString(exp_def) << ", " << exp_def << "\n";
        std::cout << prefix << " has a_def " << jau::toBitString(has_def) << ", " << has_def << "\n";
    }
    REQUIRE( exp_rev == has_rev);
    REQUIRE( exp_def == has_def);
}

template<jau::req::unsigned_integral T>
static void bitorder_test2(const std::string &prefix, jau::nsize_t n, T val_def, T exp_rev) {
    const T has_rev = jau::rev_bits(n, val_def);
    if( false ) {
        std::cout << prefix << " n bits    " << n << "\n";
        std::cout << prefix << " val a_def " << jau::toBitString(val_def) << ", " << val_def << "\n";
        std::cout << prefix << " exp a_rev " << jau::toBitString(exp_rev) << ", " << exp_rev << "\n";
        std::cout << prefix << " has a_rev " << jau::toBitString(has_rev) << ", " << has_rev << "\n";
    }
    REQUIRE( exp_rev == has_rev);
}

TEST_CASE("Integer Type Bit Order Test 20", "[bitorder][bitreverse]") {
    {
        const uint8_t a_def = 0b01011100_u8;
        const uint8_t a_rev = 0b00111010_u8;
        bitorder_test("u8.1", a_def, a_rev);
        for(int i=0; i<8; ++i) {
            const uint8_t def = 0b00000001_u8 << i;
            const uint8_t rev = 0b10000000_u8 >> i;
            bitorder_test("u8.1."+std::to_string(i), def, rev);
        }
    }
    {
        const uint8_t a_def = 0b010111_u8;
        const uint8_t a_rev = 0b11101000_u8;
        bitorder_test("u8.2", a_def, a_rev);
    }
    {
        const uint16_t a_def = 0b1011000001011100_u16;
        const uint16_t a_rev = 0b0011101000001101_u16;
        bitorder_test("u16.1", a_def, a_rev);

        for(int i=0; i<16; ++i) {
            const uint16_t def = 0b0000000000000001_u16 << i;
            const uint16_t rev = 0b1000000000000000_u16 >> i;
            bitorder_test("u16.1."+std::to_string(i), def, rev);
        }
    }
    {
        const uint16_t a_def = 0b0010110000010111_u16;
        const uint16_t a_rev = 0b1110100000110100_u16;
        bitorder_test("u16.2", a_def, a_rev);
    }
    {
        const uint16_t a_def = 0b10110000010111_u16;
        const uint16_t a_rev = 0b1110100000110100_u16;
        bitorder_test("u16.3", a_def, a_rev);
    }
    {
        const uint16_t a_def = 0b0010110000010111_u16;
        const uint16_t a_rev = 0b1110100000110100_u16;
        bitorder_test2("n u16.2", 16, a_def, a_rev);
    }
    {
        const uint16_t a_def = 0b1110110000010111_u16;
        const uint16_t a_rev = 0b0011101000001101_u16;
        bitorder_test2("n u16.3", 14, a_def, a_rev);
    }
    {
        const uint32_t a_def = 0b10110000010111010101100110011100_u32;
        const uint32_t a_rev = 0b00111001100110101011101000001101_u32;
        bitorder_test("u32.1", a_def, a_rev);

        for(int i=0; i<32; ++i) {
            const uint32_t def = 0b00000000000000000000000000000001_u32 << i;
            const uint32_t rev = 0b10000000000000000000000000000000_u32 >> i;
            bitorder_test("u32.1."+std::to_string(i), def, rev);
        }
    }
    {
        const uint32_t a_def = 0b00101100000101110101011001100111_u32;
        const uint32_t a_rev = 0b11100110011010101110100000110100_u32;
        bitorder_test("u32.2", a_def, a_rev);
    }
    {
        const uint32_t a_def = 0b101100000101110101011001100111_u32;
        const uint32_t a_rev = 0b11100110011010101110100000110100_u32;
        bitorder_test("u32.3", a_def, a_rev);
    }
    {
        const uint64_t a_def = 0b1011000001011101010110011001110011010111001100001110000110001001_u64;
        const uint64_t a_rev = 0b1001000110000111000011001110101100111001100110101011101000001101_u64;
        bitorder_test("u64.1", a_def, a_rev);

        for(int i=0; i<64; ++i) {
            const uint64_t def = 0b0000000000000000000000000000000000000000000000000000000000000001_u64 << i;
            const uint64_t rev = 0b1000000000000000000000000000000000000000000000000000000000000000_u64 >> i;
            bitorder_test("u64.1."+std::to_string(i), def, rev);
        }
    }
    {
        const uint64_t a_def = 0b0010110000010111010101100110011100110101110011000011100001100010_u64;
        const uint64_t a_rev = 0b0100011000011100001100111010110011100110011010101110100000110100_u64;
        bitorder_test("u64.2", a_def, a_rev);
    }
    {
        const uint64_t a_def = 0b10110000010111010101100110011100110101110011000011100001100010_u64;
        const uint64_t a_rev = 0b0100011000011100001100111010110011100110011010101110100000110100_u64;
        bitorder_test("u64.3", a_def, a_rev);
    }
    {
        const uint64_t a_def = 0b1011000001011101010110011001110011010111001100001110000110001001_u64;
        const uint64_t a_rev = 0b1001000110000111000011001110101100111001100110101011101000001101_u64;
        bitorder_test2("n u64.2", 64, a_def, a_rev);
    }
    {
        const uint64_t a_def = 0b1110110000010111010101100110011100110101110011000011100001100010_u64;
        const uint64_t a_rev = 0b0001000110000111000011001110101100111001100110101011101000001101_u64;
        bitorder_test2("n u64.3", 62, a_def, a_rev);
    }
}

static void testBitReverse(std::string_view prefix, std::string_view s_be0) {
    const bool verbose = false;
    if( verbose ) {
        std::cout << prefix << "\n";
    }
    const auto [v_be0, len_be, ok_be] = jau::fromBitString(s_be0);
    REQUIRE(true == ok_be);
    REQUIRE(s_be0.size() == len_be);

    std::string s_be2 = jau::toBitString(uint32_t(v_be0), jau::bit_order_t::msb, jau::PrefixOpt::none, s_be0.size());
    // std::string s_le2 = jau::toBitString(jau::bswap(uint32_t(v_be0)), jau::bit_order_t::msb, jau::PrefixOpt::none, s_be0.size());
    std::string s_be2_rev = s_be2;
    std::ranges::reverse(s_be2_rev);
    std::string s_be3_rev = jau::to_string(jau::rev_bits(s_be0.size(), uint32_t(v_be0)), 2, jau::LoUpCase::lower, jau::PrefixOpt::none, s_be0.size());
    if( verbose ) {
        std::cout << "  s_be0:     " << s_be0 << "\n";
        std::cout << "  s_be2:     " << s_be2 << "\n";
        std::cout << "  s_be2_rev: " << s_be2_rev << "\n";
        std::cout << "  s_be3_rev: " << s_be3_rev << "\n";
        // std::cout << "  s_le2:     " << s_le2 << "\n";
    }
    REQUIRE( s_be0 == s_be2 );
    REQUIRE( s_be2_rev == s_be3_rev );
}

TEST_CASE("Integer Type Bit Order Test 21", "[bitorder][bitreverse]") {
    // be: xxx101100101110111011001 = xxx10110 01011101 11011001
    // le: 1101100101011101xxx10110 = 11011001 01011101 xxx10110
    testBitReverse("Test 21.1", "000101100101110111011001");

    // be: xxx101100101110111011001 = xxx10110 01011101 11011001
    testBitReverse("Test 21.2", "101100101110111011001");
}

template<typename Value_type>
static void test_value_cpu(const Value_type v1, const Value_type v2, const Value_type v3) {
    uint8_t buffer[3 * sizeof(Value_type)];
    jau::put_value(buffer + sizeof(Value_type) * 0, v1);
    jau::put_value(buffer + sizeof(Value_type) * 1, v2);
    jau::put_value(buffer + sizeof(Value_type) * 2, v3);
    const Value_type r1 = jau::get_value<Value_type>(buffer + sizeof(Value_type) * 0);
    const Value_type r2 = jau::get_value<Value_type>(buffer + sizeof(Value_type) * 1);
    const Value_type r3 = jau::get_value<Value_type>(buffer + sizeof(Value_type) * 2);
    REQUIRE(r1 == v1);
    REQUIRE(r2 == v2);
    REQUIRE(r3 == v3);
}

TEST_CASE("Integer Get/Put in CPU Byte Order Test 30", "[byteorder][get][put]") {
    {
        constexpr uint8_t a = 0x01, b = 0x11, c = 0xff;
        test_value_cpu(a, b, c);
    }
    {
        constexpr uint16_t a = 0x0123, b = 0x1122, c = 0xffee;
        test_value_cpu(a, b, c);
    }
    {
        constexpr int16_t a = 0x0123, b = 0x1122, c = -18_i16;  // (int16_t)0xffee;
        test_value_cpu(a, b, c);
    }
    {
        constexpr uint32_t a = 0x01234567U, b = 0x11223344U, c = 0xffeeddccU;
        test_value_cpu(a, b, c);
    }
    {
        constexpr int32_t a = 0x01234567, b = 0x11223344, c = -1122868_i32;  // (int32_t)0xffeeddcc;
        test_value_cpu(a, b, c);
    }
    {
        constexpr uint64_t a = 0x0123456789abcdefULL, b = 0x1122334455667788ULL, c = 0xffeeddcc99887766ULL;
        test_value_cpu(a, b, c);
    }
    {
        constexpr int64_t a = 0x0123456789abcdefLL, b = 0x1122334455667788LL, c = -4822678761867418_i64;  // (int64_t)0xffeeddcc99887766LL;
        test_value_cpu(a, b, c);
    }
    {
        jau::uint128dp_t a = compose<jau::uint128dp_t>(0x01, jau::endian_t::native);
        jau::uint128dp_t b = compose<jau::uint128dp_t>(0x20, jau::endian_t::native);
        jau::uint128dp_t c = compose<jau::uint128dp_t>(0x40, jau::endian_t::native);
        test_value_cpu(a, b, c);
    }
    {
        jau::uint192dp_t a = compose<jau::uint192dp_t>(0x01, jau::endian_t::native);
        jau::uint192dp_t b = compose<jau::uint192dp_t>(0x20, jau::endian_t::native);
        jau::uint192dp_t c = compose<jau::uint192dp_t>(0x40, jau::endian_t::native);
        test_value_cpu(a, b, c);
    }
    {
        jau::uint256dp_t a = compose<jau::uint256dp_t>(0x01, jau::endian_t::native);
        jau::uint256dp_t b = compose<jau::uint256dp_t>(0x20, jau::endian_t::native);
        jau::uint256dp_t c = compose<jau::uint256dp_t>(0x40, jau::endian_t::native);
        test_value_cpu(a, b, c);
    }
}

template<typename Value_type>
static void test_value_littlebig(const Value_type v_cpu, const Value_type v_le, const Value_type v_be) {
    if ( VERBOSE ) {
        fprintf(stderr, "test_value_littlebig: sizeof %zu; platform littleEndian %d", sizeof(Value_type), jau::is_little_endian());
        fprintf(stderr, "\ncpu: %s: ", jau::toHexString(v_cpu).c_str()); print(v_cpu);
        fprintf(stderr, "\nle_: %s: ", jau::toHexString(v_le).c_str()); print(v_le);
        fprintf(stderr, "\nbe_: %s: ", jau::toHexString(v_be).c_str()); print(v_be);
        fprintf(stderr, "\n");
    }
    uint8_t buffer[2 * sizeof(Value_type)];

    jau::put_value(buffer + sizeof(Value_type)*0, v_cpu, jau::lb_endian_t::little);
    jau::put_value(buffer + sizeof(Value_type)*1, v_cpu, jau::lb_endian_t::big);

    const Value_type rle_raw = jau::get_value<Value_type>(buffer + sizeof(Value_type)*0);
    const Value_type rle_cpu = jau::get_value<Value_type>(buffer + sizeof(Value_type)*0, jau::lb_endian_t::little);
    REQUIRE( rle_raw == v_le);
    REQUIRE( rle_cpu == v_cpu);

    const Value_type rbe_raw = jau::get_value<Value_type>(buffer + sizeof(Value_type)*1);
    const Value_type rbe_cpu = jau::get_value<Value_type>(buffer + sizeof(Value_type)*1, jau::lb_endian_t::big);
    REQUIRE( rbe_raw == v_be);
    REQUIRE( rbe_cpu == v_cpu);
}

TEST_CASE( "Integer Get/Put in explicit Byte Order Test 31", "[byteorder][get][put]" ) {
    {
        constexpr uint16_t cpu = 0x3210U;
        uint16_t le = composeU16(0x10, 0x32); // stream: 1032
        uint16_t be = composeU16(0x32, 0x10); // stream: 3210
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr uint16_t cpu = 0xFEDCU;
        uint16_t le = composeU16(0xDC, 0xFE); // stream: DCFE
        uint16_t be = composeU16(0xFE, 0xDC); // stream: FEDC
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr int16_t cpu = 0x3210;
        int16_t le = composeI16(0x10, 0x32); // stream: 1032
        int16_t be = composeI16(0x32, 0x10); // stream: 3210
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr int16_t cpu = -292_i16; // int16_t(0xFEDC);
        int16_t le = composeI16(0xDC, 0xFE); // stream: DCFE
        int16_t be = composeI16(0xFE, 0xDC); // stream: FEDC
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr uint32_t cpu = 0x76543210U;
        uint32_t le = composeU32(0x10, 0x32, 0x54, 0x76); // stream: 10325476
        uint32_t be = composeU32(0x76, 0x54, 0x32, 0x10); // stream: 76543210
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr uint32_t cpu = 0xFEDCBA98U;
        uint32_t le = composeU32(0x98, 0xBA, 0xDC, 0xFE); // stream: 98BADCFE
        uint32_t be = composeU32(0xFE, 0xDC, 0xBA, 0x98); // stream: FEDCBA98
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr int32_t cpu = int32_t(0x76543210);
        int32_t le = composeI32(0x10, 0x32, 0x54, 0x76); // stream: 10325476
        int32_t be = composeI32(0x76, 0x54, 0x32, 0x10); // stream: 76543210
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr int32_t cpu = -19088744_i32; // int32_t(0xFEDCBA98U);
        int32_t le = composeI32(0x98, 0xBA, 0xDC, 0xFE); // stream: 98BADCFE
        int32_t be = composeI32(0xFE, 0xDC, 0xBA, 0x98); // stream: FEDCBA98
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr uint64_t cpu = 0xfedcba9876543210ULL;
        uint64_t le = composeU64(0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe); // stream: 1032547698badcfe
        uint64_t be = composeU64(0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10); // stream: fedcba9876543210
        test_value_littlebig(cpu, le, be);
    }
    {
        constexpr int64_t cpu = -81985529216486896_i64; // int64_t(0xfedcba9876543210ULL);
        int64_t le = composeI64(0x10, 0x32, 0x54, 0x76, 0x98, 0xba, 0xdc, 0xfe); // stream: 1032547698badcfe
        int64_t be = composeI64(0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10); // stream: fedcba9876543210
        test_value_littlebig(cpu, le, be);
    }
    {
        jau::uint128dp_t le = compose<jau::uint128dp_t>(0x01, jau::lb_endian_t::little);
        jau::uint128dp_t be = compose<jau::uint128dp_t>(0x01, jau::lb_endian_t::big);
        jau::uint128dp_t cpu = jau::is_little_endian() ? le : be;
        test_value_littlebig(cpu, le, be);
    }
    {
        jau::uint192dp_t le = compose<jau::uint192dp_t>(0x01, jau::lb_endian_t::little);
        jau::uint192dp_t be = compose<jau::uint192dp_t>(0x01, jau::lb_endian_t::big);
        jau::uint192dp_t cpu = jau::is_little_endian() ? le : be;
        test_value_littlebig(cpu, le, be);
    }
    {
        jau::uint256dp_t le = compose<jau::uint256dp_t>(0x01, jau::lb_endian_t::little);
        jau::uint256dp_t be = compose<jau::uint256dp_t>(0x01, jau::lb_endian_t::big);
        jau::uint256dp_t cpu = jau::is_little_endian() ? le : be;
        test_value_littlebig(cpu, le, be);
    }
}

TEST_CASE("HexString from and to byte vector conversion - Test 40", "[hexstring]") {
    {
        std::cout << "Little Endian Representation: " << std::endl;
        const std::vector<uint8_t> source_le = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff };
        const uint64_t v0_cpu = 0x000000ff2b2a1b1aU;

        const std::string value_s0_le = "1a1b2a2bff";  // LE
        const std::string value_s1_le = jau::toHexString(source_le.data(), source_le.size(), jau::lb_endian_t::little);
        {
            std::vector<uint8_t> out;
            jau::fromHexString(out, value_s1_le, jau::lb_endian_t::little);
            const auto [v_cpu, consumed, complete] = jau::fromHexString(value_s1_le, jau::lb_endian_t::little);
            std::string v_cpu_s0 = jau::cfmt::format("%lx", v_cpu);
            std::string v_cpu_s1 = jau::toHexString(v_cpu);
            std::string v_cpu_s2 = jau::to_string(v_cpu, 16);
            std::cout << "v0_le " << value_s1_le << ", is_le " << jau::is_little_endian() << std::endl;
            std::cout << "- out " << jau::to_string(out, 16) << std::endl;
            std::cout << "- v_cpu0 0x" << v_cpu_s0 << std::endl;
            std::cout << "- v_cpu1 " << v_cpu_s1 << std::endl;
            std::cout << "- v_cpu2 " << v_cpu_s2 << std::endl;
            REQUIRE(value_s1_le.length() == consumed);
            REQUIRE(true == complete);
            REQUIRE(source_le == out);
            REQUIRE(v0_cpu == v_cpu);
            REQUIRE(v_cpu_s1 == v_cpu_s2);
        }
        const auto [v1_cpu, consumed1, complete1] = jau::fromHexString(value_s1_le, jau::lb_endian_t::little);
        REQUIRE(true == complete1);
        REQUIRE(value_s1_le.length() == consumed1);

        std::vector<uint8_t> pass2_le;
        jau::fromHexString(pass2_le, value_s1_le, jau::lb_endian_t::little, jau::False());
        const std::string value_s2_le = jau::toHexString(pass2_le, jau::lb_endian_t::little);
        const auto [v2_cpu, consumed2, complete2] = jau::fromHexString(value_s2_le, jau::lb_endian_t::little);
        REQUIRE(true == complete2);
        REQUIRE(value_s2_le.length() == consumed2);

        REQUIRE(value_s0_le == value_s1_le);
        REQUIRE(value_s0_le == value_s2_le);

        std::cout << "v0_le " << value_s1_le << " (2) " << value_s2_le << std::endl;
        {
            std::string v1_cpu_s = jau::toHexString(v1_cpu);
            std::cout << "v1_cpu_s " << v1_cpu_s << std::endl;
            std::string v2_cpu_s = jau::toHexString(v2_cpu);
            std::cout << "v2_cpu_s " << v2_cpu_s << std::endl;
        }
        REQUIRE(v0_cpu == v1_cpu);
        REQUIRE(v0_cpu == v2_cpu);

        REQUIRE(source_le == pass2_le);
        std::cout << std::endl;
    }
    {
        std::cout << "Big Endian Representation: " << std::endl;
        const std::vector<uint8_t> source_le = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff };
        const uint64_t v0_cpu = 0x000000ff2b2a1b1aU;

        const std::string value_s0_be = "0xff2b2a1b1a";
        const std::string value_s1_be = jau::toHexString(source_le.data(), source_le.size(), jau::lb_endian_t::big);
        {
            std::vector<uint8_t> out;
            jau::fromHexString(out, value_s1_be, jau::lb_endian_t::big);
            const auto [v_cpu, consumed, complete] = jau::fromHexString(value_s1_be, jau::lb_endian_t::big);
            std::string v_cpu_s0 = jau::cfmt::format("%lx", v_cpu);
            std::string v_cpu_s1 = jau::toHexString(v_cpu);
            std::string v_cpu_s2 = jau::to_string(v_cpu, 16);
            std::cout << "v0_be " << value_s1_be << ", is_le " << jau::is_little_endian() << std::endl;
            std::cout << "- out " << jau::to_string(out, 16) << std::endl;
            std::cout << "- v_cpu0 0x" << v_cpu_s0 << std::endl;
            std::cout << "- v_cpu1 " << v_cpu_s1 << std::endl;
            std::cout << "- v_cpu2 " << v_cpu_s2 << std::endl;
            REQUIRE(value_s1_be.length() == consumed);
            REQUIRE(true == complete);
            REQUIRE(source_le == out);
            REQUIRE(v0_cpu == v_cpu);
            REQUIRE(v_cpu_s1 == v_cpu_s2);
        }
        const auto [v1_cpu, consumed1, complete1] = jau::fromHexString(value_s1_be, jau::lb_endian_t::big);
        REQUIRE(true == complete1);
        REQUIRE(value_s1_be.length() == consumed1);

        std::vector<uint8_t> pass2_le;
        jau::fromHexString(pass2_le, value_s1_be, jau::lb_endian_t::big);
        const std::string value_s2_be = jau::toHexString(pass2_le.data(), pass2_le.size(), jau::lb_endian_t::big);
        const auto [v2_cpu, consumed2, complete2] = jau::fromHexString(value_s2_be, jau::lb_endian_t::big);
        REQUIRE(true == complete2);
        REQUIRE(value_s2_be.length() == consumed2);
        REQUIRE(value_s0_be == value_s1_be);
        REQUIRE(value_s0_be == value_s2_be);

        std::cout << "v0_be " << value_s1_be << " (2) " << value_s2_be << std::endl;
        {
            std::string v1_cpu_s = jau::toHexString(v1_cpu);
            std::cout << "v1_cpu_s " << v1_cpu_s << std::endl;
            std::string v2_cpu_s = jau::toHexString(v2_cpu);
            std::cout << "v2_cpu_s " << v2_cpu_s << std::endl;
        }
        REQUIRE(v0_cpu == v1_cpu);
        REQUIRE(v0_cpu == v2_cpu);

        REQUIRE(source_le == pass2_le);
        std::cout << std::endl;
    }
    {
        // even digits
        std::cout << "Even digits (1): " << std::endl;
        const std::vector<uint8_t> v0_b = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff };
        const uint64_t v0 = 0xff2b2a1b1aU;
        const std::string v0_s_msb = "0xff2b2a1b1a";
        const std::string v0_s_lsb = "1a1b2a2bff";
        std::cout << "v0   " << jau::toHexString(v0) << std::endl;
        std::cout << "v0_b " << jau::to_string(v0_b, 16) << std::endl;
        std::cout << "v0_s (msb) " << v0_s_msb << std::endl;
        std::cout << "v0_s (lsb)   " << v0_s_lsb << std::endl;

        std::vector<uint8_t> v1_b_msb;
        std::vector<uint8_t> v1_b_lsb;
        jau::fromHexString(v1_b_msb, v0_s_msb, jau::lb_endian_t::big);
        jau::fromHexString(v1_b_lsb, v0_s_lsb, jau::lb_endian_t::little);
        const std::string v1_bs_msb_str = jau::toHexString(v1_b_msb, jau::lb_endian_t::big);
        const std::string v1_bs_lsb_str = jau::toHexString(v1_b_lsb, jau::lb_endian_t::big);
        std::cout << "v1_b  (msb str) " << jau::to_string(v1_b_msb, 16) << std::endl;
        std::cout << "v1_bs (msb str) " << v1_bs_msb_str << std::endl;
        std::cout << "v1_b  (lsb str) " << jau::to_string(v1_b_lsb, 16) << std::endl;
        std::cout << "v1_bs (lsb str) " << v1_bs_lsb_str << std::endl;

        const auto [v1_msb, consumed1, complete1] = jau::fromHexString(v0_s_msb, jau::lb_endian_t::big);
        REQUIRE(true == complete1);
        REQUIRE(v0_s_msb.length() == consumed1);

        const auto [v1_lsb, consumed2, complete2] = jau::fromHexString(v0_s_lsb, jau::lb_endian_t::little);
        REQUIRE(true == complete2);
        REQUIRE(v0_s_lsb.length() == consumed2);

        std::cout << "v1   (msb) " << jau::toHexString(v1_msb) << std::endl;
        std::cout << "v1   (lsb) " << jau::toHexString(v1_lsb) << std::endl;

        REQUIRE(v0 == v1_msb);
        REQUIRE(v0 == v1_lsb);
        REQUIRE(v0_b == v1_b_msb);
        REQUIRE(v0_b == v1_b_lsb);
        std::cout << std::endl;
    }
    {
        // odd digits
        std::cout << "Odd digits (1): " << std::endl;
        const std::vector<uint8_t> v0_b_msb = { 0x1a, 0x1b, 0x2a, 0x2b, 0x0f };
        const std::vector<uint8_t> v0_b_lsb = { 0x1a, 0x1b, 0x2a, 0x2b, 0xf0 };
        const uint64_t v0_msb = 0x0f2b2a1b1aU;
        const uint64_t v0_lsb = 0xf02b2a1b1aU;
        const std::string v0_s_msb = "0xf2b2a1b1a";
        const std::string v0_s_lsb = "1a1b2a2bf";
        std::cout << "v0   (msb) " << jau::toHexString(v0_msb) << std::endl;
        std::cout << "v0_b (msb) " << jau::to_string(v0_b_msb, 16) << std::endl;
        std::cout << "v0_s (msb) " << v0_s_msb << std::endl;
        std::cout << "v0   (lsb) " << jau::toHexString(v0_lsb) << std::endl;
        std::cout << "v0_b (lsb) " << jau::to_string(v0_b_lsb, 16) << std::endl;
        std::cout << "v0_s (lsb) " << v0_s_lsb << std::endl;

        std::vector<uint8_t> v1_b_msb;
        std::vector<uint8_t> v1_b_lsb;
        jau::fromHexString(v1_b_msb, v0_s_msb, jau::lb_endian_t::big);
        jau::fromHexString(v1_b_lsb, v0_s_lsb, jau::lb_endian_t::little);
        const std::string v1_bs_msb_str = jau::toHexString(v1_b_msb, jau::lb_endian_t::big);
        const std::string v1_bs_lsb_str = jau::toHexString(v1_b_lsb, jau::lb_endian_t::big);
        std::cout << "v1_b  (msb str) " << jau::to_string(v1_b_msb, 16) << std::endl;
        std::cout << "v1_bs (msb str) " << v1_bs_msb_str << std::endl;
        std::cout << "v1_b  (lsb str) " << jau::to_string(v1_b_lsb, 16) << std::endl;
        std::cout << "v1_bs (lsb str) " << v1_bs_lsb_str << std::endl;

        const jau::UInt64SizeBoolTuple v1_msb = jau::fromHexString(v0_s_msb, jau::lb_endian_t::big);
        REQUIRE(true == v1_msb.b);
        const jau::UInt64SizeBoolTuple v1_lsb = jau::fromHexString(v0_s_lsb, jau::lb_endian_t::little);
        REQUIRE(true == v1_lsb.b);
        std::cout << "v1   (msb) " << jau::toHexString(v1_msb.v) << std::endl;
        std::cout << "v1   (lsb) " << jau::toHexString(v1_lsb.v) << std::endl;

        REQUIRE(v0_msb == v1_msb.v);
        REQUIRE(v0_lsb == v1_lsb.v);
        REQUIRE(v0_b_msb == v1_b_msb);
        REQUIRE(v0_b_lsb == v1_b_lsb);
        std::cout << std::endl;
    }
    {
        std::cout << "Even digits (2): " << std::endl;
        const uint64_t v0 = 0x000000ff2b2a1b1aU;
        std::string v0_s = jau::toHexString(v0);
        const jau::UInt64SizeBoolTuple v0_2 = jau::fromHexString(v0_s);
        REQUIRE(true == v0_2.b);
        std::cout << "v0_s " << v0_s << std::endl;
        std::cout << "v0_2  " << jau::toHexString(v0_2.v) << std::endl;
        REQUIRE(v0 == v0_2.v);
        std::cout << std::endl;
    }
    {
        std::cout << "Even digits (3): " << std::endl;
        std::string v0_0s1 = "0xff2b2a1b1a";
        const uint64_t v0_0 = 0xff2b2a1b1aU;
        std::string v0_0s2 = jau::toHexString(v0_0);

        const jau::UInt64SizeBoolTuple i0_0s1 = jau::fromHexString(v0_0s1);
        REQUIRE(true == i0_0s1.b);
        const jau::UInt64SizeBoolTuple i0_0s2 = jau::fromHexString(v0_0s2);
        REQUIRE(true == i0_0s2.b);

        std::cout << "v0_0s  " << v0_0s1 << std::endl;
        std::cout << "v0_0s2 " << v0_0s2 << std::endl;

        std::cout << "i0_0s1 " << jau::toHexString(i0_0s1.v) << std::endl;
        std::cout << "i0_0s2 " << jau::toHexString(i0_0s2.v) << std::endl;

        REQUIRE(v0_0 == i0_0s1.v);
        REQUIRE(v0_0 == i0_0s2.v);
        std::cout << std::endl;
    }
    {
        std::cout << "Odd digits (3): " << std::endl;
        std::string v0_0s1 = "0xf2b2a1b1a";
        const uint64_t v0_0 = 0xf2b2a1b1aU;
        std::string v0_0s2 = jau::toHexString(v0_0);

        const auto [i0_0s1, len1, ok1] = jau::fromHexString(v0_0s1);
        REQUIRE(true == ok1);
        const auto [i0_0s2, len2, ok2] = jau::fromHexString(v0_0s2);
        REQUIRE(true == ok2);

        std::cout << "v0_0s  " << v0_0s1 << std::endl;
        std::cout << "v0_0s2 " << v0_0s2 << std::endl;

        std::cout << "i0_0s1 " << jau::toHexString(i0_0s1) << std::endl;
        std::cout << "i0_0s2 " << jau::toHexString(i0_0s2) << std::endl;

        REQUIRE(v0_0 == i0_0s1);
        REQUIRE(v0_0 == i0_0s2);
        std::cout << std::endl;
    }
    {
        // concatenation
        const std::vector<uint8_t> source_le = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff };
        const std::vector<uint8_t> source_le_2x = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff, 0x1a, 0x1b, 0x2a, 0x2b, 0xff };

        const std::string value_s0_le = "1a1b2a2bff";  // LE
        const std::string value_s0_le_2x = "1a1b2a2bff1a1b2a2bff";  // LE

        std::vector<uint8_t> out;
        const auto [o_sz1, o_ok1] = jau::fromHexString(out, value_s0_le, jau::lb_endian_t::little);
        REQUIRE(true == o_ok1);
        REQUIRE(value_s0_le.length() == o_sz1);
        REQUIRE(5 == out.size());

        // append
        const auto [o_sz2, o_ok2] = jau::fromHexString(out, value_s0_le, jau::lb_endian_t::little);
        REQUIRE(true == o_ok2);
        REQUIRE(value_s0_le.length() == o_sz2);
        REQUIRE(10 == out.size());
        REQUIRE(source_le_2x == out);

        const std::string value_s2_le = jau::toHexString(out, jau::lb_endian_t::little);
        REQUIRE(value_s0_le_2x == value_s2_le);
    }
}

TEST_CASE("BitString from and to byte vector conversion - Test 41", "[bitstring]") {
    {
        std::cout << "LSB (least-significant-bit) first Representation: " << std::endl;
        const std::vector<uint8_t> source_le = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff };
        // const uint64_t v0_cpu = 0x000000ff2b2a1b1aU;
        const uint64_t v0_cpu = 0b1111111100101011001010100001101100011010U;

        // const uint64_t v0_le = 0x1a1b2a2bff;
        const std::string value_s0_lsb = "0001101000011011001010100010101111111111";
        const std::string value_s1_lsb = jau::toBitString(source_le.data(), source_le.size(), jau::bit_order_t::lsb);
        {
            std::vector<uint8_t> out;
            jau::fromBitString(out, value_s1_lsb, jau::bit_order_t::lsb);
            const auto [v_cpu, consumed, complete] = jau::fromBitString(value_s1_lsb, jau::bit_order_t::lsb);
            std::string v_cpu_s1 = jau::toBitString(v_cpu);
            std::string v_cpu_s2 = jau::to_string(v_cpu, 2);
            std::cout << "v0_lsb " << value_s1_lsb << ", is_le " << jau::is_little_endian() << std::endl;
            std::cout << "- out " << jau::to_string(out, 16) << std::endl;
            std::cout << "- consumed " << std::to_string(consumed) << ", complete " << std::to_string(complete) << std::endl;
            std::cout << "- v_cpu1 " << v_cpu_s1 << std::endl;
            std::cout << "- v_cpu2 " << v_cpu_s2 << std::endl;
            REQUIRE(value_s1_lsb.length() == consumed);
            REQUIRE(true == complete);
            REQUIRE(source_le == out);
            REQUIRE(v0_cpu == v_cpu);
            REQUIRE(v_cpu_s1 == v_cpu_s2);
        }
        const auto [v1_cpu, len1, ok1] = jau::fromBitString(value_s1_lsb, jau::bit_order_t::lsb);

        std::vector<uint8_t> pass2_lsb;
        jau::fromBitString(pass2_lsb, value_s1_lsb, jau::bit_order_t::lsb, jau::False());
        const std::string value_s2_lsb = jau::toBitString(pass2_lsb, jau::bit_order_t::lsb);
        const auto [v2_cpu, len2, ok2] = jau::fromBitString(value_s2_lsb, jau::bit_order_t::lsb);

        REQUIRE(value_s0_lsb == value_s1_lsb);
        REQUIRE(value_s0_lsb == value_s2_lsb);

        std::cout << "v0_lsb " << value_s1_lsb << " (2) " << value_s2_lsb << std::endl;
        {
            std::string v1_cpu_s = jau::toBitString(v1_cpu);
            std::cout << "v1_cpu_s " << v1_cpu_s << std::endl;
            std::string v2_cpu_s = jau::toBitString(v2_cpu);
            std::cout << "v2_cpu_s " << v2_cpu_s << std::endl;
        }
        REQUIRE(v0_cpu == v1_cpu);
        REQUIRE(v0_cpu == v2_cpu);

        REQUIRE(source_le == pass2_lsb);
        std::cout << std::endl;
    }
    {
        std::cout << "MSB (most-significant-bit) first Representation: " << std::endl;
        const std::vector<uint8_t> source_msb = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff };
        // const uint64_t v0_cpu = 0x000000ff2b2a1b1aU;
        const uint64_t v0_cpu = 0b1111111100101011001010100001101100011010U;

        const std::string value_s0_msb = "0b1111111100101011001010100001101100011010";
        const std::string value_s1_msb = jau::toBitString(source_msb.data(), source_msb.size(), jau::bit_order_t::msb);
        {
            std::vector<uint8_t> out;
            jau::fromBitString(out, value_s1_msb, jau::bit_order_t::msb);
            const auto [v_cpu, consumed, complete] = jau::fromBitString(value_s1_msb, jau::bit_order_t::msb);
            std::string v_cpu_s1 = jau::toBitString(v_cpu);
            std::string v_cpu_s2 = jau::to_string(v_cpu, 2);
            std::cout << "v0_msb " << value_s1_msb << ", is_le " << jau::is_little_endian() << std::endl;
            std::cout << "- out " << jau::to_string(out, 16) << std::endl;
            std::cout << "- v_cpu1 " << v_cpu_s1 << std::endl;
            std::cout << "- v_cpu2 " << v_cpu_s2 << std::endl;
            REQUIRE(value_s1_msb.length() == consumed);
            REQUIRE(true == complete);
            REQUIRE(source_msb == out);
            REQUIRE(v0_cpu == v_cpu);
            REQUIRE(v_cpu_s1 == v_cpu_s2);
        }
        const auto [v1_cpu, len1, ok1] = jau::fromBitString(value_s1_msb, jau::bit_order_t::msb);

        std::vector<uint8_t> pass2_msb;
        jau::fromBitString(pass2_msb, value_s1_msb, jau::bit_order_t::msb);
        const std::string value_s2_msb = jau::toBitString(pass2_msb.data(), pass2_msb.size(), jau::bit_order_t::msb);
        const auto [v2_cpu, len2, ok2] = jau::fromBitString(value_s2_msb, jau::bit_order_t::msb);
        REQUIRE(value_s0_msb == value_s1_msb);
        REQUIRE(value_s0_msb == value_s2_msb);

        std::cout << "v0_msb " << value_s1_msb << " (2) " << value_s2_msb << std::endl;
        {
            std::string v1_cpu_s = jau::toHexString(v1_cpu);
            std::cout << "v1_cpu_s " << v1_cpu_s << std::endl;
            std::string v2_cpu_s = jau::toHexString(v2_cpu);
            std::cout << "v2_cpu_s " << v2_cpu_s << std::endl;
        }
        REQUIRE(v0_cpu == v1_cpu);
        REQUIRE(v0_cpu == v2_cpu);

        REQUIRE(source_msb == pass2_msb);
        std::cout << std::endl;
    }
    {
        // even digits
        std::cout << "Even digits (1): " << std::endl;
        const std::vector<uint8_t> v0_b = { 0x1a, 0x1b, 0x2a, 0x2b, 0xff };
        const uint64_t v0 = 0xff2b2a1b1aU;
        const std::string v0_s_msb = "0b1111111100101011001010100001101100011010";
        const std::string v0_s_lsb = "0001101000011011001010100010101111111111";
        std::cout << "v0   " << jau::toBitString(v0) << std::endl;
        std::cout << "v0_b " << jau::to_string(v0_b, 16) << std::endl;
        std::cout << "v0_s (msb) " << v0_s_msb << std::endl;
        std::cout << "v0_s (lsb)   " << v0_s_lsb << std::endl;

        std::vector<uint8_t> v1_b_msb;
        std::vector<uint8_t> v1_b_lsb;
        jau::fromBitString(v1_b_msb, v0_s_msb, jau::bit_order_t::msb);
        jau::fromBitString(v1_b_lsb, v0_s_lsb, jau::bit_order_t::lsb);
        const std::string v1_bs_msb_str = jau::toBitString(v1_b_msb, jau::bit_order_t::msb);
        const std::string v1_bs_lsb_str = jau::toBitString(v1_b_lsb, jau::bit_order_t::msb);
        std::cout << "v1_b  (msb str) " << jau::to_string(v1_b_msb, 16) << std::endl;
        std::cout << "v1_bs (msb str) " << v1_bs_msb_str << std::endl;
        std::cout << "v1_b  (lsb str) " << jau::to_string(v1_b_lsb, 16) << std::endl;
        std::cout << "v1_bs (lsb str) " << v1_bs_lsb_str << std::endl;

        const auto [v1_msb, len1, ok1] = jau::fromBitString(v0_s_msb, jau::bit_order_t::msb);
        const auto [v1_lsb, len2, ok2] = jau::fromBitString(v0_s_lsb, jau::bit_order_t::lsb);
        std::cout << "v1   (msb) " << jau::toBitString(v1_msb) << std::endl;
        std::cout << "v1   (lsb) " << jau::toBitString(v1_lsb) << std::endl;

        REQUIRE(v0 == v1_msb);
        REQUIRE(v0 == v1_lsb);
        REQUIRE(v0_b == v1_b_msb);
        REQUIRE(v0_b == v1_b_lsb);
        std::cout << std::endl;
    }
    {
        // odd digits
        std::cout << "Odd digits (1): " << std::endl;
        // 0x3F2B2A1B1A
        const std::vector<uint8_t> v0_b_msb = { 0x1a, 0x1b, 0x2a, 0x2b, 0x3f };
        const std::vector<uint8_t> v0_b_lsb = { 0xd0, 0xd9, 0x51, 0x59, 0xf8 };
        const uint64_t v0_msb = 0x3F2B2A1B1AU;
        const uint64_t v0_lsb = 0xf85951d9d0U;
        const std::string v0_s_msb = "0b11111100101011001010100001101100011010";  // 0x3F2B2A1B1A
        const std::string v0_s_lsb = "1101000011011001010100010101100111111";     // 0x1A1B2A2B3F -> 0xf85951d9d0 (due to odd nibbles)
        // v0_s_msb:
        // BE:   [111111] 00101011 00101010 00011011 00011010
        // BE: [00111111] 00101011 00101010 00011011 00011010   11111100101011001010100001101100011010  0x3F2B2A1B1A
        //
        // v0_s_lsb:
        // LE: 11010000 11011001 01010001 01011001 [11111]
        // BE: [11111]000 01011001 01010001 11011001 11010000
        std::cout << "v0   (msb) " << jau::toBitString(v0_msb) << std::endl;
        std::cout << "v0_b (msb) " << jau::to_string(v0_b_msb) << std::endl;
        std::cout << "v0_s (msb) " << v0_s_msb << std::endl;
        std::cout << "v0   (lsb) " << jau::toBitString(v0_lsb) << std::endl;
        std::cout << "v0_b (lsb) " << jau::to_string(v0_b_lsb) << std::endl;
        std::cout << "v0_s (lsb) " << v0_s_lsb << std::endl;

        std::vector<uint8_t> v1_b_msb;
        std::vector<uint8_t> v1_b_lsb;
        jau::fromBitString(v1_b_msb, v0_s_msb, jau::bit_order_t::msb);
        jau::fromBitString(v1_b_lsb, v0_s_lsb, jau::bit_order_t::lsb);
        const std::string v1_bs_msb_str = jau::toBitString(v1_b_msb, jau::bit_order_t::msb);
        const std::string v1_bs_lsb_str = jau::toBitString(v1_b_lsb, jau::bit_order_t::msb);
        std::cout << "v1_b  (msb str) " << jau::to_string(v1_b_msb, 16) << std::endl;
        std::cout << "v1_bs (msb str) " << v1_bs_msb_str << std::endl;
        std::cout << "v1_b  (lsb str) " << jau::to_string(v1_b_lsb, 16) << std::endl;
        std::cout << "v1_bs (lsb str) " << v1_bs_lsb_str << std::endl;

        const auto [v1_msb, len1, ok1] = jau::fromBitString(v0_s_msb, jau::bit_order_t::msb);
        const auto [v1_lsb, len2, ok2] = jau::fromBitString(v0_s_lsb, jau::bit_order_t::lsb);
        std::cout << "v1   (msb) " << jau::toBitString(v1_msb) << ", " << jau::toHexString(v1_msb, jau::lb_endian_t::big) << std::endl;
        std::cout << "v1   (lsb) " << jau::toBitString(v1_lsb) << ", " << jau::toHexString(v1_lsb, jau::lb_endian_t::little) << std::endl;

        REQUIRE(v0_msb == v1_msb);
        REQUIRE(v0_lsb == v1_lsb);
        REQUIRE(v0_b_msb == v1_b_msb);
        REQUIRE(v0_b_lsb == v1_b_lsb);
        std::cout << std::endl;
    }
    {
        std::cout << "Even digits (2): " << std::endl;
        const uint64_t v0 = 0b1111111100101011001010100001101100011010U;  // 0xFF2B2A1B1A
        std::string v0_s = jau::toBitString(v0);
        const auto [v0_2, len1, ok1] = jau::fromBitString(v0_s);
        std::cout << "v0_s " << v0_s << std::endl;
        std::cout << "v0_2  " << jau::toBitString(v0_2) << std::endl;
        REQUIRE(v0 == v0_2);
        std::cout << std::endl;
    }
    {
        std::cout << "Even digits (3): " << std::endl;
        std::string v0_0s1 = "0b1111111100101011001010100001101100011010";  // "0xff2b2a1b1a";
        const uint64_t v0_0 = 0b1111111100101011001010100001101100011010U;  // 0xff2b2a1b1aU;
        std::string v0_0s2 = jau::toBitString(v0_0);

        const auto [i0_0s1, len1, ok1] = jau::fromBitString(v0_0s1);
        const auto [i0_0s2, len2, ok2] = jau::fromBitString(v0_0s2);

        std::cout << "v0_0s  " << v0_0s1 << std::endl;
        std::cout << "v0_0s2 " << v0_0s2 << std::endl;

        std::cout << "i0_0s1 " << jau::toBitString(i0_0s1) << std::endl;
        std::cout << "i0_0s2 " << jau::toBitString(i0_0s2) << std::endl;

        REQUIRE(v0_0 == i0_0s1);
        REQUIRE(v0_0 == i0_0s2);
        std::cout << std::endl;
    }
    {
        std::cout << "Odd digits (3): " << std::endl;
        std::string v0_0s1 = "0b111100101011001010100001101100011010";  // 0xf2b2a1b1a";
        const uint64_t v0_0 = 0b111100101011001010100001101100011010U;  // 0xf2b2a1b1aU;
        std::string v0_0s2 = jau::toBitString(v0_0);

        const auto [i0_0s1, len1, ok1] = jau::fromBitString(v0_0s1);
        const auto [i0_0s2, len2, ok2] = jau::fromBitString(v0_0s2);

        std::cout << "v0_0s  " << v0_0s1 << std::endl;
        std::cout << "v0_0s2 " << v0_0s2 << std::endl;

        std::cout << "i0_0s1 " << jau::toBitString(i0_0s1) << std::endl;
        std::cout << "i0_0s2 " << jau::toBitString(i0_0s2) << std::endl;

        REQUIRE(v0_0 == i0_0s1);
        REQUIRE(v0_0 == i0_0s2);
        std::cout << std::endl;
    }
}

TEST_CASE("Integer Type Test Test 50", "[integer][type]") {
    REQUIRE(3_i8 == (int8_t)3);
    REQUIRE(3_u8 == (uint8_t)3);

    REQUIRE(3_i16 == (int16_t)3);
    REQUIRE(3_u16 == (uint16_t)3);

    REQUIRE(3_i32 == (int32_t)3);
    REQUIRE(3_u32 == (uint32_t)3);

    REQUIRE(3_i64 == (int64_t)3);
    REQUIRE(3_u64 == (uint64_t)3);

    REQUIRE(3_iz == (ssize_t)3);
    REQUIRE(3_uz == (size_t)3);

    REQUIRE(3_inz == (jau::snsize_t)3);
    REQUIRE(3_unz == (jau::nsize_t)3);
}
