#pragma once

namespace sf::mem {

enum class MemTag : u8 { Render, Logic, Physics, Count };

// compile-time tag tokens (for zero-overhead factories)
template <MemTag V> struct tag_t {
	static constexpr MemTag value = V;
};
inline constexpr tag_t<MemTag::Render> render_tag{};
inline constexpr tag_t<MemTag::Logic> logic_tag{};
inline constexpr tag_t<MemTag::Physics> physics_tag{};

static inline std::size_t align_up(std::size_t x, std::size_t a) {
	const std::size_t mask = a - 1;
	return (x + mask) & ~mask;
}

} // namespace sf::mem
