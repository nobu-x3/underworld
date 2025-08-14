#include "entities/entity.h"

result entity_mgr_init(entity_mgr *mgr, u32 capacity, void *(*alloc_fn)(u64), void (*free_fn)(void *, u64)) {
	if (!mgr || !alloc_fn || !free_fn || capacity == 0)
		return result_err("Passed in NULL.");
	mgr->generations = (u32 *)alloc_fn((u64)sizeof(u32) * capacity);
	if (!mgr->generations)
		return result_err("Failed to allocate generation array.");
	// initialize generations to 1 so that handle with gen=0 is null
	sfmemset(mgr->generations, 1, sizeof(u32) * capacity);
	// ask freelist how much internal state memory it needs
	u64 mem_req = 0;
	freelist_create((u64)capacity, &mem_req, NULL, &mgr->freelist);
	mgr->freelist_state = alloc_fn(mem_req);
	if (!mgr->freelist_state) {
		free_fn(mgr->generations, sizeof(u32) * mgr->capacity);
		mgr->generations = NULL;
		return result_err("Failed to allocate memory for freelist's internal block.");
	}
	// create the freelist with the allocated state memory
	freelist_create((u64)capacity, &mem_req, mgr->freelist_state, &mgr->freelist);
	mgr->freelist_state_size = mem_req;
	mgr->capacity = capacity;
	return result_ok(1);
}

void entity_mgr_shutdown(entity_mgr *mgr, void (*free_fn)(void *mem, u64 size)) {
	if (!mgr)
		return;
	freelist_destroy(&mgr->freelist);
	if (mgr->freelist_state) {
		free_fn(mgr->freelist_state, mgr->freelist_state_size);
		mgr->freelist_state = NULL;
	}
	if (mgr->generations) {
		free_fn(mgr->generations, sizeof(u32) * mgr->capacity);
		mgr->generations = NULL;
	}
	mgr->capacity = 0;
	mgr->freelist_state_size = 0;
}

bool entity_mgr_valid(const entity_mgr *mgr, entity_t e) {
	if (!mgr)
		return 0;
	if (entity_is_null(e))
		return 0;
	u32 idx = entity_index(e);
	if (idx >= mgr->capacity)
		return 0;
	u32 g = entity_generation(e);
	return mgr->generations[idx] == g && g != 0u;
}

entity_t entity_create(entity_mgr *mgr) {
	if (!mgr)
		return entity_null();
	u64 off = 0;
	if (!freelist_allocate_block(&mgr->freelist, 1u /*size*/, &off)) {
		return entity_null();
	}
	u32 idx = (u32)off;
	if (idx >= mgr->capacity) {
		// Shouldn't happen if freelist was created with total_size == capacity
		// but guard anyway: free the block and fail.
		freelist_free_block(&mgr->freelist, 1u, off);
		return entity_null();
	}
	u32 gen = mgr->generations[idx]; // generation stored for that index
	return entity_make(idx, gen);
}

void entity_destroy(entity_mgr *mgr, entity_t e) {
	if (!mgr || entity_is_null(e))
		return;
	u32 idx = entity_index(e);
	if (idx >= mgr->capacity)
		return;
	u32 gen = entity_generation(e);
	// only destroy if generation matches (i.e., handle is current)
	if (mgr->generations[idx] != gen || gen == 0u)
		return;
	// bump generation (wrap allowed)
	mgr->generations[idx] = (mgr->generations[idx] + 1u) & SF_ENTITY_GEN_MASK;
	freelist_free_block(&mgr->freelist, 1u /*size*/, (u64)idx);
}
