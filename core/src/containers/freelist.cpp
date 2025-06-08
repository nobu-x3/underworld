#include "containers/freelist.h"
#include "memory/sfmemory.h"

namespace core::freelist {
typedef struct node {
	u64 offset;
	u64 size;
	struct node *next;
} node;

typedef struct internal_state {
	u64 total_size;
	u64 max_entries;
	node *head;
	node *nodes;
} internal_state;

static node *get_node(sffreelist *list);
static void return_node(node *node);

void create(u64 total_size, u64 *memory_requirement, void *memory, sffreelist *out_list) {
	// Enough space to hold state, plus array for all nodes.
	u64 max_entries = (total_size / (sizeof(void *) * sizeof(node))); // NOTE: This might have a remainder, but that's ok.

	// Catch an edge case of having a really small amount of memory to manage, and only having a
	// super small number of entries. Always make sure we have at least a decent amount, like 20 or so.
	if (max_entries < 20) {
		max_entries = 20;
	}

	*memory_requirement = sizeof(internal_state) + (sizeof(node) * max_entries);
	if (!memory) {
		return;
	}

	// NOTE: enable this if we ever need to verify why a lot of small freelists are being created.
	// // If the memory required is too small, should warn about it being wasteful to use.
	// u64 mem_min = (sizeof(internal_state) + sizeof(node)) * 8;
	// if (total_size < mem_min) {
	//     KWARN(
	//         "Freelists are very inefficient with amounts of memory less than %iB; it is recommended to not use this structure in this case.",
	//         mem_min);
	// }

	out_list->memory = memory;

	// The block's layout is head* first, then array of available nodes.
	mem::memzero(out_list->memory, *memory_requirement);
	internal_state *state = (internal_state*)out_list->memory;
	state->nodes = reinterpret_cast<freelist::node*>(out_list->memory + sizeof(internal_state));
	state->max_entries = max_entries;
	state->total_size = total_size;

	mem::memzero(state->nodes, sizeof(node) * state->max_entries);

	state->head = &state->nodes[0];
	state->head->offset = 0;
	state->head->size = total_size;
	state->head->next = 0;
}

void destroy(sffreelist *list) {
	if (list && list->memory) {
		// Just zero out the memory before giving it back.
		internal_state *state = (internal_state*)list->memory;
		mem::memzero(list->memory, sizeof(internal_state) + sizeof(node) * state->max_entries);
		list->memory = 0;
	}
}

bool allocate_block(sffreelist *list, u64 size, u64 *out_offset) {
	if (!list || !out_offset || !list->memory) {
		return false;
	}
	internal_state *state = (internal_state*)list->memory;
	node *_node = state->head;
	node *previous = nullptr;
	while (_node) {
		if (_node->size == size) {
			// Exact match. Just return the node.
			*out_offset = _node->offset;
			node *node_to_return = 0;
			if (previous) {
				previous->next = _node->next;
				node_to_return = _node;
			} else {
				// This node is the head of the list. Reassign the head
				// and return the previous head node.
				node_to_return = state->head;
				state->head = _node->next;
			}
			return_node(node_to_return);
			return true;
		} else if (_node->size > size) {
			// Node is larger. Deduct the memory from it and move the offset
			// by that amount.
			*out_offset = _node->offset;
			_node->size -= size;
			_node->offset += size;
			return true;
		}

		previous = _node;
		_node = _node->next;
	}

	u64 freed_space = free_space(list);
	SFWARN("find_block, no block with enough free space found (requested: %lluB, available: %lluB).", size, freed_space);
	return false;
}

bool free_block(sffreelist *list, u64 size, u64 offset) {
	if (!list || !list->memory || !size) {
		return false;
	}
	internal_state *state = (internal_state*)list->memory;
	node *_node = state->head;
	node *previous = 0;
	if (!_node) {
		// Check for the case where the entire thing is allocated.
		// In this case a new node is needed at the head.
		node *new_node = get_node(list);
		new_node->offset = offset;
		new_node->size = size;
		new_node->next = 0;
		state->head = new_node;
		return true;
	} else {
		while (_node) {
			if (_node->offset + _node->size == offset) {
				// Can be appended to the right of this node.
				_node->size += size;
				// Check if this then connects the range between this and the next
				// node, and if so, combine them and return the second node..
				if (_node->next && _node->next->offset == _node->offset + _node->size) {
					_node->size += _node->next->size;
					node *next = _node->next;
					_node->next = _node->next->next;
					return_node(next);
				}
				return true;
			} else if (_node->offset == offset) {
				// If there is an exact match, this means the exact block of memory
				// that is already free is being freed again.
				SFFATAL("Attempting to free already-freed block of memory at offset %llu", _node->offset);
				return false;
			} else if (_node->offset > offset) {
				// Iterated beyond the space to be freed. Need a new node.
				node *new_node = get_node(list);
				new_node->offset = offset;
				new_node->size = size;
				// If there is a previous node, the new node should be inserted between this and it.
				if (previous) {
					previous->next = new_node;
					new_node->next = _node;
				} else {
					// Otherwise, the new node becomes the head.
					new_node->next = _node;
					state->head = new_node;
				}
				// Double-check next node to see if it can be joined.
				if (new_node->next && new_node->offset + new_node->size == new_node->next->offset) {
					new_node->size += new_node->next->size;
					node *rubbish = new_node->next;
					new_node->next = rubbish->next;
					return_node(rubbish);
				}
				// Double-check previous node to see if the new_node can be joined to it.
				if (previous && previous->offset + previous->size == new_node->offset) {
					previous->size += new_node->size;
					node *rubbish = new_node;
					previous->next = rubbish->next;
					return_node(rubbish);
				}
				return true;
			}
			// If on the last node and the last node's offset + size < the free offset,
			// a new node is required.
			if (!_node->next && _node->offset + _node->size < offset) {
				node *new_node = get_node(list);
				new_node->offset = offset;
				new_node->size = size;
				new_node->next = 0;
				_node->next = new_node;

				return true;
			}
			previous = _node;
			_node = _node->next;
		}
	}
	SFWARN("Unable to find block to be freed. Corruption possible?");
	return false;
}

bool resize(sffreelist *list, u64 *memory_requirement, void *new_memory, u64 new_size, void **out_old_memory) {
	if (!list || !memory_requirement || ((internal_state *)list->memory)->total_size > new_size) {
		return false;
	}
	// Enough space to hold state, plus array for all nodes.
	u64 max_entries = (new_size / sizeof(void *)); // NOTE: This might have a remainder, but that's ok.
	// Catch an edge case of having a really small amount of memory to manage, and only having a
	// super small number of entries. Always make sure we have at least a decent amount, like 20 or so.
	if (max_entries < 20) {
		max_entries = 20;
	}
	*memory_requirement = sizeof(internal_state) + (sizeof(node) * max_entries);
	if (!new_memory) {
		return true;
	}
	// Assign the old memory pointer so it can be freed.
	*out_old_memory = list->memory;
	// Copy over the old state to the new.
	internal_state *old_state = (internal_state *)list->memory;
	u64 size_diff = new_size - old_state->total_size;
	// Setup the new memory
	list->memory = new_memory;
	// The block's layout is head* first, then array of available nodes.
	mem::memzero(list->memory, *memory_requirement);
	// Setup the new state.
	internal_state *state = (internal_state *)list->memory;
	state->nodes = reinterpret_cast<freelist::node*>(list->memory + sizeof(internal_state));
	state->max_entries = max_entries;
	state->total_size = new_size;
	// Invalidate the offset for all but the first node. The invalid
	// value will be checked for when seeking a new node from the list.
	mem::memzero(state->nodes, sizeof(node) * state->max_entries);
	state->head = &state->nodes[0];
	// Copy over the nodes.
	node *new_list_node = state->head;
	node *old_node = old_state->head;
	if (!old_node) {
		// If there is no head, then the entire list is allocated. In this case,
		// the head should be set to the difference of the space now available, and
		// at the end of the list.
		state->head->offset = old_state->total_size;
		state->head->size = size_diff;
		state->head->next = 0;
	} else {
		// Iterate the old nodes.
		while (old_node) {
			// Get a new node, copy the offset/size, and set next to it.
			node *new_node = get_node(list);
			new_node->offset = old_node->offset;
			new_node->size = old_node->size;
			new_node->next = 0;
			new_list_node->next = new_node;
			// Move to the next entry.
			new_list_node = new_list_node->next;

			if (old_node->next) {
				// If there is another node, move on.
				old_node = old_node->next;
			} else {
				// Reached the end of the list.
				// Check if it extends to the end of the block. If so,
				// just append to the size. Otherwise, create a new node and
				// attach to it.
				if (old_node->offset + old_node->size == old_state->total_size) {
					new_node->size += size_diff;
				} else {
					node *new_node_end = get_node(list);
					new_node_end->offset = old_state->total_size;
					new_node_end->size = size_diff;
					new_node_end->next = 0;
					new_node->next = new_node_end;
				}
				break;
			}
		}
	}
	return true;
}

void clear(sffreelist *list) {
	if (!list || !list->memory) {
		return;
	}
	internal_state *state = (internal_state *)list->memory;
	// Invalidate the offset for all but the first node. The invalid
	// value will be checked for when seeking a new node from the list.
	mem::memzero(state->nodes, sizeof(node) * state->max_entries);
	// Reset the head to occupy the entire thing.
	state->head->offset = 0;
	state->head->size = state->total_size;
	state->head->next = 0;
}

u64 free_space(sffreelist *list) {
	if (!list || !list->memory) {
		return 0;
	}
	u64 running_total = 0;
	internal_state *state = (internal_state *)list->memory;
	node *node = state->head;
	while (node) {
		running_total += node->size;
		node = node->next;
	}
	return running_total;
}

static node *get_node(sffreelist *list) {
	internal_state *state = (internal_state *)list->memory;
	for (u64 i = 1; i < state->max_entries; ++i) {
		if (state->nodes[i].size == 0) {
			state->nodes[i].next = 0;
			state->nodes[i].offset = 0;
			return &state->nodes[i];
		}
	}
	// Return nothing if no nodes are available.
	return 0;
}

static void return_node(node *node) {
	node->offset = 0;
	node->size = 0;
	node->next = 0;
}
} // namespace core::freelist