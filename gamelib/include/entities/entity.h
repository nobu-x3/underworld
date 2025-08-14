#pragma once

#include "containers/darray.h"
#include "containers/freelist.h"
#include "gamelib_defines.h"
#include "types/result.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SF_ENTITY_INDEX_BITS 22u
#define SF_ENTITY_GEN_BITS (32u - SF_ENTITY_INDEX_BITS)
#define SF_ENTITY_INDEX_MASK ((SF_ENTITY_INDEX_BITS >= 32u) ? 0xFFFFFFFFu : ((1u << SF_ENTITY_INDEX_BITS) - 1u))
#define SF_ENTITY_GEN_MASK ((SF_ENTITY_GEN_BITS >= 32u) ? 0xFFFFFFFFu : ((1u << SF_ENTITY_GEN_BITS) - 1u))

typedef u32 entity_t;
DARRAY_TYPE(entity_t);
RESULT_TYPE(result_entity, entity_t, char *, NULL, string_free);

SFINLINE entity_t entity_make(u32 index, u32 gen) { return ((gen & SF_ENTITY_GEN_MASK) << SF_ENTITY_INDEX_BITS) | (index & SF_ENTITY_INDEX_MASK); }
SFINLINE u32 entity_index(entity_t e) { return e & SF_ENTITY_INDEX_MASK; }
SFINLINE u32 entity_generation(entity_t e) { return (e >> SF_ENTITY_INDEX_BITS) & SF_ENTITY_GEN_MASK; }
SFINLINE int entity_equal(entity_t a, entity_t b) { return a == b; }
SFINLINE entity_t entity_null() { return 0u; }
SFINLINE int entity_is_null(entity_t e) { return e == 0u; }

typedef struct entity_mgr {
	u32 *generations;		 // length == capacity, stores generation for each slot
	u32 capacity;			 // max simultaneous entities (== freelist total_size)
	sffreelist freelist;	 // freelist instance
	void *freelist_state;	 // pointer returned by allocator for the freelist's internal state (must be freed by caller-provided free)
	u64 freelist_state_size; // how much memory the freelist required
} entity_mgr;

/*
 * @brief Initialize manager.
 * @param mgr Pointer to manager to initialize.
 * @param capacity Number of entities to allocate.
 * @param alloc_fn(size) -> void* Allocate function.
 * @param free_fn(ptr) -> void Free function.
 * @return result.
 */
GAMEAPI result entity_mgr_init(entity_mgr *mgr, u32 capacity, void *(*alloc_fn)(u64), void (*free_fn)(void *mem, u64 size));

GAMEAPI void entity_mgr_shutdown(entity_mgr *mgr, void (*free_fn)(void *mem, u64 size));

/* Validate a handle (checks index bounds + generation equality and non-zero gen) */
GAMEAPI bool entity_mgr_valid(const entity_mgr *mgr, entity_t e);

/* Create: allocate one unit from freelist (size = 1). returns null (0) if out of space */
GAMEAPI entity_t entity_create(entity_mgr *mgr);

/* Destroy: validate the handle, bump generation, free slot back to freelist. */
GAMEAPI void entity_destroy(entity_mgr *mgr, entity_t e);

#ifdef __cplusplus
}
#endif
