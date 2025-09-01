module;
#include <cassert>
#include <iostream>
#include <new>
#include <type_traits>
#include <vector>

export module core:memory;
import :types;
import :allocators;
import :utils;

export namespace core::mem {
enum class MemTag : u8 { Render, Logic, Physics, Temp, Count };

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
	size_t temp = mebibytes(64);
	inline size_t total() const { return render + logic + physics + temp; }
};

class MemoryManager {
  public:
	explicit MemoryManager(Budgets budgets);
	inline ~MemoryManager() noexcept {
		if (g_instance == this)
			g_instance = nullptr;
	}
	MemoryManager(const MemoryManager &) = delete;
	MemoryManager &operator=(const MemoryManager &) = delete;
	MemoryManager(MemoryManager &&) = delete;
	MemoryManager &operator=(const MemoryManager &&) = delete;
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
	static MemoryManager *get() noexcept { return g_instance; }

  private:
	std::vector<byte> backing_;
	LinearArena arenas_[static_cast<i32>(MemTag::Count)];
	inline static MemoryManager *g_instance = nullptr;
};

template <typename T> class TempAllocator {
  public:
	using value_type = T;
	using is_always_equal = std::true_type;

	TempAllocator() noexcept : arena_(nullptr) {
		// if a global memory manager exists, use its Temp arena
		if (auto *mm = MemoryManager::get()) {
			arena_ = &mm->arena(MemTag::Temp);
		}
	}

	explicit TempAllocator(LinearArena *a) noexcept : arena_(a) {}

	template <typename U> TempAllocator(const TempAllocator<U> &other) noexcept : arena_(other.arena_) {}

	T *allocate(std::size_t n) {
		assert(arena_ && "TempAllocator requires a valid arena (MemoryManager not created?)");
		void *p = arena_->allocate(n * sizeof(T), alignof(T));
		if (!p)
			throw std::bad_alloc();
		return static_cast<T *>(p);
	}

	void deallocate(T *, std::size_t) noexcept {
		// no-op; reuse freed on reset
	}

	template <typename U> struct rebind {
		using other = TempAllocator<U>;
	};
	template <typename U> friend class TempAllocator;

	bool operator==(const TempAllocator &o) const noexcept { return arena_ == o.arena_; }
	bool operator!=(const TempAllocator &o) const noexcept { return arena_ != o.arena_; }

	LinearArena *arena() const noexcept { return arena_; }

  private:
	LinearArena *arena_;
};

} // namespace core::mem
