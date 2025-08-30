export module core:allocators;

import :types;

export namespace mem {
class LinearArena {
  public:
	LinearArena();
	LinearArena(void *mem, size_t bytes);

	void reset_to(void *mem, size_t bytes);

	void *allocate(size_t bytes, size_t align);

	// bump arenas don't free individual blocks
	inline void deallocate(void *, size_t, size_t) noexcept {}
	inline void reset() noexcept { cur_ = begin_; } // does not call destructors
	inline size_t capacity() const noexcept { return static_cast<size_t>(end_ - begin_); }
	inline size_t used() const noexcept { return static_cast<size_t>(cur_ - begin_); }
	inline size_t peak() const noexcept { return used_peak_; }
	inline size_t alloc_calls() const noexcept { return alloc_calls_; }

  private:
	byte *begin_;
	byte *cur_;
	byte *end_;
	size_t used_peak_;
	size_t alloc_calls_;
};

// ---------- Fixed-block pool backed by a LinearArena ----------
// For node-heavy containers (list/map/unordered_map), supports deallocate.
// Each container instance gets its own pool; freed nodes return to the pool.
class FixedBlockPool {
  public:
	FixedBlockPool() = default;
	FixedBlockPool(LinearArena *arena, std::size_t block_size, std::size_t blocks_per_chunk = 256);

	void *allocate();
	void deallocate(void *p) noexcept;

	inline size_t block_size() const noexcept { return blk_size_; }
	inline size_t chunks() const noexcept { return chunks_allocated_; }

  private:
	void add_chunk();

  private:
	struct Node {
		Node *next;
	};

	LinearArena *arena_{nullptr};
	size_t blk_size_{0};
	size_t per_chunk_{0};
	Node *free_{nullptr};
	size_t chunks_allocated_{0};
};

} // namespace mem