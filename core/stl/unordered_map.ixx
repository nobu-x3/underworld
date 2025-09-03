module;
#include <stdexcept>
#include <unordered_map>

export module core:unordered_map;

export import :string;
export import :allocators;
export import :memory;

export namespace stl {

using std::unordered_map;

//clang-format off
template <class K, class V>
using tunordered_map = std::unordered_map<
    K, V,
    std::conditional_t<std::is_same_v<K, tstring>, TStringHash, std::hash<K>>,
    std::conditional_t<std::is_same_v<K, tstring>, TStringEqual, std::equal_to<K>>,
    core::mem::PoolTaggedAllocator<std::pair<const K, V>>
>;

// Factory function
template <class K, class V>
[[nodiscard]] tunordered_map<K, V> make_unordered_map(core::mem::MemTag tag) {
    auto& mm = *core::mem::MemoryManager::get();
	if(!core::mem::MemoryManager::get())
		throw std::runtime_error("Memory manager uninitialized.");
    return tunordered_map<K, V>(
        0,
        std::conditional_t<std::is_same_v<K, tstring>, TStringHash, std::hash<K>>{},
        std::conditional_t<std::is_same_v<K, tstring>, TStringEqual, std::equal_to<K>>{},
        core::mem::PoolTaggedAllocator<std::pair<const K, V>>(&mm.arena(tag))
    );
}
//clang-format on

} // namespace stl
