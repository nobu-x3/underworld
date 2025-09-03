module;
#include <unordered_map>

export module core:unordered_map;

export import :string;
export import :allocators;
export import :memory;

export namespace stl {

using std::unordered_map;

template <class K, class V, class Hash = std::hash<K>, class Eq = std::equal_to<K>>
using tunordered_map = std::unordered_map<K, V, Hash, Eq, core::mem::PoolTaggedAllocator<std::pair<const K, V>>>;

// Constructors that take (MemoryManager&, MemTag) and return the right container with allocator bound.
template <class K, class V, class Hash = std::hash<K>, class Eq = std::equal_to<K>>
[[nodiscard]] tunordered_map<K, V, Hash, Eq> make_unordered_map(core::mem::MemoryManager &mm, core::mem::MemTag tag) {
	return tunordered_map<K, V, Hash, Eq>(0, Hash{}, Eq{}, core::mem::PoolTaggedAllocator<std::pair<const K, V>>(&mm.arena(tag)));
}

} // namespace stl
