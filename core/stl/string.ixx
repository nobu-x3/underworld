module;
#include <cassert>
#include <string>

export module core:string;

export import :allocators;
export import :memory;

export namespace stl {
using std::string;

using tstring = std::basic_string<char, std::char_traits<char>, core::mem::LinearTaggedAllocator<char>>;

[[nodiscard]] tstring make_string(core::mem::MemoryManager &mm, core::mem::MemTag tag) {
	auto *arena = &mm.arena(tag);
	assert(arena);
	return tstring(core::mem::LinearTaggedAllocator<char>(arena));
}

} // namespace stl

namespace std {
    template<>
    struct hash<stl::tstring> {
        size_t operator()(const stl::tstring &s) const noexcept {
            // Hash via string_view to reuse standard text hashing logic (allocator-agnostic)
            return std::hash<std::string_view>()(std::string_view(s.data(), s.size()));
        }
    };
}

export namespace stl {
	using tmp_tstring = std::basic_string<char, std::char_traits<char>, core::mem::TempAllocator<char>>;
}