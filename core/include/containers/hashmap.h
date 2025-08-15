#pragma once
// Opaque hashmap type
#include "core.h"
#include <stddef.h>

typedef struct hashmap hashmap_t;

COREAPI u64 fnv1a_hash(const void *key);

//////////// Comparison Functions ////////////////////

// Pointer comparison
COREAPI int ptr_equals(const void *a, const void *b);

//////////////////////////////////////////////////////

// Function pointer types for hashing and key comparison
typedef u64 (*hash_func)(const void *key);
typedef int (*equals_func)(const void *a, const void *b);
typedef void *(*copy_func)(const void *);

/**
 * @brief Create a new hashmap.
 * @param init_capacity Initial number of buckets. (will be rounded up to a power of two)
 * @param hf Hash function for keys.
 * @param eq Equality function for keys.
 * */
COREAPI hashmap_t *hashmap_create(u64 init_capacity, hash_func hf, equals_func eq);

/**
 * @brief Destroy the hashmap, freeing all memory.
 * @param destroy_key Optional; if non-NULL, called on each stored key before freeing.
 * @param destroy_val Optional; if non-NULL, called on each stored value before freeing.
 * */
COREAPI void hashmap_destroy(hashmap_t *map, void (*destroy_key)(void *), void (*destroy_val)(void *));

/**
 * @brief Insert or update a key/value pair. The map takes ownership of key and val pointers.
 * @param key User‐owned pointers.
 * @param val User‐owned pointers.
 * @return True if a new entry was inserted; false if an existing entry was updated.
 * */
COREAPI int hashmap_put(hashmap_t *map, void *key, void *val);

/**
 * @brief Retrieve the value for a given key, or NULL if not found.
 * */
COREAPI void *hashmap_get(const hashmap_t *map, const void *key);

/**
 * @brief Remove a key/value pair.
 * @param out_key If non-NULL, are set to the removed pointers.
 * @param out_val If non-NULL, are set to the removed pointers.
 * @return Returns true if the key was found and removed; false otherwise.
 * */
COREAPI int hashmap_remove(hashmap_t *map, const void *key, void **out_key, void **out_val);

// @brief Check if a key is present.
COREAPI int hashmap_contains(const hashmap_t *map, const void *key);

// @brief Number of entries currently stored.
COREAPI u64 hashmap_size(const hashmap_t *map);

COREAPI hashmap_t *hashmap_copy(const hashmap_t *orig, copy_func copy_key, copy_func copy_val);
