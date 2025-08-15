#pragma once

#include "component_base.h"
#include "entities/entity.h"
#include <stdio.h>
#include <types/mat3.h>
#include <types/result.h>
#include <types/vec2.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	vec2 position;
	vec2 scale;
	f64 rotation; /* radians */
	entity_t parent;
	entity_t first_child;
	entity_t next_sibling;
	entity_t prev_sibling;
	bool world_dirty;
	mat3 world;
} transform2d_t;

SF_DEF_COMPONENT_POOL(transform2d, transform2d_t);
RESULT_TYPE(result_transform2d, transform2d_t, char *, NULL, string_free);

/* local matrix = T * R * S (translate then rotate then scale) */
GAMEAPI mat3 transform2d_local_mat(const transform2d_t *t);

/**
 * @brief Mark this entity and all descendants as dirty so their cached world matrices will be recomputed on next query.
 * @param pool_data Pointer to transform pool.
 * @param root Root entity of the subtree.
 * */
GAMEAPI result transform2d_mark_subtree_dirty(transform2d_pool *pool_data, entity_t root);

/**
 * @brief Attaches 'child' under 'new_parent'. Validates entities with manager.
 * If new_parent == null -> unparent (child becomes root).
 * @param mgr Pointer to entity manager.
 * @param transform_pool Pointer to the transform pool that contains the entity's transform.
 * @param child Child entity.
 * @param new_parent The new parent to attach child to.
 */
GAMEAPI result transform2d_set_parent(entity_mgr *mgr, transform2d_pool *transform_pool, entity_t child, entity_t new_parent);

/**
 * @brief Returns the cached world matrix, recomputing if world_dirty.
 * Computes by walking up parents and multiplying parent.world * local.
 */
GAMEAPI result_mat3 transform2d_world(entity_mgr *mgr, transform2d_pool *tp, entity_t e);

/**
 * @brief Parses transform from the given file.
 * @param file File handle that is set to the position we should be parsing from.
 * @param uuid Uuid of the entity currently being parsed.
 * */
GAMEAPI result_transform2d transform2d_parse(FILE *file, u128 uuid);

#ifdef __cplusplus
}
#endif
