#include "entities/components/transform2d.h"
#include "gamelib_defines.h"
#include <endian.h>
#include <logger.h>
#include <types/mat3.h>
#include <types/result.h>

mat3 transform2d_local_mat(const transform2d_t *t) {
	return mat3_from_trs(t->position, TO_RAD(t->rotation), t->scale);
	/* mat3 T = mat3_translate(t->position); */
	/* mat3 R = mat3_rotate(t->rotation); */
	/* mat3 S = mat3_scale(t->scale); */
	/* mat3 TR = mat3_mul(T, R); */
	/* mat3 TRS = mat3_mul(TR, S); */
	/* return TRS; */
}

result transform2d_mark_subtree_dirty(transform2d_pool *pool_data, entity_t root) {
	assert(pool_data);
	if (entity_is_null(root))
		return result_err("Root entity is null.");
	u32 root_idx = entity_index(root);
	if (root_idx >= pool_data->sparse_cap)
		return result_err("Given root is outside of transform pool.");
	u32 slot = pool_data->sparse[root_idx];
	if (slot == INVALID_ID_U32)
		return result_err("The entity does not have a transform.");
	transform2d_t *transform = &pool_data->data[slot];
	if (!transform->world_dirty)
		transform->world_dirty = 1;
	for (entity_t child = transform->first_child; !entity_is_null(child);) {
		u32 component_idx = entity_index(child);
		if (component_idx >= pool_data->sparse_cap)
			break;
		u32 cslot = pool_data->sparse[component_idx];
		if (cslot == INVALID_ID_U32)
			break;
		result res = transform2d_mark_subtree_dirty(pool_data, child);
		if (!res.ok)
			return res;
		child = pool_data->data[cslot].next_sibling;
	}
	return result_ok(1);
}

result transform2d_set_parent(entity_mgr *mgr, transform2d_pool *pool, entity_t child, entity_t new_parent) {
	assert(mgr && pool);
	if (!entity_mgr_valid(mgr, child))
		return result_err("Passed child is invalid.");
	u32 component_idx = entity_index(child);
	transform2d_t *transform = transform2d_get(pool, component_idx);
	if (!transform)
		return result_err("Entity with given id does not have a transform component in the given pool.");
	// Unlink from old parent (if any)
	if (!entity_is_null(transform->parent)) {
		entity_t old_parent = transform->parent;
		if (entity_mgr_valid(mgr, old_parent)) {
			u32 parent_idx = entity_index(old_parent);
			u32 parent_slot = pool->sparse[parent_idx];
			if (parent_slot != INVALID_ID_U32) {
				transform2d_t *pt = &pool->data[parent_slot];
				if (entity_equal(pt->first_child, child)) {
					pt->first_child = transform->next_sibling;
				}
			}
		}
		// fix sibling links
		if (!entity_is_null(transform->prev_sibling)) {
			u32 prev_sibling_idx = entity_index(transform->prev_sibling);
			if (prev_sibling_idx < pool->sparse_cap) {
				u32 prev_slot = pool->sparse[prev_sibling_idx];
				if (prev_slot != INVALID_ID_U32)
					pool->data[prev_slot].next_sibling = transform->next_sibling;
			}
		}
		if (!entity_is_null(transform->next_sibling)) {
			u32 next_sibling_idx = entity_index(transform->next_sibling);
			if (next_sibling_idx < pool->sparse_cap) {
				u32 next_slot = pool->sparse[next_sibling_idx];
				if (next_slot != INVALID_ID_U32)
					pool->data[next_slot].prev_sibling = transform->prev_sibling;
			}
		}
	}
	// Link to new parent (push-front into parent's child list)
	transform->parent = new_parent;
	transform->prev_sibling = entity_null();
	transform->next_sibling = entity_null();
	if (!entity_is_null(new_parent) && entity_mgr_valid(mgr, new_parent)) {
		u32 new_parent_idx = entity_index(new_parent);
		if (new_parent_idx < pool->sparse_cap) {
			u32 new_parent_slot = pool->sparse[new_parent_idx];
			if (new_parent_slot != INVALID_ID_U32) {
				transform2d_t *new_parent_transform = &pool->data[new_parent_slot];
				entity_t old_first = new_parent_transform->first_child;
				transform->next_sibling = old_first;
				if (!entity_is_null(old_first)) {
					u32 old_first_idx = entity_index(old_first);
					if (old_first_idx < pool->sparse_cap) {
						u32 old_first_slot = pool->sparse[old_first_idx];
						if (old_first_slot != INVALID_ID_U32)
							pool->data[old_first_slot].prev_sibling = child;
					}
				}
				new_parent_transform->first_child = child;
			}
		}
	}
	// mark subtree dirty (child and all descendants)
	transform->world_dirty = 1;
	transform2d_mark_subtree_dirty(pool, child);
	return result_ok(1);
}

#define MAX_STACK 256
result_mat3 transform2d_world(entity_mgr *mgr, transform2d_pool *tp, entity_t e) {
	assert(mgr && tp);
	u32 idx = entity_index(e);
	if (idx >= tp->sparse_cap)
		return result_mat3_err("Given entity does not have a transform in the given transform pool.");
	u32 slot = tp->sparse[idx];
	if (slot == INVALID_ID_U32)
		return result_mat3_err("Component does not exist.");
	transform2d_t *t = &tp->data[slot];
	if (!t->world_dirty)
		return result_mat3_ok(t->world);
	/* Build stack of ancestors that need computing */
	mat3 stack_mat[MAX_STACK];
	entity_t stack_ent[MAX_STACK];
	int top = 0;
	/* push this transform and all parents up until a valid parent's world is clean or no parent */
	transform2d_t *cur = t;
	entity_t cur_ent = e;
	while (1) {
		stack_ent[top] = cur_ent;
		stack_mat[top] = transform2d_local_mat(cur);
		top++;
		if (top >= MAX_STACK)
			break;
		if (entity_is_null(cur->parent))
			break;
		if (!entity_mgr_valid(mgr, cur->parent))
			break;
		u32 pidx = entity_index(cur->parent);
		if (pidx >= tp->sparse_cap)
			break;
		u32 pslot = tp->sparse[pidx];
		if (pslot == INVALID_ID_U32)
			break;
		/* if parent world is clean we can use it as base */
		if (!tp->data[pslot].world_dirty) {
			/* Compose parent's world with stacked locals in reverse order */
			mat3 out = tp->data[pslot].world;
			for (int i = top - 1; i >= 0; --i) {
				out = mat3_mul(out, stack_mat[i]);
			}
			/* set world on original t and mark clean for whole walked subtree */
			t->world = out;
			t->world_dirty = 0;
			/* optional: we could mark intermediate nodes clean too -- but for simplicity, compute only requested node */
			return result_mat3_ok(out);
		}
		/* move up */
		cur_ent = cur->parent;
		cur = &tp->data[tp->sparse[entity_index(cur_ent)]];
	}
	/* no clean parent found; multiply locals from root down to this */
	mat3 out = MAT3_IDENTITY;
	for (int i = top - 1; i >= 0; --i) {
		out = mat3_mul(out, stack_mat[i]);
	}
	/* cache result on requested node only */
	t->world = out;
	t->world_dirty = 0;
	return result_mat3_ok(out);
}

result_transform2d transform2d_parse(FILE *file, u128 uuid) {
	u64 x = 0, y = 0;
	if (fread(&x, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's x position, uuid %d - broken format.", uuid);
		return result_transform2d_err("Failed to read entity's position - broken format.");
	}
	if (fread(&y, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's y position, uuid %d - broken format.", uuid);
		return result_transform2d_err("Failed to read entity's position - broken format.");
	}
	x = le64toh(x);
	y = le64toh(y);
	vec2 position = {0};
	sfmemcpy(&position.x, &x, sizeof(f64));
	sfmemcpy(&position.y, &y, sizeof(f64));
	if (fread(&x, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's x scale, uuid %d - broken format.", uuid);
		return result_transform2d_err("Failed to read entity's scale - broken format.");
	}
	if (fread(&y, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's y scale, uuid %d - broken format.", uuid);
		return result_transform2d_err("Failed to read entity's scale - broken format.");
	}
	x = le64toh(x);
	y = le64toh(y);
	vec2 scale = {0};
	sfmemcpy(&scale.x, &x, sizeof(f64));
	sfmemcpy(&scale.y, &y, sizeof(f64));
	if (fread(&x, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's rotation, uuid %d - broken format.", uuid);
		return result_transform2d_err("Failed to read entity's rotation - broken format.");
	}
	x = le64toh(x);
	f64 rotation;
	sfmemcpy(&rotation, &x, sizeof(f64));
	transform2d_t transform = {position, scale, rotation};
	return result_transform2d_ok(transform);
}
