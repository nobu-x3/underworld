module;
#include <list>
#include <string>
#include <unordered_map>
#include <vector>

export module core:stl;

import :allocators;
import :memory;

export namespace stl {

using std::list;
using std::string;
using std::unordered_map;
using std::vector;

template <class T> using tvector = std::vector<T, mem::LinearTaggedAllocator<T>>;

template <class CharT = char> using tstring = std::basic_string<CharT, std::char_traits<CharT>, mem::LinearTaggedAllocator<CharT>>;

template <class T> using tlist = std::list<T, mem::PoolTaggedAllocator<T>>;

template <class K, class V, class Hash = std::hash<K>, class Eq = std::equal_to<K>>
using tunordered_map = std::unordered_map<K, V, Hash, Eq, mem::PoolTaggedAllocator<std::pair<const K, V>>>;

// Constructors that take (MemoryManager&, MemTag) and return the right container with allocator bound.
template <class T> tvector<T> make_vector(mem::MemoryManager &mm, mem::MemTag tag) { return tvector<T>(mem::LinearTaggedAllocator<T>(&mm.arena(tag))); }
template <class CharT = char> tstring<CharT> make_string(mem::MemoryManager &mm, mem::MemTag tag) { return tstring<CharT>(mem::LinearTaggedAllocator<CharT>(&mm.arena(tag))); }
template <class T> tlist<T> make_list(mem::MemoryManager &mm, mem::MemTag tag) { return tlist<T>(mem::PoolTaggedAllocator<T>(&mm.arena(tag))); }
template <class K, class V, class Hash = std::hash<K>, class Eq = std::equal_to<K>> tunordered_map<K, V, Hash, Eq> make_unordered_map(mem::MemoryManager &mm, mem::MemTag tag) {
	return tunordered_map<K, V, Hash, Eq>(0, Hash{}, Eq{}, mem::PoolTaggedAllocator<std::pair<const K, V>>(&mm.arena(tag)));
}
} // namespace stl