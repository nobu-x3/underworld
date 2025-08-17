#pragma once

#include "core.h"
#include "entities/entity.h"
#include "memory/sfmemory.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct sf_dense_header {
	u32 entity_index;
} sf_dense_header;

typedef enum ComponentType {
	COMPONENTTYPE_NAME,
	COMPONENTTYPE_TRANSFORM,
	COMPONENTTYPE_SPRITEBOOK,
} ComponentType;

/* NAME = pool name prefix (e.g. health), ctype = component struct type */
#define SF_DEF_COMPONENT_POOL(NAME, ctype)                                                                                                                                         \
	typedef struct NAME##_pool {                                                                                                                                                   \
		ctype *data;		  /* dense component data */                                                                                                                           \
		sf_dense_header *hdr; /* dense headers: store entity index for each dense slot */                                                                                          \
		u32 *sparse;		  /* maps entity_index -> dense slot index, or INVALID_ID_U32 */                                                                                       \
		u32 dense_count;                                                                                                                                                           \
		u32 dense_cap;                                                                                                                                                             \
		u32 sparse_cap; /* equals entity capacity (mgr->capacity) */                                                                                                               \
	} NAME##_pool;                                                                                                                                                                 \
                                                                                                                                                                                   \
	SFINLINE int NAME##_init(NAME##_pool *p, u32 entity_capacity, u32 initial_dense_cap, void *(*alloc_fn)(u64)) {                                                                 \
		if (!p || !alloc_fn || entity_capacity == 0)                                                                                                                               \
			return 0;                                                                                                                                                              \
		p->dense_cap = (initial_dense_cap ? initial_dense_cap : 8u);                                                                                                               \
		p->dense_count = 0u;                                                                                                                                                       \
		p->sparse_cap = entity_capacity;                                                                                                                                           \
		p->data = (ctype *)alloc_fn((u64)sizeof(ctype) * p->dense_cap);                                                                                                            \
		p->hdr = (sf_dense_header *)alloc_fn((u64)sizeof(sf_dense_header) * p->dense_cap);                                                                                         \
		p->sparse = (u32 *)alloc_fn((u64)sizeof(u32) * p->sparse_cap);                                                                                                             \
		if (!p->data || !p->hdr || !p->sparse)                                                                                                                                     \
			return 0;                                                                                                                                                              \
		for (u32 i = 0; i < p->sparse_cap; ++i)                                                                                                                                    \
			p->sparse[i] = INVALID_ID_U32;                                                                                                                                         \
		return 1;                                                                                                                                                                  \
	}                                                                                                                                                                              \
	SFINLINE void NAME##_shutdown(NAME##_pool *p, void (*free_fn)(void *, u64)) {                                                                                                  \
		if (!p)                                                                                                                                                                    \
			return;                                                                                                                                                                \
		if (p->data)                                                                                                                                                               \
			free_fn(p->data, (u64)sizeof(ctype) * p->dense_cap);                                                                                                                   \
		if (p->hdr)                                                                                                                                                                \
			free_fn(p->hdr, (u64)sizeof(sf_dense_header) * p->dense_cap);                                                                                                          \
		if (p->sparse)                                                                                                                                                             \
			free_fn(p->sparse, (u64)sizeof(u32) * p->sparse_cap);                                                                                                                  \
		sfmemset(p, 0, sizeof(*p));                                                                                                                                                \
	}                                                                                                                                                                              \
	SFINLINE int NAME##_has(NAME##_pool *p, entity_t entity) { return entity_index(entity) < p->sparse_cap && p->sparse[entity_index(entity)] != INVALID_ID_U32; }                 \
	SFINLINE void NAME##_grow_dense(NAME##_pool *p, void *(*alloc_fn)(u64), void (*free_fn)(void *, u64)) {                                                                        \
		u32 newcap = (p->dense_cap < 4u ? 4u : p->dense_cap * 2u);                                                                                                                 \
		ctype *newdata = (ctype *)alloc_fn((u64)sizeof(ctype) * newcap);                                                                                                           \
		sf_dense_header *newhdr = (sf_dense_header *)alloc_fn((u64)sizeof(sf_dense_header) * newcap);                                                                              \
		sfmemcpy(newdata, p->data, sizeof(ctype) * p->dense_count);                                                                                                                \
		sfmemcpy(newhdr, p->hdr, sizeof(sf_dense_header) * p->dense_count);                                                                                                        \
		free_fn(p->data, sizeof(ctype) * p->dense_count);                                                                                                                          \
		free_fn(p->hdr, sizeof(sf_dense_header) * p->dense_count);                                                                                                                 \
		p->data = newdata;                                                                                                                                                         \
		p->hdr = newhdr;                                                                                                                                                           \
		p->dense_cap = newcap;                                                                                                                                                     \
	}                                                                                                                                                                              \
	SFINLINE u32 NAME##_add(NAME##_pool *p, entity_t entity, ctype value, void *(*alloc_fn)(u64), void (*free_fn)(void *, u64 size)) {                                             \
		u32 index = entity_index(entity);                                                                                                                                          \
		if (index >= p->sparse_cap) {                                                                                                                                              \
			/* grow sparse array to fit entity_index */                                                                                                                            \
			u32 newcap = p->sparse_cap;                                                                                                                                            \
			while (newcap <= index)                                                                                                                                                \
				newcap = (newcap ? newcap * 2u : 4u);                                                                                                                              \
			u32 *newsparse = (u32 *)alloc_fn((u64)sizeof(u32) * newcap);                                                                                                           \
			sfmemcpy(newsparse, p->sparse, sizeof(u32) * p->sparse_cap);                                                                                                           \
			for (u32 i = p->sparse_cap; i < newcap; ++i)                                                                                                                           \
				newsparse[i] = INVALID_ID_U32;                                                                                                                                     \
			free_fn(p->sparse, p->sparse_cap);                                                                                                                                     \
			p->sparse = newsparse;                                                                                                                                                 \
			p->sparse_cap = newcap;                                                                                                                                                \
		}                                                                                                                                                                          \
		if (p->sparse[index] != INVALID_ID_U32)                                                                                                                                    \
			return p->sparse[index];                                                                                                                                               \
		if (p->dense_count == p->dense_cap)                                                                                                                                        \
			NAME##_grow_dense(p, alloc_fn, free_fn);                                                                                                                               \
		u32 slot = p->dense_count++;                                                                                                                                               \
		p->data[slot] = value;                                                                                                                                                     \
		p->hdr[slot].entity_index = index;                                                                                                                                         \
		p->sparse[index] = slot;                                                                                                                                                   \
		return slot;                                                                                                                                                               \
	}                                                                                                                                                                              \
	SFINLINE void NAME##_remove(NAME##_pool *p, entity_t entity) {                                                                                                                 \
		u32 index = entity_index(entity);                                                                                                                                          \
		if (index >= p->sparse_cap)                                                                                                                                                \
			return;                                                                                                                                                                \
		u32 slot = p->sparse[index];                                                                                                                                               \
		if (slot == INVALID_ID_U32)                                                                                                                                                \
			return;                                                                                                                                                                \
		u32 last = p->dense_count - 1u;                                                                                                                                            \
		if (slot != last) {                                                                                                                                                        \
			p->data[slot] = p->data[last];                                                                                                                                         \
			p->hdr[slot] = p->hdr[last];                                                                                                                                           \
			p->sparse[p->hdr[slot].entity_index] = slot;                                                                                                                           \
		}                                                                                                                                                                          \
		p->dense_count--;                                                                                                                                                          \
		p->sparse[index] = INVALID_ID_U32;                                                                                                                                         \
	}                                                                                                                                                                              \
	SFINLINE ctype *NAME##_get(NAME##_pool *p, entity_t entity) {                                                                                                                  \
		u32 index = entity_index(entity);                                                                                                                                          \
		if (index >= p->sparse_cap)                                                                                                                                                \
			return NULL;                                                                                                                                                           \
		u32 slot = p->sparse[index];                                                                                                                                               \
		return (slot == INVALID_ID_U32) ? NULL : &p->data[slot];                                                                                                                   \
	}

#ifdef __cplusplus
}
#endif
