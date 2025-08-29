#pragma once
#include <new>

namespace sf::mem {

class SFAPI LinearArena {
  public:
	LinearArena() : begin_(nullptr), cur_(nullptr), end_(nullptr), used_peak_(0), alloc_calls_(0) {}
	LinearArena(void *mem, size_t bytes) { reset_to(mem, bytes); }

	void reset_to(void *mem, size_t bytes) {
		begin_ = static_cast<byte *>(mem);
		cur_ = begin_;
		end_ = begin_ + bytes;
		used_peak_ = 0;
		alloc_calls_ = 0;
	}

	void *allocate(size_t bytes, size_t align) {
		byte *p = reinterpret_cast<byte *>(align_up(reinterpret_cast<size_t>(cur_), align));
		if (p + bytes > end_)
			throw std::bad_alloc();
		cur_ = p + bytes;
		size_t used_now = static_cast<size_t>(cur_ - begin_);
		if (used_now > used_peak_)
			used_peak_ = used_now;
		++alloc_calls_;
		return p;
	}

	// bump arenas don't free individual blocks
	void deallocate(void *, size_t, size_t) noexcept {}

	void reset() noexcept { cur_ = begin_; } // does not call destructors

	size_t capacity() const noexcept { return static_cast<size_t>(end_ - begin_); }
	size_t used() const noexcept { return static_cast<size_t>(cur_ - begin_); }
	size_t peak() const noexcept { return used_peak_; }
	size_t alloc_calls() const noexcept { return alloc_calls_; }

  private:
	byte *begin_;
	byte *cur_;
	byte *end_;
	size_t used_peak_;
	size_t alloc_calls_;
};

} // namespace sf::mem
