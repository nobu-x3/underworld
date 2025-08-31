module;
#include <vector>

export module core:vector;

export import :allocators;
export import :memory;

export namespace stl {
using std::vector;

template <class T> using tvector = std::vector<T, core::mem::LinearTaggedAllocator<T>>;

template <class T> tvector<T> make_vector(core::mem::MemoryManager &mm, core::mem::MemTag tag) { return tvector<T>(core::mem::LinearTaggedAllocator<T>(&mm.arena(tag))); }

} // namespace stl
