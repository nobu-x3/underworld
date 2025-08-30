module;
#include <list>

export module core:list;

import :allocators;
import :memory;

export namespace stl {

using std::list;

template <class T> using tlist = std::list<T, mem::PoolTaggedAllocator<T>>;

template <class T> tlist<T> make_list(mem::MemoryManager &mm, mem::MemTag tag) { return tlist<T>(mem::PoolTaggedAllocator<T>(&mm.arena(tag))); }

} // namespace stl