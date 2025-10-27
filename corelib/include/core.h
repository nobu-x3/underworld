#pragma once

#ifdef __cplusplus
extern "C" {
#endif
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef CORE_EXPORT
#ifdef _MSC_VER
#define COREAPI __declspec(dllexport)
#else
#define COREAPI __attribute__((visibility("default")))
#endif
#else
#ifdef _MSC_VER
#define COREAPI __declspec(dllimport)
#else
#define COREAPI
#endif
#endif

#if defined(__clang__) || defined(__gcc__)
#define SFINLINE __attribute__((always_inline)) inline
#define SFNOINLINE __attribute__((noinline))
#elif defined(_MSC_VER)
#define SFINLINE __forceinline
#define SFNOINLINE __declspec(noinline)
#else
#define SFINLINE static inline
#define SFNOINLINE
#endif

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef float_t f32;
typedef double_t f64;

#if defined(__clang__) || defined(__GNUC__)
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

#define defer __attribute__((cleanup(defer_cleanup))) void (^CONCAT_LINE($deferfn_))(void) = ^
#define nocapture __block

static void defer_cleanup(void *ptr) {
	void (^*fn)(void) = (void (^*)(void))ptr;
	(*fn)();
}
#elif defined(__GNUC__) || defined(__GNUG__)

#define __DEFER__(F, V)                                                                                                                                                            \
	auto void F(int *);                                                                                                                                                            \
	[[gnu::cleanup(F)]] int V;                                                                                                                                                     \
	auto void F(int *)

#define defer __DEFER(__COUNTER__)
#define __DEFER(N) __DEFER_(N)
#define __DEFER_(N) __DEFER__(__DEFER_FUNCTION_##N, __DEFER_VARIABLE_##N)

#endif

#define PI 3.14159265358979323846f
#define TO_RAD(deg) deg *(PI / 180.f)
#define TO_DEG(rad) rad * (180.f / PI)

#ifdef __cplusplus
}
#endif
