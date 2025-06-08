#include "sfstrings.h"
#include "core.h"
#include "logger.h"
#include "memory/sfmemory.h"
#include <cstdarg>
#include <cstdio>

#define USE_STD_STR 0
#if USE_STD_STR
#include <string.h>
#endif

namespace core::string {
u64 length(const char *str) {
#if USE_STD_STR
	return strlen(str);
#else
	u32 length = nlength(str, U32_MAX);
	if (length == U32_MAX) {
		SFWARN("core::string::length is returning U32_MAX. Most likely input string does not contain a null terminator.");
	}
	return length;
#endif
}

u64 nlength(const char *str, u32 max_len) {
	if (!str) {
		return 0;
	}
	u32 length = 0;
	for (; length < max_len; ++length) {
		if (!str[length]) {
			break;
		}
	}
	if (length == U32_MAX) {
		SFWARN("core::string::nlength is returning U32_MAX. Most likely input string does not contain a null terminator.")
	}
	return length;
}

char *duplicate(const char *str) {
	if (!str) {
		SFWARN("string_duplicate called with an empty string. 0/null will be returned.");
		return 0;
	}
	u64 length = string::length(str);
	char *copy = mem::alloc<char>(core::mem::MEMORY_TAG_STRING, length + 1);
	mem::memcpy<char>(copy, str, length);
	copy[length] = 0;
	return copy;
}

void free(const char *str) {
	if (str) {
		// NOTE: Using mem::free instead of aligned version because this might be
		// called without the memory system being initialized (i.e. unit tests).
		u64 length = string::length(str);
		core::mem::free<char>((char *)str, core::mem::MEMORY_TAG_STRING, length + 1);
	} else {
		SFWARN("string_free called with an empty string. Nothing to be done.");
	}
}

i64 strncmp(const char *str0, const char *str1, u32 max_len) {
	if (!str0 && !str1) {
		return 0;
	} else if (!str0 && str1) {
		// Count the first string as 0 and compare against the second, non-empty string.
		return 0 - str1[0];
	} else if (str0 && !str1) {
		// Count the second string as 0. In this case, just return the value of the
		// first char of the first string as str[0] - 0 would just be str[0] anyway.
		return str0[0];
	}
#if USE_STD_STR
	return strncmp(str0, str1, max_len);
#else
	if (!str0 && !str1) {
		return 0; // Technically equal since both are null.
	} else if (!str0 && str1) {
		// Count the first string as 0 and compare against the second, non-empty string.
		return 0 - str1[0];
	} else if (str0 && !str1) {
		// Count the second string as 0. In this case, just return the value of the
		// first char of the first string as str[0] - 0 would just be str[0] anyway.
		return str0[0];
	}
	// Get string lengths, excluding null terminators.
	u32 length_0 = string::nlength(str0, max_len);
	u32 length_1 = string::nlength(str1, max_len);
	// Can only loop through the smallest string's length.
	// Ensure a max of U32_MAX also.
	u32 min_length = SFMIN(SFMIN(max_len, U32_MAX), SFMIN(length_0, length_1));
	// LEFTOFF: This causes failures in some cases but blocks successes in others.
	// Ideally this should always take the null terminator into account in the comparison.
	u32 count = min_length;
	if (min_length < U32_MAX) {
		count += 1;
	}
	for (u32 i = 0; i < count; ++i) {
		if ((!str0[i] || !str1[i]) && i == max_len) {
			return 0;
		}
		i64 result = str0[i] - str1[i];
		if (result) {
			return result;
		}
	}
	// If at the end and no differences were found, should be safe to say they are the same.
	return 0;
#endif
}
i64 strncmpi(const char *str0, const char *str1, u32 max_len) {
	char *lower_0 = 0;
	char *lower_1 = 0;
	// Lowercase both strings and use them for comparison.
	if (str0) {
		lower_0 = string::duplicate(str0);
		string::to_lower(lower_0);
	}
	if (str1) {
		lower_1 = string::duplicate(str1);
		string::to_lower(lower_1);
	}
	i64 result = string::strncmp(lower_0, lower_1, max_len);
	if (lower_0) {
		string::free(lower_0);
	}
	if (lower_1) {
		string::free(lower_1);
	}
	return result;
}

bool is_lower(i32 codepoint) { return (codepoint >= 'a' && codepoint <= 'z') || (codepoint >= 0xE0 && codepoint <= 0xFF); }

bool is_upper(i32 codepoint) { return (codepoint <= 'Z' && codepoint >= 'A') || (codepoint >= 0xC0 && codepoint <= 0xDF); }

bool is_alpha(i32 codepoint) { return ((codepoint >= 'a' && codepoint <= 'z') || (codepoint >= 'A' && codepoint <= 'Z') || (codepoint >= 0xC0 && codepoint <= 0xFF)); }

bool is_numeric(i32 codepoint) { return (codepoint <= '9' && codepoint >= '0'); }

bool is_space(i32 codepoint) {
	switch (codepoint) {
	case ' ':  // regular space
	case '\n': // newline
	case '\r': // carriage return
	case '\f': // form feed
	case '\t': // horizontal tab
	case '\v': // vertical tab
		return true;
	default:
		return false;
	}
}

void to_lower(char *str) {
	for (u32 i = 0; str[i]; ++i) {
		if (is_upper(str[i])) {
			str[i] += ('a' - 'A');
		}
	}
}

void to_upper(char *str) {
	for (u32 i = 0; str[i]; ++i) {
		if (is_lower(str[i])) {
			str[i] += ('a' - 'A');
		}
	}
}

bool equal(const char *str0, const char *str1) {
    return string::strncmp(str0, str1, U32_MAX) == 0;
}

bool equali(const char *str0, const char *str1) {
    return string::strncmpi(str0, str1, U32_MAX) == 0;
}

char* format(const char* format, ...) {
    if (!format) {
        return 0;
    }
    __builtin_va_list arg_ptr;
    va_start(arg_ptr, format);
    char* result = core::string::format_v(format, arg_ptr);
    va_end(arg_ptr);
    return result;
}

char* format_v(const char* format, __builtin_va_list va_listp) {
    if (!format) {
        return 0;
    }

    // Create a copy of the va_listp since vsnprintf can invalidate the elements of the list
    // while finding the required buffer length.
    va_list list_copy;
#ifdef _MSC_VER
    list_copy = va_listp;
#elif defined(SFPLATFORM_APPLE)
    list_copy = va_listp;
#else
    va_copy(list_copy, va_listp);
#endif
    i32 length = vsnprintf(0, 0, format, list_copy);
    va_end(list_copy);
    char* buffer = mem::alloc<char>(core::mem::MEMORY_TAG_STRING, length + 1);
    if (!buffer) {
        return 0;
    }
    vsnprintf(buffer, length + 1, format, va_listp);
    buffer[length] = 0;
    return buffer;
}
} // namespace core::string