module;
#include <cstddef>

module core;
import :allocators;

namespace mem {
FixedBlockPool::FixedBlockPool(LinearArena *arena, size_t block_size, size_t blocks_per_chunk)
	: arena_(arena), blk_size_(static_cast<size_t>(align_up(block_size, alignof(std::max_align_t)))), per_chunk_(blocks_per_chunk), free_(nullptr), chunks_allocated_(0) {}

void *FixedBlockPool::allocate() {
	if (!free_)
		add_chunk();
	Node *n = free_;
	free_ = free_->next;
	return n;
}

void FixedBlockPool::deallocate(void *p) noexcept {
	Node *n = static_cast<Node *>(p);
	n->next = free_;
	free_ = n;
}

void FixedBlockPool::add_chunk() {
	const size_t bytes = blk_size_ * per_chunk_;
	void *mem = arena_->allocate(bytes, alignof(std::max_align_t));
	++chunks_allocated_;
	// carve free list
	std::byte *base = static_cast<std::byte *>(mem);
	free_ = reinterpret_cast<Node *>(base);
	Node *cur = free_;
	for (size_t i = 1; i < per_chunk_; ++i) {
		Node *nxt = reinterpret_cast<Node *>(base + i * blk_size_);
		cur->next = nxt;
		cur = nxt;
	}
	cur->next = nullptr;
}
} // namespace mem