export module core:utils;

import :types;

export namespace core {
constexpr inline u64 gibibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL * 1024ULL); }
constexpr inline u64 mebibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL); }
constexpr inline u64 kibibytes(u32 amount) { return ((amount) * 1024ULL); }
constexpr inline u64 gigabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL * 1000ULL); }
constexpr inline u64 megabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL); }
constexpr inline u64 kilobytes(u32 amount) { return ((amount) * 1000ULL); }

constexpr f32 PI = 3.14159265358979323846f;
inline f32 to_rad(f32 degrees) { return degrees * (PI / 180.f); }
inline f32 to_deg(f32 radians) { return radians * (180.f / PI); }
} // namespace core
