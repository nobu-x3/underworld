#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "core.h"

/**
 * @brief Gets the number of bytes of the given string, minus the null terminator.
 *
 * NOTE: For strings without a null terminator, use nlength instead.
 *
 * @param str The string whose length to obtain.
 * @returns The length of the string.
 */
COREAPI u64 string_length(const char *str);

/**
 * @brief Gets the number of bytes of the given string, minus the null terminator, but at most max_len.
 * This function only ever looks at the bytes pointed to in str up until, but never beyond, max_len - 1.
 *
 * @param str The string whose length to obtain.
 * @param max_len The maximum number of bytes to examine in the string.
 * @returns The length of the string, at most max_len.
 */
COREAPI u64 string_nlength(const char *str, u32 max_len);

/**
 * @brief Duplicates the provided string. Note that this allocates new memory,
 * which should be freed by the caller.
 * @param str The string to be duplicated.
 * @returns A pointer to a newly-created character array (string).
 */
COREAPI char *string_duplicate(const char *str);

/**
 * @brief Frees the memory of the given string.
 *
 * @param str The string to be freed.
 */
COREAPI void string_free(const char *str);

COREAPI i64 sfstrncmp(const char *str0, const char *str1, u32 max_len);

COREAPI i32 sfstrcmp(const char *str0, const char *str1);

COREAPI i64 strncmpi(const char *str0, const char *str1, u32 max_len);

/**
 * @brief Case-sensitive string comparison.
 * @param str0 The first string to be compared.
 * @param str1 The second string to be compared.
 * @returns True if the same, otherwise false.
 */
COREAPI bool string_equal(const char *str0, const char *str1);

/**
 * @brief Case-insensitive string comparison.
 * @param str0 The first string to be compared.
 * @param str1 The second string to be compared.
 * @returns True if the same, otherwise false.
 */
COREAPI bool string_equali(const char *str0, const char *str1);

/**
 * @brief Performs string formatting against the given format string and parameters.
 * NOTE: that this performs a dynamic allocation and should be freed by the caller.
 *
 * @param format The format string to use for the operation
 * @param ... The format arguments.
 * @returns The newly-formatted string (dynamically allocated).
 */
COREAPI char *string_format(const char *format, ...);

/**
 * @brief Performs variadic string formatting against the given format string and va_list.
 * NOTE: that this performs a dynamic allocation and should be freed by the caller.
 *
 * @param format The string to be formatted.
 * @param va_list The variadic argument list.
 * @returns The newly-formatted string (dynamically allocated).
 */
COREAPI char *string_format_v(const char *format, __builtin_va_list va_list);

COREAPI void string_to_lower(char *str);
COREAPI void string_to_upper(char *str);

COREAPI bool is_lower(i32 c);
COREAPI bool is_upper(i32 c);
COREAPI bool is_alpha(i32 c);
COREAPI bool is_numeric(i32 c);
COREAPI bool is_space(i32 c);

#ifdef __cplusplus
}
#endif
