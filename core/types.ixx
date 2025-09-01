module;
#include <cstddef>
#include <cstdint>

export module core:types;

export using std::uint8_t;
export using std::uint16_t;
export using std::uint32_t;
export using std::uint64_t;
export using std::int8_t;
export using std::int16_t;
export using std::int32_t;
export using std::int64_t;
export using std::byte;
export using std::size_t;

export using u8 = std::uint8_t;
export using u16 = std::uint16_t;
export using u32 = std::uint32_t;
export using u64 = std::uint64_t;
export using i8 = std::int8_t;
export using i16 = std::int16_t;
export using i32 = std::int32_t;
export using i64 = std::int64_t;
export using f32 = float;
export using f64 = double;
export using byte = std::byte;
export using size_t = decltype(sizeof(0));

struct Rect {
	f32 x;
	f32 y;
	f32 width;
	f32 height;
};

struct IRect {
	i32 x;
	i32 y;
	i32 width;
	i32 height;
};

struct TextureRef {
	Rect position;
	u32 subtexture_index;
};
