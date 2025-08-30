module;
#include <new>

module core;
import :allocators;

namespace mem {
LinearArena::LinearArena() : begin_(nullptr), cur_(nullptr), end_(nullptr), used_peak_(0), alloc_calls_(0) {}

LinearArena::LinearArena(void *mem, size_t bytes) { reset_to(mem, bytes); }

void LinearArena::reset_to(void *mem, size_t bytes) {
	begin_ = static_cast<byte *>(mem);
	cur_ = begin_;
	end_ = begin_ + bytes;
	used_peak_ = 0;
	alloc_calls_ = 0;
}

void *LinearArena::allocate(size_t bytes, size_t align) {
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
} // namespace mem