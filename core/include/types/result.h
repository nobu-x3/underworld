#pragma once

#include "core.h"
#include "memory/sfmemory.h"
#include "sfstrings.h"

/*
 * RESULT_TYPE(NAME, VALUE_TYPE, ERROR_TYPE, FREE_VALUE_FN, FREE_ERROR_FN)
 *
 * NAME: user-chosen identifier used as the prefix for generated functions and type.
 * VALUE_TYPE: C type for the success variant (e.g. u32, struct foo).
 * ERROR_TYPE: C type for the error variant (e.g. char*, struct err).
 * FREE_VALUE_FN: function pointer identifier to free/cleanup VALUE_TYPE* or NULL.
 * FREE_ERROR_FN: function pointer identifier to free/cleanup ERROR_TYPE* or NULL.
 *
 * Generated API (for NAME = result_u32):
 *   typedef struct result_u32 { int ok; union { VALUE_TYPE value; ERROR_TYPE error; } u; } result_u32;
 *   static inline result_u32 result_u32_ok(VALUE_TYPE v);
 *   static inline result_u32 result_u32_ok_default(void);
 *   static inline result_u32 result_u32_err(ERROR_TYPE e);
 *   static inline int result_u32_has_value(const result_u32 *r);
 *   static inline int result_u32_has_error(const result_u32 *r);
 *   static inline VALUE_TYPE result_u32_value(const result_u32 *r);
 *   static inline ERROR_TYPE result_u32_error(const result_u32 *r);
 *   static inline void result_u32_destroy(result_u32 *r);  // calls FREE_* if non-NULL
 *
 * Notes:
 * - Ownership: if ERROR_TYPE (or VALUE_TYPE) contains pointers / heap data, provide a destructor.
 * - You may pass NULL for FREE_* if no cleanup is required.
 */
#define RESULT_TYPE(NAME, VALUE_TYPE, ERROR_TYPE, FREE_VALUE_FN, FREE_ERROR_FN)                                                                                                    \
	typedef struct NAME {                                                                                                                                                          \
		int ok;                                                                                                                                                                    \
		union {                                                                                                                                                                    \
			VALUE_TYPE value;                                                                                                                                                      \
			ERROR_TYPE error;                                                                                                                                                      \
		} u;                                                                                                                                                                       \
	} NAME;                                                                                                                                                                        \
                                                                                                                                                                                   \
	static inline NAME NAME##_ok(VALUE_TYPE v) {                                                                                                                                   \
		NAME r;                                                                                                                                                                    \
		r.ok = 1;                                                                                                                                                                  \
		r.u.value = v;                                                                                                                                                             \
		return r;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	static inline NAME NAME##_ok_default(void) {                                                                                                                                   \
		NAME r;                                                                                                                                                                    \
		r.ok = 1;                                                                                                                                                                  \
		sfmemset(&r.u.value, 0, sizeof(VALUE_TYPE));                                                                                                                               \
		return r;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	static inline NAME NAME##_err(ERROR_TYPE e) {                                                                                                                                  \
		NAME r;                                                                                                                                                                    \
		r.ok = 0;                                                                                                                                                                  \
		r.u.error = e;                                                                                                                                                             \
		return r;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	static inline int NAME##_has_value(const NAME *r) { return r->ok != 0; }                                                                                                       \
	static inline int NAME##_has_error(const NAME *r) { return r->ok == 0; }                                                                                                       \
                                                                                                                                                                                   \
	static inline VALUE_TYPE NAME##_value(const NAME *r) { return r->u.value; }                                                                                                    \
	static inline ERROR_TYPE NAME##_error(const NAME *r) { return r->u.error; }                                                                                                    \
                                                                                                                                                                                   \
	static inline void NAME##_destroy(NAME *r) {                                                                                                                                   \
		if (!r)                                                                                                                                                                    \
			return;                                                                                                                                                                \
		if (r->ok) {                                                                                                                                                               \
			/* call provided free function if non-NULL */                                                                                                                          \
			void (*_free_val)(VALUE_TYPE *) = (void (*)(VALUE_TYPE *))(FREE_VALUE_FN);                                                                                             \
			if (_free_val)                                                                                                                                                         \
				_free_val(&r->u.value);                                                                                                                                            \
		} else {                                                                                                                                                                   \
			void (*_free_err)(ERROR_TYPE *) = (void (*)(ERROR_TYPE *))(FREE_ERROR_FN);                                                                                             \
			if (_free_err)                                                                                                                                                         \
				_free_err(&r->u.error);                                                                                                                                            \
		}                                                                                                                                                                          \
		/* clear tag to indicate invalidated object (optional) */                                                                                                                  \
		r->ok = 0;                                                                                                                                                                 \
	}

RESULT_TYPE(result, u32, char *, NULL, string_free);
