#pragma once

#include "core.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ----------------------
   Helper default hashes
   ---------------------- */

/* 64-bit FNV-1a for strings (C string: char*) */
SFINLINE size_t hashmap_default_hash_str(const char *s) {
	if (!s)
		return 0;
	uint64_t h = 14695981039346656037ULL;
	while (*s) {
		h ^= (unsigned char)*s++;
		h *= 1099511628211ULL;
	}
	return (size_t)h;
}

/* equality for c-strings */
SFINLINE int hashmap_default_eq_str(const char *a, const char *b) {
	if (a == b)
		return 1;
	if (!a || !b)
		return 0;
	return strcmp(a, b) == 0;
}

/* hash for integer types (promote to uintptr_t) */
#define HASHMAP_INT_HASH(x) ((size_t)((uintptr_t)(x)*11400714819323198485ULL))

/* equality for integer types */
#define HASHMAP_INT_EQ(a, b) ((a) == (b))

/* default no-op free functions (pass NULL to macro or use these) */
SFINLINE void hashmap_noop_free(void *p) { (void)p; }

/* ----------------------
   Main macro
   ---------------------- */

/*
 * HASHMAP_TYPE(
 *   NAME,
 *   KEY_TYPE,
 *   VALUE_TYPE,
 *   KEY_HASH_FN,   // signature: size_t fn(const KEY_TYPE *k)
 *   KEY_EQ_FN,     // signature: int fn(const KEY_TYPE *a, const KEY_TYPE *b) -> 1 equal
 *   KEY_FREE_FN,   // signature: void fn(KEY_TYPE *k) or NULL
 *   VALUE_FREE_FN  // signature: void fn(VALUE_TYPE *v) or NULL
 * )
 *
 * Ownership note:
 *   After calling NAME##_insert(m, key, val) the map owns the stored key and value.
 *   For pointer types (e.g. char*), you must pass an owned heap pointer (like strdup(key)),
 *   otherwise the map will try to free it on removal/destroy (if you passed a destructor).
 */
#define HASHMAP_TYPE(NAME, KEY_TYPE, VALUE_TYPE, KEY_HASH_FN, KEY_EQ_FN, KEY_FREE_FN, VALUE_FREE_FN)                                                                               \
	/* states: 0 = EMPTY, 1 = OCCUPIED, 2 = DELETED */                                                                                                                             \
	typedef struct NAME##_entry {                                                                                                                                                  \
		KEY_TYPE key;                                                                                                                                                              \
		VALUE_TYPE val;                                                                                                                                                            \
		unsigned char state;                                                                                                                                                       \
	} NAME##_entry;                                                                                                                                                                \
                                                                                                                                                                                   \
	typedef struct NAME {                                                                                                                                                          \
		size_t capacity;                                                                                                                                                           \
		size_t count;                                                                                                                                                              \
		size_t tombstones;                                                                                                                                                         \
		NAME##_entry *entries;                                                                                                                                                     \
	} NAME;                                                                                                                                                                        \
                                                                                                                                                                                   \
	SFINLINE void NAME##_init(NAME *m) {                                                                                                                                           \
		assert(m);                                                                                                                                                                 \
		m->capacity = 8;                                                                                                                                                           \
		m->count = 0;                                                                                                                                                              \
		m->tombstones = 0;                                                                                                                                                         \
		m->entries = (NAME##_entry *)sfcalloc(MEMORY_TAG_HASHTABLE, m->capacity * sizeof(NAME##_entry));                                                                           \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE void NAME##_clear_and_free(NAME *m) {                                                                                                                                 \
		if (!m || !m->entries) {                                                                                                                                                   \
			return;                                                                                                                                                                \
		}                                                                                                                                                                          \
		for (size_t i = 0; i < m->capacity; ++i) {                                                                                                                                 \
			NAME##_entry *e = &m->entries[i];                                                                                                                                      \
			if (e->state == 1) {                                                                                                                                                   \
				if (KEY_FREE_FN)                                                                                                                                                   \
					(KEY_FREE_FN)(&e->key);                                                                                                                                        \
				if (VALUE_FREE_FN)                                                                                                                                                 \
					(VALUE_FREE_FN)(&e->val);                                                                                                                                      \
			}                                                                                                                                                                      \
		}                                                                                                                                                                          \
		sffree(m->entries, MEMORY_TAG_HASHTABLE, sizeof(NAME##_entry) * m->capacity);                                                                                              \
		m->entries = NULL;                                                                                                                                                         \
		m->capacity = 0;                                                                                                                                                           \
		m->count = 0;                                                                                                                                                              \
		m->tombstones = 0;                                                                                                                                                         \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE void NAME##_destroy(NAME *m) {                                                                                                                                        \
		if (!m)                                                                                                                                                                    \
			return;                                                                                                                                                                \
		NAME##_clear_and_free(m);                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	/* internal: compute index and find slot for key: returns idx and sets found flag */                                                                                           \
	SFINLINE size_t NAME##_find_slot(const NAME *m, const KEY_TYPE *key, int *found) {                                                                                             \
		size_t cap = m->capacity;                                                                                                                                                  \
		size_t h = (KEY_HASH_FN ? (KEY_HASH_FN)(key) : (size_t)0);                                                                                                                 \
		size_t idx = h & (cap - 1);                                                                                                                                                \
		ssize_t first_tombstone = -1;                                                                                                                                              \
		for (;;) {                                                                                                                                                                 \
			NAME##_entry *e = &m->entries[idx];                                                                                                                                    \
			if (e->state == 0) { /* EMPTY */                                                                                                                                       \
				if (first_tombstone != -1) {                                                                                                                                       \
					*found = 0;                                                                                                                                                    \
					return (size_t)first_tombstone;                                                                                                                                \
				} else {                                                                                                                                                           \
					*found = 0;                                                                                                                                                    \
					return idx;                                                                                                                                                    \
				}                                                                                                                                                                  \
			} else if (e->state == 1) { /* OCCUPIED */                                                                                                                             \
				if ((KEY_EQ_FN ? (KEY_EQ_FN)(&e->key, key) : 0)) {                                                                                                                 \
					*found = 1;                                                                                                                                                    \
					return idx;                                                                                                                                                    \
				}                                                                                                                                                                  \
			} else if (e->state == 2) { /* DELETED */                                                                                                                              \
				if (first_tombstone == -1)                                                                                                                                         \
					first_tombstone = (ssize_t)idx;                                                                                                                                \
			}                                                                                                                                                                      \
			idx = (idx + 1) & (cap - 1);                                                                                                                                           \
		}                                                                                                                                                                          \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	/* internal: rehash into larger table */                                                                                                                                       \
	SFINLINE int NAME##_rehash(NAME *m, size_t new_capacity) {                                                                                                                     \
		NAME##_entry *old = m->entries;                                                                                                                                            \
		size_t old_cap = m->capacity;                                                                                                                                              \
		NAME##_entry *tmp = (NAME##_entry *)sfcalloc(MEMORY_TAG_HASHTABLE, new_capacity * sizeof(NAME##_entry));                                                                   \
		if (!tmp)                                                                                                                                                                  \
			return 0;                                                                                                                                                              \
		m->entries = tmp;                                                                                                                                                          \
		m->capacity = new_capacity;                                                                                                                                                \
		m->count = 0;                                                                                                                                                              \
		m->tombstones = 0;                                                                                                                                                         \
		for (size_t i = 0; i < old_cap; ++i) {                                                                                                                                     \
			NAME##_entry *e = &old[i];                                                                                                                                             \
			if (e->state == 1) {                                                                                                                                                   \
				/* move key & val into new table (no frees) */                                                                                                                     \
				int found = 0;                                                                                                                                                     \
				size_t idx = NAME##_find_slot(m, &e->key, &found);                                                                                                                 \
				NAME##_entry *ne = &m->entries[idx];                                                                                                                               \
				ne->key = e->key;                                                                                                                                                  \
				ne->val = e->val;                                                                                                                                                  \
				ne->state = 1;                                                                                                                                                     \
				m->count++;                                                                                                                                                        \
			}                                                                                                                                                                      \
		}                                                                                                                                                                          \
		/* free old buffer without freeing moved keys/values */                                                                                                                    \
		sffree(old, MEMORY_TAG_HASHTABLE, sizeof(NAME##_entry) * old_cap);                                                                                                         \
		return 1;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE int NAME##_reserve(NAME *m, size_t min_capacity) {                                                                                                                    \
		if (m->capacity >= min_capacity)                                                                                                                                           \
			return 1;                                                                                                                                                              \
		/* round up to power of two */                                                                                                                                             \
		size_t cap = 1;                                                                                                                                                            \
		while (cap < min_capacity)                                                                                                                                                 \
			cap <<= 1;                                                                                                                                                             \
		return NAME##_rehash(m, cap);                                                                                                                                              \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE size_t NAME##_size(const NAME *m) { return m->count; }                                                                                                                \
                                                                                                                                                                                   \
	SFINLINE int NAME##_insert(NAME *m, KEY_TYPE key, VALUE_TYPE val) {                                                                                                            \
		if (!m->entries) {                                                                                                                                                         \
			NAME##_init(m);                                                                                                                                                        \
		}                                                                                                                                                                          \
		/* grow if load factor > 0.7 */                                                                                                                                            \
		if ((m->count + m->tombstones) * 10 >= m->capacity * 7) {                                                                                                                  \
			if (!NAME##_rehash(m, m->capacity * 2))                                                                                                                                \
				return 0;                                                                                                                                                          \
		}                                                                                                                                                                          \
		int found = 0;                                                                                                                                                             \
		size_t idx = NAME##_find_slot(m, &key, &found);                                                                                                                            \
		NAME##_entry *e = &m->entries[idx];                                                                                                                                        \
		if (found) {                                                                                                                                                               \
			/* replace value: free old value first */                                                                                                                              \
			if (VALUE_FREE_FN)                                                                                                                                                     \
				(VALUE_FREE_FN)(&e->val);                                                                                                                                          \
			e->val = val;                                                                                                                                                          \
			return 2; /* updated */                                                                                                                                                \
		} else {                                                                                                                                                                   \
			/* new insert */                                                                                                                                                       \
			if (e->state == 2) { /* reusing tombstone */                                                                                                                           \
				m->tombstones--;                                                                                                                                                   \
			}                                                                                                                                                                      \
			e->key = key;                                                                                                                                                          \
			e->val = val;                                                                                                                                                          \
			e->state = 1;                                                                                                                                                          \
			m->count++;                                                                                                                                                            \
			return 1;                                                                                                                                                              \
		}                                                                                                                                                                          \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE VALUE_TYPE *NAME##_get(NAME *m, const KEY_TYPE *key) {                                                                                                                \
		if (!m->entries)                                                                                                                                                           \
			return NULL;                                                                                                                                                           \
		int found = 0;                                                                                                                                                             \
		size_t idx = NAME##_find_slot(m, key, &found);                                                                                                                             \
		if (found)                                                                                                                                                                 \
			return &m->entries[idx].val;                                                                                                                                           \
		return NULL;                                                                                                                                                               \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE int NAME##_contains(NAME *m, const KEY_TYPE *key) { return NAME##_get(m, key) != NULL; }                                                                              \
                                                                                                                                                                                   \
	SFINLINE int NAME##_remove(NAME *m, const KEY_TYPE *key) {                                                                                                                     \
		if (!m->entries)                                                                                                                                                           \
			return 0;                                                                                                                                                              \
		int found = 0;                                                                                                                                                             \
		size_t idx = NAME##_find_slot(m, key, &found);                                                                                                                             \
		if (!found)                                                                                                                                                                \
			return 0;                                                                                                                                                              \
		NAME##_entry *e = &m->entries[idx];                                                                                                                                        \
		/* call destructors */                                                                                                                                                     \
		if (KEY_FREE_FN)                                                                                                                                                           \
			(KEY_FREE_FN)(&e->key);                                                                                                                                                \
		if (VALUE_FREE_FN)                                                                                                                                                         \
			(VALUE_FREE_FN)(&e->val);                                                                                                                                              \
		e->state = 2; /* tombstone */                                                                                                                                              \
		m->count--;                                                                                                                                                                \
		m->tombstones++;                                                                                                                                                           \
		return 1;                                                                                                                                                                  \
	}                                                                                                                                                                              \
                                                                                                                                                                                   \
	SFINLINE void NAME##_for_each(NAME *m, void (*fn)(KEY_TYPE * k, VALUE_TYPE * v, void *ud), void *ud) {                                                                         \
		if (!m || !m->entries)                                                                                                                                                     \
			return;                                                                                                                                                                \
		for (size_t i = 0; i < m->capacity; ++i) {                                                                                                                                 \
			NAME##_entry *e = &m->entries[i];                                                                                                                                      \
			if (e->state == 1) {                                                                                                                                                   \
				fn(&e->key, &e->val, ud);                                                                                                                                          \
			}                                                                                                                                                                      \
		}                                                                                                                                                                          \
	}

SFINLINE u64 u64_hash(const u64 *k) { return HASHMAP_INT_HASH(*k); }
SFINLINE int u64_eq(const u64 *a, const u64 *b) { return HASHMAP_INT_EQ(*a, *b); }
