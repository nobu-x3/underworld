module;
#include <stdexcept>
#include <cassert>
#include <string>

export module core:string;

export import :allocators;
export import :memory;

export namespace stl {

	struct TStringHash {
    using is_transparent = void;
    size_t operator()(std::string_view sv) const {
        return std::hash<std::string_view>{}(sv);
    }
};

struct TStringEqual {
    using is_transparent = void;
    bool operator()(std::string_view a, std::string_view b) const {
        return a == b;
    }
};

using std::string;

using tstring = std::basic_string<char, std::char_traits<char>, core::mem::LinearTaggedAllocator<char>>;

template <typename... Args> [[nodiscard]] tstring make_string(core::mem::MemTag tag, Args &&...args) {
	auto* mm = core::mem::MemoryManager::get();
	assert(mm);
	if(!mm) {
		throw std::runtime_error("Memory Manager not initialized.");
	}
	auto *arena = &mm->arena(tag);
	assert(arena);
	return tstring(std::forward<Args>(args)..., core::mem::LinearTaggedAllocator<char>(arena));
}

using tmp_tstring = std::basic_string<char, std::char_traits<char>, core::mem::TempAllocator<char>>;
} // namespace stl

