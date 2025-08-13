#pragma once

#include "core.h"
#include "result.h"
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	f32 x, y;
} vec2;

#define VEC2_ZERO                                                                                                                                                                  \
	(vec2) { 0.f, 0.f }

static inline vec2 vec2_add(vec2 a, vec2 b) { return (vec2){a.x + b.x, a.y + b.y}; }
static inline vec2 vec2_sub(vec2 a, vec2 b) { return (vec2){a.x - b.x, a.y - b.y}; }
static inline vec2 vec2_scale(vec2 a, f32 scalar) { return (vec2){a.x * scalar, a.y * scalar}; }
static inline f32 vec2_len(vec2 a) { return sqrtf((a.x * a.x) + (a.y + a.y)); }
static inline f32 vec2_len2(vec2 a) { return (a.x * a.x) + (a.y + a.y); }
static inline vec2 vec2_mul(vec2 a, vec2 b) { return (vec2){a.x * b.x, a.y * b.y}; }
static inline vec2 vec2_div(vec2 a, vec2 b) { return (vec2){a.x / b.x, a.y / b.y}; }
static inline vec2 vec2_div_scalar(vec2 a, f32 scalar) { return (vec2){a.x / scalar, a.y / scalar}; }
static inline f32 vec2_dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
static inline f32 vec2_cross(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }
static inline vec2 vec2_normalize(vec2 a) {
	float len = vec2_len(a);
	return (len > 0.0f) ? vec2_scale(a, 1.0 / len) : VEC2_ZERO;
}
static inline vec2 vec2_negate(vec2 a) { return (vec2){-a.x, -a.y}; }
static inline vec2 vec2_lerp(vec2 a, vec2 b, float t) { return (vec2){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}; }
static inline int vec2_equal(vec2 a, vec2 b, float epsilon) { return fabsf(a.x - b.x) <= epsilon && fabsf(a.y - b.y) <= epsilon; }
static inline vec2 vec2_clamp(vec2 v, vec2 min, vec2 max) { return (vec2){fmaxf(min.x, fminf(max.x, v.x)), fmaxf(min.y, fminf(max.y, v.y))}; }
static inline vec2 vec2_max(vec2 a, vec2 b) { return (vec2){(a.x > b.x) ? a.x : b.x, (a.y > b.y) ? a.y : b.y}; }
static inline vec2 vec2_min(vec2 a, vec2 b) { return (vec2){(a.x < b.x) ? a.x : b.x, (a.y < b.y) ? a.y : b.y}; }

RESULT_TYPE(result_vec2, vec2, char *, NULL, string_free);

#ifdef __cplusplus
}
#endif
