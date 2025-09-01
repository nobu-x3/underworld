module;
#include <list>

export module core:list;

export import :allocators;
export import :memory;

export namespace stl {

using std::list;

template <class T> using tlist = std::list<T, core::mem::PoolTaggedAllocator<T>>;

template <class T> [[nodiscard]] tlist<T> make_list(core::mem::MemoryManager &mm, core::mem::MemTag tag) { return tlist<T>(core::mem::PoolTaggedAllocator<T>(&mm.arena(tag))); }

} // namespace stl
