#include "types/mat4.h"
#include <math.h>

mat4 mat4_create_ortho_off_center(f32 left, f32 right, f32 bottom, f32 top, f32 z_near, f32 z_far) {
	return (mat4){
		2.0f / (right - left),	   0, 0, 0, 0, 2.0f / (top - bottom), 0, 0, 0, 0, 1.0f / (z_near - z_far), 0, (left + right) / (left - right), (top + bottom) / (bottom - top),
		z_near / (z_near - z_far), 1};
}

mat4 mat4_create_perspective_fov(f32 fov, f32 aspect_ratio, f32 near_distance, f32 far_distance) {
	f32 f = 1.0f / tanf(fov * 0.5f);

	return (mat4){
		f / aspect_ratio, 0, 0, 0, 0, f, 0, 0, 0, 0, far_distance / (near_distance - far_distance), -1, 0, 0, (near_distance * far_distance) / (near_distance - far_distance), 0};
}

mat4 mat4_multiply(mat4 a, mat4 b) {
	mat4 r;
	r.m11 = a.m11 * b.m11 + a.m12 * b.m21 + a.m13 * b.m31 + a.m14 * b.m41;
	r.m12 = a.m11 * b.m12 + a.m12 * b.m22 + a.m13 * b.m32 + a.m14 * b.m42;
	r.m13 = a.m11 * b.m13 + a.m12 * b.m23 + a.m13 * b.m33 + a.m14 * b.m43;
	r.m14 = a.m11 * b.m14 + a.m12 * b.m24 + a.m13 * b.m34 + a.m14 * b.m44;
	r.m21 = a.m21 * b.m11 + a.m22 * b.m21 + a.m23 * b.m31 + a.m24 * b.m41;
	r.m22 = a.m21 * b.m12 + a.m22 * b.m22 + a.m23 * b.m32 + a.m24 * b.m42;
	r.m23 = a.m21 * b.m13 + a.m22 * b.m23 + a.m23 * b.m33 + a.m24 * b.m43;
	r.m24 = a.m21 * b.m14 + a.m22 * b.m24 + a.m23 * b.m34 + a.m24 * b.m44;
	r.m31 = a.m31 * b.m11 + a.m32 * b.m21 + a.m33 * b.m31 + a.m34 * b.m41;
	r.m32 = a.m31 * b.m12 + a.m32 * b.m22 + a.m33 * b.m32 + a.m34 * b.m42;
	r.m33 = a.m31 * b.m13 + a.m32 * b.m23 + a.m33 * b.m33 + a.m34 * b.m43;
	r.m34 = a.m31 * b.m14 + a.m32 * b.m24 + a.m33 * b.m34 + a.m34 * b.m44;
	r.m41 = a.m41 * b.m11 + a.m42 * b.m21 + a.m43 * b.m31 + a.m44 * b.m41;
	r.m42 = a.m41 * b.m12 + a.m42 * b.m22 + a.m43 * b.m32 + a.m44 * b.m42;
	r.m43 = a.m41 * b.m13 + a.m42 * b.m23 + a.m43 * b.m33 + a.m44 * b.m43;
	r.m44 = a.m41 * b.m14 + a.m42 * b.m24 + a.m43 * b.m34 + a.m44 * b.m44;
	return r;
}

mat4 mat4_create_rotation_z(f32 radians) {
	f32 c = cosf(radians);
	f32 s = sinf(radians);
	return (mat4){c, s, 0, 0, -s, c, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
}

mat4 mat4_create_translation(f32 x, f32 y, f32 z) { return (mat4){1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1}; }
