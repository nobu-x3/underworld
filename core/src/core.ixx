export module core;
#include <cstdint>
#include <cstddef>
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

export inline u64 gibibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL * 1024ULL); }
export inline u64 mebibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL); }
export inline u64 kibibytes(u32 amount) { return ((amount) * 1024ULL); }
export inline u64 gigabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL * 1000ULL); }
export inline u64 megabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL); }
export inline u64 kilobytes(u32 amount) { return ((amount) * 1000ULL); }

export constexpr f32 PI = 3.14159265358979323846f;
export inline f32 to_rad(f32 degrees) { return degrees * (PI/180.f); }
export inline f32 to_deg(f32 radians) { return radians * (180.f/PI); }
