#pragma once

#include "SDL3/SDL_stdinc.h"
#include "core.h"
#include "result.h"
#include "types/vec2.h"
#include <float.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

// Column-major layout:
// | m00 m10 m20 |
// | m01 m11 m21 |
// | m02 m12 m22 |
typedef struct mat3 {
	f32 m00, m10, m20;
	f32 m01, m11, m21;
	f32 m02, m12, m22;
} mat3;
RESULT_TYPE(result_mat3, mat3, char *, NULL, string_free);

static const mat3 MAT3_IDENTITY = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};

static const mat3 MAT3_ZERO = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

// --- Basic operations ---
static inline mat3 mat3_add(mat3 a, mat3 b) {
	return (mat3){a.m00 + b.m00, a.m10 + b.m10, a.m20 + b.m20, a.m01 + b.m01, a.m11 + b.m11, a.m21 + b.m21, a.m02 + b.m02, a.m12 + b.m12, a.m22 + b.m22};
}

static inline mat3 mat3_sub(mat3 a, mat3 b) {
	return (mat3){a.m00 - b.m00, a.m10 - b.m10, a.m20 - b.m20, a.m01 - b.m01, a.m11 - b.m11, a.m21 - b.m21, a.m02 - b.m02, a.m12 - b.m12, a.m22 - b.m22};
}

static inline mat3 mat3_mul(mat3 a, mat3 b) {
	return (mat3){a.m00 * b.m00 + a.m10 * b.m01 + a.m20 * b.m02, a.m00 * b.m10 + a.m10 * b.m11 + a.m20 * b.m12, a.m00 * b.m20 + a.m10 * b.m21 + a.m20 * b.m22,
				  a.m01 * b.m00 + a.m11 * b.m01 + a.m21 * b.m02, a.m01 * b.m10 + a.m11 * b.m11 + a.m21 * b.m12, a.m01 * b.m20 + a.m11 * b.m21 + a.m21 * b.m22,
				  a.m02 * b.m00 + a.m12 * b.m01 + a.m22 * b.m02, a.m02 * b.m10 + a.m12 * b.m11 + a.m22 * b.m12, a.m02 * b.m20 + a.m12 * b.m21 + a.m22 * b.m22};
}

static inline mat3 mat3_mul_scalar(mat3 m, f32 s) { return (mat3){m.m00 * s, m.m10 * s, m.m20 * s, m.m01 * s, m.m11 * s, m.m21 * s, m.m02 * s, m.m12 * s, m.m22 * s}; }

static inline mat3 mat3_transpose(mat3 m) { return (mat3){m.m00, m.m01, m.m02, m.m10, m.m11, m.m12, m.m20, m.m21, m.m22}; }

static inline f32 mat3_determinant(mat3 m) { return m.m00 * (m.m11 * m.m22 - m.m21 * m.m12) - m.m10 * (m.m01 * m.m22 - m.m21 * m.m02) + m.m20 * (m.m01 * m.m12 - m.m11 * m.m02); }

static inline mat3 mat3_inverse(mat3 m) {
	f32 det = mat3_determinant(m);
	if (fabsf(det) < FLT_EPSILON)
		return MAT3_ZERO;
	f32 inv_det = 1.0f / det;
	return (mat3){(m.m11 * m.m22 - m.m21 * m.m12) * inv_det, (m.m20 * m.m12 - m.m10 * m.m22) * inv_det, (m.m10 * m.m21 - m.m20 * m.m11) * inv_det,
				  (m.m21 * m.m02 - m.m01 * m.m22) * inv_det, (m.m00 * m.m22 - m.m20 * m.m02) * inv_det, (m.m20 * m.m01 - m.m00 * m.m21) * inv_det,
				  (m.m01 * m.m12 - m.m11 * m.m02) * inv_det, (m.m10 * m.m02 - m.m00 * m.m12) * inv_det, (m.m00 * m.m11 - m.m10 * m.m01) * inv_det};
}

static inline f32 mat3_trace(mat3 m) { return m.m00 + m.m11 + m.m22; }

// --- Transformation matrices (column-major) ---
static inline mat3 mat3_translate(vec2 t) { return (mat3){1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, t.x, t.y, 1.0f}; }

static inline mat3 mat3_scale(vec2 s) { return (mat3){s.x, 0.0f, 0.0f, 0.0f, s.y, 0.0f, 0.0f, 0.0f, 1.0f}; }

static inline mat3 mat3_rotate(f32 angle_rad) {
	f32 c = cosf(angle_rad);
	f32 s = sinf(angle_rad);
	return (mat3){c, s, 0.0f, -s, c, 0.0f, 0.0f, 0.0f, 1.0f};
}

static inline mat3 mat3_shear(f32 x, f32 y) { return (mat3){1.0f, y, 0.0f, x, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f}; }

static inline mat3 mat3_lerp(mat3 a, mat3 b, f32 t) {
	return (mat3){a.m00 + (b.m00 - a.m00) * t, a.m10 + (b.m10 - a.m10) * t, a.m20 + (b.m20 - a.m20) * t, a.m01 + (b.m01 - a.m01) * t, a.m11 + (b.m11 - a.m11) * t,
				  a.m21 + (b.m21 - a.m21) * t, a.m02 + (b.m02 - a.m02) * t, a.m12 + (b.m12 - a.m12) * t, a.m22 + (b.m22 - a.m22) * t};
}

static inline bool mat3_equal(mat3 a, mat3 b, f32 epsilon) {
	for (int i = 0; i < 9; i++) {
		f32 *va = (f32 *)&a;
		f32 *vb = (f32 *)&b;
		if (fabsf(va[i] - vb[i]) > epsilon)
			return false;
	}
	return true;
}

static inline mat3 mat3_from_trs(vec2 pos, f32 rot_rad, vec2 scale) {
	f32 c = SDL_cosf(rot_rad);
	f32 s = SDL_sinf(rot_rad);
	mat3 m;
	// column 0
	m.m00 = c * scale.x; // x-axis x
	m.m10 = s * scale.x; // x-axis y
	m.m20 = 0.0f;		 // x-axis z (unused for 2D affine)
	// column 1
	m.m01 = -s * scale.y; // y-axis x
	m.m11 = c * scale.y;  // y-axis y
	m.m21 = 0.0f;		  // y-axis z
	// column 2 = translation + depth
	m.m02 = pos.x; // tx
	m.m12 = pos.y; // ty
	m.m22 = 1.0f;  // depth (default 1.0)
	return m;
}

#ifdef __cplusplus
}
#endif
