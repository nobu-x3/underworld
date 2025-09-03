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

using tmp_tstring = std::basic_string<char, std::char_traits<char>, core::mem::TempAllocator<char>>;

} // namespace stl
