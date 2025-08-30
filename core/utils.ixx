export module core:utils;

import :types;

export constexpr inline u64 gibibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL * 1024ULL); }
export constexpr inline u64 mebibytes(u32 amount) { return ((amount) * 1024ULL * 1024ULL); }
export constexpr inline u64 kibibytes(u32 amount) { return ((amount) * 1024ULL); }
export constexpr inline u64 gigabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL * 1000ULL); }
export constexpr inline u64 megabytes(u32 amount) { return ((amount) * 1000ULL * 1000ULL); }
export constexpr inline u64 kilobytes(u32 amount) { return ((amount) * 1000ULL); }

export constexpr f32 PI = 3.14159265358979323846f;
export inline f32 to_rad(f32 degrees) { return degrees * (PI/180.f); }
export inline f32 to_deg(f32 radians) { return radians * (180.f/PI); }
