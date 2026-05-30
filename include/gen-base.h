#pragma once

#if !defined(__cplusplus)
#error "C++ is required"
#endif

#if defined(_WIN32)
#define GEN_WINDOWS
#else
#define GEN_UNIX
#if defined(__linux__)
#define GEN_LINUX
#elif defined(__APPLE__)
#define GEN_APPLE
#elif defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__)
#define GEN_BSD
#endif
#endif

#if defined(_MSC_VER)
#define GEN_COMPILER_MSVC
#include <intrin.h>
#define _CRT_NONSTDC_NO_WARNINGS
#define _CRT_SECURE_NO_DEPRECATE
#define _CRT_SECURE_NO_WARNINGS
#define _CRT_NO_VA_START_VALIDATION
#endif

#if defined(__clang__)
#define GEN_COMPILER_CLANG
#endif

#if defined(__GNUC__) && !defined(__clang__)
#define GEN_COMPILER_GCC
#endif

#if defined(GEN_COMPILER_CLANG) || defined(GEN_COMPILER_GCC)
#define GEN_COMPILER_GNU_LIKE
#endif

#if defined(GEN_COMPILER_GNU_LIKE)
#define _forceinline inline __attribute__((always_inline))
#define _noinline __attribute__((noinline))
#elif defined(GEN_COMPILER_MSVC)
#define _forceinline __forceinline
#define _noinline __declspec(noinline)
#else
#define _forceinline inline
#define _noinline
#endif

#ifdef GEN_COMPILER_MSVC
// in MSVC, unless /Zc:__cplusplus is used, __cplusplus is always 199711L
#define GEN_CPPVER _MSVC_LANG
#else
// standard __cplusplus macro
#define GEN_CPPVER __cplusplus
#endif

#if GEN_CPPVER < 201703L // C++17
#error "At least C++17 is required"
#endif

#define GEN_BASE

#if defined(__has_cpp_attribute) && __has_cpp_attribute(likely)
#define _likely(x) (x) [[likely]]
#define _unlikely(x) (x) [[unlikely]]
#elif defined(__GNUC__) || defined(__clang__)
#define _likely(x) (__builtin_expect(!!(x), 1))
#define _unlikely(x) (__builtin_expect(!!(x), 0))
#else
#define _likely(x) (x)
#define _unlikely(x) (x)
#endif

#include <iostream>
#include <string>
#include <cstdlib>
#include <cstdint>
#include <cassert>
#include <utility>

// simplified typenames
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

using std::size_t;

#ifndef GEN_NO_INT128

#ifdef __SIZEOF_INT128__

typedef __int128 i128;
typedef unsigned __int128 u128;

#else

#error "cannot find a int128 implementation"

#endif

#endif

static inline int gen_clz8(u8 x) {
    if (x == 0) return 8;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_clz((unsigned int) x) - 24;
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanReverse(&index, (unsigned long) x);
    return 7 ^ (int) index;
#else
    int r = 0;
    if (!(x & 0xF0)) r += 4, x <<= 4;
    if (!(x & 0xC0)) r += 2, x <<= 2;
    if (!(x & 0x80)) r += 1, x <<= 1;
    return r;
#endif
}

static inline int gen_clz16(u16 x) {
    if (x == 0) return 16;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_clz((unsigned int) x) - 16;
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanReverse(&index, (unsigned long) x);
    return 15 ^ (int) index;
#else
    int r = 0;
    if (!(x & 0xFF00)) r += 8, x <<= 8;
    if (!(x & 0xF000)) r += 4, x <<= 4;
    if (!(x & 0xC000)) r += 2, x <<= 2;
    if (!(x & 0x8000)) r += 1, x <<= 1;
    return r;
#endif
}

static inline int gen_clz32(u32 x) {
    if (x == 0) return 32;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_clz(x);
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanReverse(&index, (unsigned long) x);
    return 31 ^ (int) index;
#else
    int r = 0;
    if (!(x & 0xFFFF0000)) r += 16, x <<= 16;
    if (!(x & 0xFF000000)) r += 8, x <<= 8;
    if (!(x & 0xF0000000)) r += 4, x <<= 4;
    if (!(x & 0xC0000000)) r += 2, x <<= 2;
    if (!(x & 0x80000000)) r += 1, x <<= 1;
    return r;
#endif
}

static inline int gen_clz64(u64 x) {
    if (x == 0) return 64;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_clzll(x);
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanReverse64(&index, x);
    return 63 ^ (int) index;
#else
    int r = 0;
    if (!(x & 0xFFFFFFFF00000000)) r += 32, x <<= 32;
    if (!(x & 0xFFFF000000000000)) r += 16, x <<= 16;
    if (!(x & 0xFF00000000000000)) r += 8, x <<= 8;
    if (!(x & 0xF000000000000000)) r += 4, x <<= 4;
    if (!(x & 0xC000000000000000)) r += 2, x <<= 2;
    if (!(x & 0x8000000000000000)) r += 1, x <<= 1;
    return r;
#endif
}

static inline int gen_ctz8(u8 x) {
    if (x == 0) return 8;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_ctz((unsigned int) x);
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanForward(&index, (unsigned long) x);
    return (int) index;
#else
    int r = 7;
    x &= ~x + 1;
    if (x & 0x0F) r -= 4;
    if (x & 0x33) r -= 2;
    if (x & 0x55) r -= 1;
    return r;
#endif
}

static inline int gen_ctz16(u16 x) {
    if (x == 0) return 16;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_ctz((unsigned int) x);
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanForward(&index, (unsigned long) x);
    return (int) index;
#else
    int r = 15;
    x &= ~x + 1;
    if (x & 0x00FF) r -= 8;
    if (x & 0x0F0F) r -= 4;
    if (x & 0x3333) r -= 2;
    if (x & 0x5555) r -= 1;
    return r;
#endif
}

static inline int gen_ctz32(u32 x) {
    if (x == 0) return 32;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_ctz(x);
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanForward(&index, (unsigned long) x);
    return (int) index;
#else
    int r = 31;
    x &= ~x + 1;
    if (x & 0x0000FFFF) r -= 16;
    if (x & 0x00FF00FF) r -= 8;
    if (x & 0x0F0F0F0F) r -= 4;
    if (x & 0x33333333) r -= 2;
    if (x & 0x55555555) r -= 1;
    return r;
#endif
}

static inline int gen_ctz64(u64 x) {
    if (x == 0) return 64;
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_ctzll(x);
#elif defined(GEN_COMPILER_MSVC)
    unsigned long index = 0;
    _BitScanForward64(&index, x);
    return (int) index;
#else
    int r = 63;
    x &= ~x + 1;
    if (x & 0x00000000FFFFFFFF) r -= 32;
    if (x & 0x0000FFFF0000FFFF) r -= 16;
    if (x & 0x00FF00FF00FF00FF) r -= 8;
    if (x & 0x0F0F0F0F0F0F0F0F) r -= 4;
    if (x & 0x3333333333333333) r -= 2;
    if (x & 0x5555555555555555) r -= 1;
    return r;
#endif
}

static inline int gen_popcnt8(u8 x) {
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_popcount((unsigned int) x);
#elif defined(GEN_COMPILER_MSVC)
    return (int) __popcnt((unsigned int) x);
#else
    x = (x & 0x55) + ((x >> 1) & 0x55);
    x = (x & 0x33) + ((x >> 2) & 0x33);
    x = (x & 0x0F) + ((x >> 4) & 0x0F);
    return x;
#endif
}

static inline int gen_popcnt16(u16 x) {
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_popcount((unsigned int) x);
#elif defined(GEN_COMPILER_MSVC)
    return (int) __popcnt((unsigned int) x);
#else
    x = (x & 0x5555) + ((x >> 1) & 0x5555);
    x = (x & 0x3333) + ((x >> 2) & 0x3333);
    x = (x & 0x0F0F) + ((x >> 4) & 0x0F0F);
    x = (x & 0x00FF) + ((x >> 8) & 0x00FF);
    return x;
#endif
}

static inline int gen_popcnt32(u32 x) {
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_popcount(x);
#elif defined(GEN_COMPILER_MSVC)
    return (int) __popcnt(x);
#else
    x = (x & 0x55555555) + ((x >> 1) & 0x55555555);
    x = (x & 0x33333333) + ((x >> 2) & 0x33333333);
    x = (x & 0x0F0F0F0F) + ((x >> 4) & 0x0F0F0F0F);
    x = (x & 0x00FF00FF) + ((x >> 8) & 0x00FF00FF);
    x = (x & 0x0000FFFF) + ((x >> 16) & 0x0000FFFF);
    return x;
#endif
}

static inline int gen_popcnt64(u64 x) {
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_popcountll(x);
#elif defined(GEN_COMPILER_MSVC)
    return (int) __popcnt64(x);
#else
    x = (x & 0x5555555555555555) + (x >> 1  & 0x5555555555555555);
    x = (x & 0x3333333333333333) + (x >> 2  & 0x3333333333333333);
    x = (x & 0x0F0F0F0F0F0F0F0F) + (x >> 4  & 0x0F0F0F0F0F0F0F0F);
    x = (x & 0x00FF00FF00FF00FF) + (x >> 8  & 0x00FF00FF00FF00FF);
    x = (x & 0x0000FFFF0000FFFF) + (x >> 16 & 0x0000FFFF0000FFFF);
    x = (x & 0x00000000FFFFFFFF) + (x >> 32 & 0x00000000FFFFFFFF);
    return x;
#endif
}

static inline int gen_parity8(u8 x) {
    x ^= x >> 4;
    x &= 0x0F;
    return (0x6996 >> x) & 1;
}

static inline int gen_parity16(u16 x) {
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_parity((unsigned int) x);
#elif defined(GEN_COMPILER_MSVC)
    return (int) __popcnt((unsigned int) x) & 1;
#else
    x ^= x >> 8;
    x ^= x >> 4;
    x &= 0x0F;
    return (0x6996 >> x) & 1;
#endif
}

static inline int gen_parity32(u32 x) {
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_parity((unsigned int) x);
#elif defined(GEN_COMPILER_MSVC)
    return (int) __popcnt(x) & 1;
#else
    x ^= x >> 16;
    x ^= x >> 8;
    x ^= x >> 4;
    x &= 0x0F;
    return (0x6996 >> x) & 1;
#endif
}

static inline int gen_parity64(u64 x) {
#if defined(GEN_COMPILER_GNU_LIKE)
    return __builtin_parityll(x);
#elif defined(GEN_COMPILER_MSVC)
    return (int) __popcnt64(x) & 1;
#else
    x ^= x >> 32;
    x ^= x >> 16;
    x ^= x >> 8;
    x ^= x >> 4;
    x &= 0x0F;
    return (0x6996 >> x) & 1;
#endif
}

#ifndef GEN_NO_INT128

static inline int gen_clz128(u128 x) {
    if (x == 0) return 128;
    u64 hi = (u64) (x >> 64);
    return hi ? gen_clz64(hi) : 64 + gen_clz64((u64) x);
}

static inline int gen_ctz128(u128 x) {
    if (x == 0) return 128;
    u64 lo = (u64) x;
    return lo ? gen_ctz64(lo) : 64 + gen_ctz64((u64) (x >> 64));
}

static inline int gen_popcnt128(u128 x) {
    return gen_popcnt64((u64) x) + gen_popcnt64((u64) (x >> 64));
}

static inline int gen_parity128(u128 x) {
    return gen_parity64((u64) x) ^ gen_parity64((u64) (x >> 64));
}

#endif

// some other type aliases
typedef long long ll;
typedef unsigned long long ull;

inline constexpr struct _none_t { inline explicit _none_t() = default; } _none;

[[noreturn]] static inline void gen_unreachable() {
#if defined(__cpp_lib_unreachable) && __cpp_lib_unreachable >= 202202L
    std::unreachable();
#elif defined(GEN_COMPILER_GNU_LIKE)
    __builtin_unreachable();
#elif defined(GEN_COMPILER_MSVC)
    __assume(0);
#endif
    assert(false && "Reached unreachable code");
    abort();
}

// custom assert
#define gen_assert(cond, msg) ((void) (!(cond) && (err(msg), 0)))

// Problem name and standard program name
inline std::string problemName;