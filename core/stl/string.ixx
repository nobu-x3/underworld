module;
#include <cassert>
#include <string>

export module core:string;

export import :allocators;
export import :memory;

export namespace stl {
using std::string;

template <class CharT = char> using tstring = std::basic_string<CharT, std::char_traits<CharT>, mem::LinearTaggedAllocator<CharT>>;

template <class CharT = char> 
tstring<CharT> make_string(mem::MemoryManager &mm, mem::MemTag tag) { 
    auto* arena = &mm.arena(tag);
    assert(arena);
    return tstring<CharT>(mem::LinearTaggedAllocator<CharT>(arena)); 
}

} // namespace stl