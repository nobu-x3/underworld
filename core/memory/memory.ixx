module;
#include <cassert>
#include <iostream>
#include <vector>

export module core:memory;
import :types;
import :allocators;
import :utils;

export namespace core::mem {
enum class MemTag : u8 { Render, Logic, Physics, Count };

// compile-time tag tokens (for zero-overhead factories)
template <MemTag V> struct tag_t {
	static constexpr MemTag value = V;
};
inline constexpr tag_t<MemTag::Render> render_tag{};
inline constexpr tag_t<MemTag::Logic> logic_tag{};
inline constexpr tag_t<MemTag::Physics> physics_tag{};

inline constexpr size_t align_up(size_t x, size_t a) {
	assert((a & (a - 1)) == 0 && "Alignment must be a power of two");
	const size_t mask = a - 1;
	return (x + mask) & ~mask;
}

struct Budgets {
	size_t render = mebibytes(300);
	size_t logic = mebibytes(400);
	size_t physics = mebibytes(400);
	inline size_t total() const { return render + logic + physics; }
};

class MemoryManager {
  public:
	explicit MemoryManager(Budgets budgets);
	inline LinearArena &arena(MemTag tag) {
		const auto index = static_cast<i32>(tag);
		assert(index >= 0 && index < static_cast<i32>(MemTag::Count));
		return arenas_[index];
	}
	inline const LinearArena &arena(MemTag tag) const {
		const auto index = static_cast<i32>(tag);
		assert(index >= 0 && index < static_cast<i32>(MemTag::Count));
		return arenas_[index];
	}
	void report(std::ostream &os) const;
	void reset(MemTag tag);
	void reset_all();

  private:
	std::vector<byte> backing_;
	LinearArena arenas_[static_cast<i32>(MemTag::Count)];
};

} // namespace core::mem
