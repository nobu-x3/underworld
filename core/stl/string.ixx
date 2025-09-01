module;
#include <cassert>
#include <string>

export module core:string;

export import :allocators;
export import :memory;

export namespace stl {
using std::string;

template <class CharT = char, typename Alloc = core::mem::LinearTaggedAllocator<CharT>> using tstring = std::basic_string<CharT, std::char_traits<CharT>, Alloc>;

template <class CharT = char, typename Alloc = core::mem::LinearTaggedAllocator<CharT>>
[[nodiscard]] tstring<CharT> make_string(core::mem::MemoryManager &mm, core::mem::MemTag tag) {
	auto *arena = &mm.arena(tag);
	assert(arena);
	return tstring<CharT, Alloc>(Alloc(arena));
}

using tmp_tstring = tstring<char, core::mem::TempAllocator<char>>;

} // namespace stl
