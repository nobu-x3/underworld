#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include <stdbool.h>
#include <stddef.h>

#ifdef CORE_EXPORT
    // Exports
    #ifdef _MSC_VER
        #define COREAPI __declspec(dllexport)
    #else
        #define COREAPI __attribute__((visibility("default")))
    #endif
#else
// Imports
    #ifdef _MSC_VER
    /** @brief Import/export qualifier */
        #define COREAPI __declspec(dllimport)
    #else
    /** @brief Import/export qualifier */
        #define COREAPI
    #endif
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef signed char i8;
typedef signed short i16;
typedef signed int i32;
typedef signed long long i64;
typedef float f32;
typedef double f64;

/* #define NULL ((void*)0) */

// Properly define static assertions.
#if defined(__clang__) || defined(__GNUC__)
/** @brief Static assertion */
#define STATIC_ASSERT _Static_assert
#else
#define STATIC_ASSERT static_assert
#endif

#if defined(_DEBUG)
#define SF_DEBUG 1
#define SF_RELEASE 0
#else
#define SF_DEBUG 0
#define SF_RELEASE 1
#endif

// STATIC_ASSERT(sizeof(u8) == 1 && "Expected u8 to be 1 byte.");
// STATIC_ASSERT(sizeof(u16) == 2 && "Expected u16 to be 2 bytes.");
// STATIC_ASSERT(sizeof(u32) == 4 && "Expected u32 to be 4 bytes.");
// STATIC_ASSERT(sizeof(u64) == 8 && "Expected u64 to be 8 bytes.");
// STATIC_ASSERT(sizeof(i8) == 1 && "Expected i8 to be 1 byte.");
// STATIC_ASSERT(sizeof(i16) == 2 && "Expected i16 to be 2 bytes.");
// STATIC_ASSERT(sizeof(i32) == 4 && "Expected i32 to be 4 bytes.");
// STATIC_ASSERT(sizeof(i64) == 8 && "Expected i64 to be 8 bytes.");
// STATIC_ASSERT(sizeof(f32) == 4 && "Expected f32 to be 4 bytes.");
// STATIC_ASSERT(sizeof(f64) == 8 && "Expected f64 to be 8 bytes.");

#define INVALID_ID_U64 18446744073709551615UL
#define INVALID_ID 4294967295U
#define INVALID_ID_U32 INVALID_ID
#define INVALID_ID_U16 65535U
#define INVALID_ID_U8 255U

#define U64_MAX 18446744073709551615UL
#define U32_MAX 4294967295U
#define U16_MAX 65535U
#define U8_MAX 255U
#define U64_MIN 0UL
#define U32_MIN 0U
#define U16_MIN 0U
#define U8_MIN 0U

#define I8_MAX 127
#define I16_MAX 32767
#define I32_MAX 2147483647
#define I64_MAX 9223372036854775807L
#define I8_MIN (-I8_MAX - 1)
#define I16_MIN (-I16_MAX - 1)
#define I32_MIN (-I32_MAX - 1)
#define I64_MIN (-I64_MAX - 1)

/** @brief Gets the number of bytes from amount of gibibytes (GiB) (1024*1024*1024) */
#define GIBIBYTES(amount) ((amount) * 1024ULL * 1024ULL * 1024ULL)
/** @brief Gets the number of bytes from amount of mebibytes (MiB) (1024*1024) */
#define MEBIBYTES(amount) ((amount) * 1024ULL * 1024ULL)
/** @brief Gets the number of bytes from amount of kibibytes (KiB) (1024) */
#define KIBIBYTES(amount) ((amount) * 1024ULL)

/** @brief Gets the number of bytes from amount of gigabytes (GB) (1000*1000*1000) */
#define GIGABYTES(amount) ((amount) * 1000ULL * 1000ULL * 1000ULL)
/** @brief Gets the number of bytes from amount of megabytes (MB) (1000*1000) */
#define MEGABYTES(amount) ((amount) * 1000ULL * 1000ULL)
/** @brief Gets the number of bytes from amount of kilobytes (KB) (1000) */
#define KILOBYTES(amount) ((amount) * 1000ULL)

static inline u64 get_aligned(u64 operand, u64 granularity) { return ((operand + (granularity - 1)) & ~(granularity - 1)); }

#define FLAG_GET(flags, flag) ((flags & flag) == flag)

#define FLAG_SET(flags, flag, enabled) (flags = (enabled ? (flags | flag) : (flags & ~flag)))

#define SFMIN(x, y) (x < y ? x : y)
#define SFMAX(x, y) (x > y ? x : y)

#if defined(__clang__)
#define CCATLN_1(x, y) x##y
#define CCATLN_2(x, y) CCATLN_1(x, y)
#define CONCAT_LINE(x) CCATLN_2(x, __LINE__)

#define defer __attribute__((cleanup(defer_cleanup))) void (^CONCAT_LINE($deferfn_))(void)  = ^
#define nocapture __block

static void defer_cleanup(void *ptr)
{
	void (^*fn)(void) = (void (^*)(void))ptr;
	(*fn)();
}
#elif defined(__GNUC__) || defined(__GNUG__)

#define __DEFER__(F, V)      \
  auto void F(int*);         \
  [[gnu::cleanup(F)]]  int V; \
  auto void F(int*)

#define defer __DEFER(__COUNTER__)
#define __DEFER(N) __DEFER_(N)
#define __DEFER_(N) __DEFER__(__DEFER_FUNCTION_ ## N, __DEFER_VARIABLE_ ## N)

#endif

#ifdef __cplusplus
}
#endif
