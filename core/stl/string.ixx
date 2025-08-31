module;
#include <cassert>
#include <string>

export module core:string;

export import :allocators;
export import :memory;

export namespace stl {
using std::string;

template <class CharT = char> using tstring = std::basic_string<CharT, std::char_traits<CharT>, core::mem::LinearTaggedAllocator<CharT>>;

template <class CharT = char> tstring<CharT> make_string(core::mem::MemoryManager &mm, core::mem::MemTag tag) {
	auto *arena = &mm.arena(tag);
	assert(arena);
	return tstring<CharT>(core::mem::LinearTaggedAllocator<CharT>(arena));
}

} // namespace stl
