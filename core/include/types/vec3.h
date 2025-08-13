#pragma once

#include "core.h"
#include "result.h"
#include <float.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

// Vector structure
typedef struct {
	f32 x, y, z;
} vec3;

// Constants
static const vec3 VEC3_ZERO = {0.0f, 0.0f, 0.0f};
static const vec3 VEC3_ONE = {1.0f, 1.0f, 1.0f};
static const vec3 VEC3_UNIT_X = {1.0f, 0.0f, 0.0f};
static const vec3 VEC3_UNIT_Y = {0.0f, 1.0f, 0.0f};
static const vec3 VEC3_UNIT_Z = {0.0f, 0.0f, 1.0f};

static inline vec3 vec3_add(vec3 a, vec3 b) { return (vec3){a.x + b.x, a.y + b.y, a.z + b.z}; }

static inline vec3 vec3_sub(vec3 a, vec3 b) { return (vec3){a.x - b.x, a.y - b.y, a.z - b.z}; }

static inline vec3 vec3_scale(vec3 v, f32 scalar) { return (vec3){v.x * scalar, v.y * scalar, v.z * scalar}; }

static inline vec3 vec3_mul(vec3 a, vec3 b) { return (vec3){a.x * b.x, a.y * b.y, a.z * b.z}; }

static inline vec3 vec3_div(vec3 a, vec3 b) { return (vec3){a.x / b.x, a.y / b.y, a.z / b.z}; }

static inline vec3 vec3_div_scalar(vec3 v, f32 scalar) {
	f32 inv = 1.0f / scalar;
	return vec3_scale(v, inv);
}

static inline f32 vec3_dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static inline vec3 vec3_cross(vec3 a, vec3 b) { return (vec3){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

static inline f32 vec3_len(vec3 v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

static inline f32 vec3_len2(vec3 v) { return v.x * v.x + v.y * v.y + v.z * v.z; }

static inline vec3 vec3_normalize(vec3 v) {
	f32 len = vec3_len(v);
	return (len > 0.0f) ? vec3_scale(v, 1.0f / len) : VEC3_ZERO;
}

static inline f32 vec3_distance(vec3 a, vec3 b) { return vec3_len(vec3_sub(b, a)); }

static inline f32 vec3_distance_sq(vec3 a, vec3 b) {
	vec3 diff = vec3_sub(b, a);
	return vec3_len2(diff);
}

static inline vec3 vec3_negate(vec3 v) { return (vec3){-v.x, -v.y, -v.z}; }

static inline vec3 vec3_abs(vec3 v) { return (vec3){fabsf(v.x), fabsf(v.y), fabsf(v.z)}; }

static inline vec3 vec3_floor(vec3 v) { return (vec3){floorf(v.x), floorf(v.y), floorf(v.z)}; }

static inline vec3 vec3_ceil(vec3 v) { return (vec3){ceilf(v.x), ceilf(v.y), ceilf(v.z)}; }

static inline vec3 vec3_round(vec3 v) { return (vec3){roundf(v.x), roundf(v.y), roundf(v.z)}; }

static inline vec3 vec3_max(vec3 a, vec3 b) { return (vec3){fmaxf(a.x, b.x), fmaxf(a.y, b.y), fmaxf(a.z, b.z)}; }

static inline vec3 vec3_min(vec3 a, vec3 b) { return (vec3){fminf(a.x, b.x), fminf(a.y, b.y), fminf(a.z, b.z)}; }

static inline vec3 vec3_clamp(vec3 v, vec3 min, vec3 max) { return (vec3){fmaxf(min.x, fminf(max.x, v.x)), fmaxf(min.y, fminf(max.y, v.y)), fmaxf(min.z, fminf(max.z, v.z))}; }

static inline vec3 vec3_clamp_scalar(vec3 v, f32 min, f32 max) { return vec3_clamp(v, (vec3){min, min, min}, (vec3){max, max, max}); }

static inline vec3 vec3_project(vec3 v, vec3 onto) {
	f32 len_sq = vec3_len2(onto);
	if (len_sq < FLT_EPSILON)
		return VEC3_ZERO;
	return vec3_scale(onto, vec3_dot(v, onto) / len_sq);
}

static inline vec3 vec3_reject(vec3 v, vec3 from) {
	vec3 proj = vec3_project(v, from);
	return vec3_sub(v, proj);
}

static inline vec3 vec3_reflect(vec3 v, vec3 normal) {
	f32 d = vec3_dot(v, normal);
	return (vec3){v.x - 2.0f * d * normal.x, v.y - 2.0f * d * normal.y, v.z - 2.0f * d * normal.z};
}

static inline vec3 vec3_lerp(vec3 a, vec3 b, f32 t) { return (vec3){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }

static inline vec3 vec3_slerp(vec3 a, vec3 b, f32 t) {
	f32 dot = vec3_dot(a, b);
	dot = fmaxf(-1.0f, fminf(1.0f, dot)); // Clamp to avoid NaN

	f32 theta = acosf(dot) * t;
	vec3 relative = vec3_normalize(vec3_sub(b, vec3_scale(a, dot)));
	return vec3_add(vec3_scale(a, cosf(theta)), vec3_scale(relative, sinf(theta)));
}

static inline bool vec3_equal(vec3 a, vec3 b, f32 epsilon) { return fabsf(a.x - b.x) <= epsilon && fabsf(a.y - b.y) <= epsilon && fabsf(a.z - b.z) <= epsilon; }

static inline f32 vec3_at(vec3 v, int index) {
	switch (index) {
	case 0:
		return v.x;
	case 1:
		return v.y;
	case 2:
		return v.z;
	default:
		return 0.0f;
	}
}

static inline vec3 vec3_rotate(vec3 v, vec3 axis, f32 angle_rad) {
	axis = vec3_normalize(axis);
	f32 cos_a = cosf(angle_rad);
	f32 sin_a = sinf(angle_rad);
	return vec3_add(vec3_add(vec3_scale(v, cos_a), vec3_scale(vec3_cross(axis, v), sin_a)), vec3_scale(axis, vec3_dot(axis, v) * (1 - cos_a)));
}

static inline vec3 vec3_from_array(f32 arr[3]) { return (vec3){arr[0], arr[1], arr[2]}; }

static inline void vec3_to_array(vec3 v, f32 out[3]) {
	out[0] = v.x;
	out[1] = v.y;
	out[2] = v.z;
}

RESULT_TYPE(result_vec3, vec3, char *, NULL, string_free);

#ifdef __cplusplus
}
#endif
