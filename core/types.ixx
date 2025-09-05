module;
#include <cassert>
#include <cmath>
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

export struct Rect {
	f64 x;
	f64 y;
	f64 width;
	f64 height;
};

export struct IRect {
	i32 x;
	i32 y;
	i32 width;
	i32 height;
};

export struct TextureRef {
	u32 subtexture_index;
	Rect position;
};

export struct Color {
	f32 r, g, b, a;
};

// math.hpp

export struct vec2 {
	f32 x, y;
	constexpr vec2() noexcept : x(0), y(0) {}
	constexpr vec2(f32 _x, f32 _y) noexcept : x(_x), y(_y) {}

	vec2 operator+(vec2 o) const noexcept { return {x + o.x, y + o.y}; }
	vec2 operator-(vec2 o) const noexcept { return {x - o.x, y - o.y}; }
	vec2 operator-() const noexcept { return {-x, -y}; }

	vec2 &operator+=(vec2 o) noexcept {
		x += o.x;
		y += o.y;
		return *this;
	}
	vec2 &operator-=(vec2 o) noexcept {
		x -= o.x;
		y -= o.y;
		return *this;
	}

	vec2 operator*(f32 s) const noexcept { return {x * s, y * s}; }
	vec2 operator/(f32 s) const noexcept {
		assert(s != 0);
		return {x / s, y / s};
	}

	vec2 &operator*=(f32 s) noexcept {
		x *= s;
		y *= s;
		return *this;
	}
	vec2 &operator/=(f32 s) noexcept {
		assert(s != 0);
		x /= s;
		y /= s;
		return *this;
	}

	f32 length() const noexcept { return std::sqrt(x * x + y * y); }
	vec2 normalized() const noexcept {
		f32 l = length();
		return l == 0 ? vec2{0, 0} : (*this) / l;
	}
};

export inline vec2 operator*(f32 s, vec2 v) noexcept { return v * s; }
export inline f32 dot(const vec2 &a, const vec2 &b) noexcept { return a.x * b.x + a.y * b.y; }

export struct vec3 {
	f32 x, y, z;
	constexpr vec3() noexcept : x(0), y(0), z(0) {}
	constexpr vec3(f32 _x, f32 _y, f32 _z) noexcept : x(_x), y(_y), z(_z) {}

	vec3 operator+(vec3 o) const noexcept { return {x + o.x, y + o.y, z + o.z}; }
	vec3 operator-(vec3 o) const noexcept { return {x - o.x, y - o.y, z - o.z}; }
	vec3 operator-() const noexcept { return {-x, -y, -z}; }

	vec3 &operator+=(vec3 o) noexcept {
		x += o.x;
		y += o.y;
		z += o.z;
		return *this;
	}
	vec3 &operator-=(vec3 o) noexcept {
		x -= o.x;
		y -= o.y;
		z -= o.z;
		return *this;
	}

	// scalar multiply / divide
	vec3 operator*(f32 s) const noexcept { return {x * s, y * s, z * s}; }
	vec3 operator/(f32 s) const noexcept {
		assert(s != 0);
		return {x / s, y / s, z / s};
	}
	vec3 &operator*=(f32 s) noexcept {
		x *= s;
		y *= s;
		z *= s;
		return *this;
	}
	vec3 &operator/=(f32 s) noexcept {
		assert(s != 0);
		x /= s;
		y /= s;
		z /= s;
		return *this;
	}

	f32 length() const noexcept { return std::sqrt(x * x + y * y + z * z); }
	vec3 normalized() const noexcept {
		f32 l = length();
		return l == 0 ? vec3{0, 0, 0} : (*this) / l;
	}
};

// dot separate
export inline f32 dot(const vec3 &a, const vec3 &b) noexcept { return a.x * b.x + a.y * b.y + a.z * b.z; }

// operator* between two vec3 -> CROSS product (as requested)
export inline vec3 operator*(const vec3 &a, const vec3 &b) noexcept { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
export inline vec3 operator*(const vec3 &v, f32 s) noexcept { return {v.x * s, v.y * s, v.z * s}; }

//
// mat3: column-major layout (no arrays)
// columns contiguous in memory: col0 = (m00,m10,m20), col1 = (m01,m11,m21), col2=(m02,m12,m22)
//
export struct mat3 {
	// column 0
	f32 m00, m10, m20;
	// column 1
	f32 m01, m11, m21;
	// column 2
	f32 m02, m12, m22;

	constexpr mat3() noexcept // uninitialized identity is useful, but provide default zeroes here
		: m00(1), m10(0), m20(0), m01(0), m11(1), m21(0), m02(0), m12(0), m22(1) {}

	static inline mat3 identity() noexcept { return mat3(); }
	static inline mat3 zero() noexcept {
		mat3 z;
		z.m00 = z.m10 = z.m20 = z.m01 = z.m11 = z.m21 = z.m02 = z.m12 = z.m22 = 0.0f;
		return z;
	}

	// multiply matrix * matrix (column-major): columns of result = this * columns_of(rhs)
	inline mat3 operator*(const mat3 &rhs) const noexcept {
		mat3 r;
		// compute each column r_col = (*this) * rhs_col
		// r_col.x = m00*rcx + m01*rcy + m02*rcz ... careful with indices per column-major mapping:
		r.m00 = m00 * rhs.m00 + m01 * rhs.m10 + m02 * rhs.m20;
		r.m10 = m10 * rhs.m00 + m11 * rhs.m10 + m12 * rhs.m20;
		r.m20 = m20 * rhs.m00 + m21 * rhs.m10 + m22 * rhs.m20;

		r.m01 = m00 * rhs.m01 + m01 * rhs.m11 + m02 * rhs.m21;
		r.m11 = m10 * rhs.m01 + m11 * rhs.m11 + m12 * rhs.m21;
		r.m21 = m20 * rhs.m01 + m21 * rhs.m11 + m22 * rhs.m21;

		r.m02 = m00 * rhs.m02 + m01 * rhs.m12 + m02 * rhs.m22;
		r.m12 = m10 * rhs.m02 + m11 * rhs.m12 + m12 * rhs.m22;
		r.m22 = m20 * rhs.m02 + m21 * rhs.m12 + m22 * rhs.m22;

		return r;
	}

	// multiply matrix * vec (interpreted as column-vector): v' = M * v
	inline vec3 operator*(const vec3 &v) const noexcept { return {m00 * v.x + m01 * v.y + m02 * v.z, m10 * v.x + m11 * v.y + m12 * v.z, m20 * v.x + m21 * v.y + m22 * v.z}; }

	inline mat3 transpose() const noexcept {
		// transpose switches rows <-> columns; given column-major fields:
		// element (row i, col j) becomes (row j, col i)
		return mat3{// We need to construct by columns (col0,col1,col2) in our field order.
					// After transpose, new col0 = old row0 = (m00, m01, m02)
					m00, m01, m02,
					// new col1 = old row1 = (m10, m11, m12)
					m10, m11, m12,
					// new col2 = old row2 = (m20, m21, m22)
					m20, m21, m22};
	}

	// determinant (same formula as for column-major mapping)
	inline f32 determinant() const noexcept { return m00 * (m11 * m22 - m12 * m21) - m01 * (m10 * m22 - m12 * m20) + m02 * (m10 * m21 - m11 * m20); }

	inline mat3 inverse() const noexcept {
		f32 det = determinant();
		if (std::fabs(det) < 1e-9f)
			return mat3::zero();
		f32 inv = 1.0f / det;
		// Cofactor matrix transposed / adjugate then * inv
		mat3 r;
		r.m00 = (m11 * m22 - m12 * m21) * inv;
		r.m01 = (m02 * m21 - m01 * m22) * inv;
		r.m02 = (m01 * m12 - m02 * m11) * inv;

		r.m10 = (m12 * m20 - m10 * m22) * inv;
		r.m11 = (m00 * m22 - m02 * m20) * inv;
		r.m12 = (m02 * m10 - m00 * m12) * inv;

		r.m20 = (m10 * m21 - m11 * m20) * inv;
		r.m21 = (m01 * m20 - m00 * m21) * inv;
		r.m22 = (m00 * m11 - m01 * m10) * inv;
		return r;
	}

	// helpers to build transforms (column-major)
	static inline mat3 translate(const vec2 &t) noexcept { return mat3{1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, t.x, t.y, 1.0f}; }
	static inline mat3 scale(const vec2 &s) noexcept { return mat3{s.x, 0.0f, 0.0f, 0.0f, s.y, 0.0f, 0.0f, 0.0f, 1.0f}; }
	static inline mat3 rotate(f32 radians) noexcept {
		f32 c = std::cos(radians);
		f32 s = std::sin(radians);
		return mat3{c, s, 0.0f, -s, c, 0.0f, 0.0f, 0.0f, 1.0f};
	}

	// TRS: scale -> rotate -> translate
	static inline mat3 from_trs(const vec2 &pos, f32 rot_rad, const vec2 &scale) noexcept {
		f32 c = std::cos(rot_rad), s = std::sin(rot_rad);
		return mat3{c * scale.x, s * scale.x, 0.0f, -s * scale.y, c * scale.y, 0.0f, pos.x, pos.y, 1.0f};
	}

	// allow aggregate initialization via the same order as struct fields
	constexpr mat3(f32 a00, f32 a10, f32 a20, f32 a01, f32 a11, f32 a21, f32 a02, f32 a12, f32 a22) noexcept
		: m00(a00), m10(a10), m20(a20), m01(a01), m11(a11), m21(a21), m02(a02), m12(a12), m22(a22) {}
};

//
// mat4: column-major; fields ordered by column (col0, col1, col2, col3):
// m11 m21 m31 m41 | m12 m22 m32 m42 | m13 m23 m33 m43 | m14 m24 m34 m44
//
export struct mat4 {
	// column 1
	f32 m11, m21, m31, m41;
	// column 2
	f32 m12, m22, m32, m42;
	// column 3
	f32 m13, m23, m33, m43;
	// column 4
	f32 m14, m24, m34, m44;

	constexpr mat4() noexcept : m11(1), m21(0), m31(0), m41(0), m12(0), m22(1), m32(0), m42(0), m13(0), m23(0), m33(1), m43(0), m14(0), m24(0), m34(0), m44(1) {}

	static inline mat4 identity() noexcept { return mat4(); }

	inline mat4 operator*(const mat4 &b) const noexcept {
		mat4 a = *this;
		mat4 r;
		// compute element-wise using column-major logic: r_col_j = a * b_col_j
		// column 0 (b.m11,b.m21,b.m31,b.m41)
		r.m11 = a.m11 * b.m11 + a.m12 * b.m21 + a.m13 * b.m31 + a.m14 * b.m41;
		r.m21 = a.m21 * b.m11 + a.m22 * b.m21 + a.m23 * b.m31 + a.m24 * b.m41;
		r.m31 = a.m31 * b.m11 + a.m32 * b.m21 + a.m33 * b.m31 + a.m34 * b.m41;
		r.m41 = a.m41 * b.m11 + a.m42 * b.m21 + a.m43 * b.m31 + a.m44 * b.m41;

		// column 1
		r.m12 = a.m11 * b.m12 + a.m12 * b.m22 + a.m13 * b.m32 + a.m14 * b.m42;
		r.m22 = a.m21 * b.m12 + a.m22 * b.m22 + a.m23 * b.m32 + a.m24 * b.m42;
		r.m32 = a.m31 * b.m12 + a.m32 * b.m22 + a.m33 * b.m32 + a.m34 * b.m42;
		r.m42 = a.m41 * b.m12 + a.m42 * b.m22 + a.m43 * b.m32 + a.m44 * b.m42;

		// column 2
		r.m13 = a.m11 * b.m13 + a.m12 * b.m23 + a.m13 * b.m33 + a.m14 * b.m43;
		r.m23 = a.m21 * b.m13 + a.m22 * b.m23 + a.m23 * b.m33 + a.m24 * b.m43;
		r.m33 = a.m31 * b.m13 + a.m32 * b.m23 + a.m33 * b.m33 + a.m34 * b.m43;
		r.m43 = a.m41 * b.m13 + a.m42 * b.m23 + a.m43 * b.m33 + a.m44 * b.m43;

		// column 3
		r.m14 = a.m11 * b.m14 + a.m12 * b.m24 + a.m13 * b.m34 + a.m14 * b.m44;
		r.m24 = a.m21 * b.m14 + a.m22 * b.m24 + a.m23 * b.m34 + a.m24 * b.m44;
		r.m34 = a.m31 * b.m14 + a.m32 * b.m24 + a.m33 * b.m34 + a.m34 * b.m44;
		r.m44 = a.m41 * b.m14 + a.m42 * b.m24 + a.m43 * b.m34 + a.m44 * b.m44;

		return r;
	}

	// multiply mat4 * vec4 (we provide vec3 version assuming w)
	inline vec3 operator*(const vec3 &v) const noexcept {
		// treat v as (x,y,z,1)
		f32 x = m11 * v.x + m12 * v.y + m13 * v.z + m14 * 1.0f;
		f32 y = m21 * v.x + m22 * v.y + m23 * v.z + m24 * 1.0f;
		f32 z = m31 * v.x + m32 * v.y + m33 * v.z + m34 * 1.0f;
		// ignore w (but can compute if needed)
		return {x, y, z};
	}

	// helpers
	static inline mat4 create_translation(f32 x, f32 y, f32 z) noexcept { return mat4{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1}; }

	static inline mat4 create_rotation_z(f32 radians) noexcept {
		f32 c = std::cos(radians), s = std::sin(radians);
		return mat4{c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
	}

	static inline mat4 create_ortho_off_center(f32 left, f32 right, f32 bottom, f32 top, f32 z_near, f32 z_far) noexcept {
		// column-major returned in field ordering
		return mat4{
			2.0f / (right - left),	   0, 0, 0, 0, 2.0f / (top - bottom), 0, 0, 0, 0, 1.0f / (z_near - z_far), 0, (left + right) / (left - right), (top + bottom) / (bottom - top),
			z_near / (z_near - z_far), 1};
	}

	static inline mat4 create_perspective_fov(f32 fov, f32 aspect_ratio, f32 near_distance, f32 far_distance) noexcept {
		f32 f = 1.0f / std::tan(fov * 0.5f);
		return mat4{f / aspect_ratio,
					0,
					0,
					0,
					0,
					f,
					0,
					0,
					0,
					0,
					far_distance / (near_distance - far_distance),
					-1,
					0,
					0,
					(near_distance * far_distance) / (near_distance - far_distance),
					0};
	}

	// construct via aggregate-initializer order (columns)
	constexpr mat4(f32 a11, f32 a21, f32 a31, f32 a41, f32 a12, f32 a22, f32 a32, f32 a42, f32 a13, f32 a23, f32 a33, f32 a43, f32 a14, f32 a24, f32 a34, f32 a44) noexcept
		: m11(a11), m21(a21), m31(a31), m41(a41), m12(a12), m22(a22), m32(a32), m42(a42), m13(a13), m23(a23), m33(a33), m43(a43), m14(a14), m24(a24), m34(a34), m44(a44) {}
};