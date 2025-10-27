#pragma once

#include "core.h"
#include "memory/sfmemory.h"
#include "sfstrings.h"
/*
 * - Ownership: if ERROR_TYPE (or VALUE_TYPE) contains pointers / heap data, provide a destructor.
 * - You may pass NULL for FREE_* if no cleanup is required.
 */
#define RESULT_TYPE(NAME, VALUE_TYPE, ERROR_TYPE, FREE_VALUE_FN, FREE_ERROR_FN)                                                                                                    \
	typedef struct NAME {                                                                                                                                                          \
		int ok;                                                                                                                                                                    \
		union {                                                                                                                                                                    \
			VALUE_TYPE value;                                                                                                                                                      \
			ERROR_TYPE error;                                                                                                                                                      \
		};                                                                                                                                                                         \
	} NAME;                                                                                                                                                                        \
                                                                                                                                                                                   \
	SFINLINE NAME NAME##_ok(VALUE_TYPE v) {                                                                                                                                        \
		NAME r;                                                                                                                                                                    \
		r.ok = 1;                                                                                                                                                                  \
		r.value = v;                                                                                                                                                               \
		return r;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE NAME NAME##_ok_default(void) {                                                                                                                                        \
		NAME r;                                                                                                                                                                    \
		r.ok = 1;                                                                                                                                                                  \
		sfmemset(&r.value, 0, sizeof(VALUE_TYPE));                                                                                                                                 \
		return r;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE NAME NAME##_err(ERROR_TYPE e) {                                                                                                                                       \
		NAME r;                                                                                                                                                                    \
		r.ok = 0;                                                                                                                                                                  \
		r.error = e;                                                                                                                                                               \
		return r;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE int NAME##_has_value(const NAME *r) { return r->ok != 0; }                                                                                                            \
	SFINLINE int NAME##_has_error(const NAME *r) { return r->ok == 0; }                                                                                                            \
                                                                                                                                                                                   \
	SFINLINE VALUE_TYPE NAME##_value(const NAME *r) { return r->value; }                                                                                                           \
	SFINLINE ERROR_TYPE NAME##_error(const NAME *r) { return r->error; }                                                                                                           \
                                                                                                                                                                                   \
	SFINLINE void NAME##_destroy(NAME *r) {                                                                                                                                        \
		if (!r)                                                                                                                                                                    \
			return;                                                                                                                                                                \
		if (r->ok) {                                                                                                                                                               \
			/* call provided free function if non-NULL */                                                                                                                          \
			void (*_free_val)(VALUE_TYPE *) = (void (*)(VALUE_TYPE *))(FREE_VALUE_FN);                                                                                             \
			if (_free_val)                                                                                                                                                         \
				_free_val(&r->value);                                                                                                                                              \
		} else {                                                                                                                                                                   \
			void (*_free_err)(ERROR_TYPE *) = (void (*)(ERROR_TYPE *))(FREE_ERROR_FN);                                                                                             \
			if (_free_err)                                                                                                                                                         \
				_free_err(&r->error);                                                                                                                                              \
		}                                                                                                                                                                          \
		/* clear tag to indicate invalidated object (optional) */                                                                                                                  \
		r->ok = 0;                                                                                                                                                                 \
	}

RESULT_TYPE(result, u32, char *, NULL, string_free);
