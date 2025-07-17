#include "types/matrix.h"
#include <math.h>

mtx4x4 mtx4x4_create_ortho_off_center(float left, float right, float bottom, float top, float z_near, float z_far) {
	return (mtx4x4){
		2.0f / (right - left),	   0, 0, 0, 0, 2.0f / (top - bottom), 0, 0, 0, 0, 1.0f / (z_near - z_far), 0, (left + right) / (left - right), (top + bottom) / (bottom - top),
		z_near / (z_near - z_far), 1,
	};
}

mtx4x4 mtx4x4_create_perspective_fov(float fov, float aspect_ratio, float near_distance, float far_distance) {
	float num = 1.0f / ((float)tan(fov * 0.5f));
	return (mtx4x4){num / aspect_ratio,
					0,
					0,
					0,
					0,
					num,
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

mtx4x4 mtx4x4_multiply(mtx4x4 matrix1, mtx4x4 matrix2) {
	mtx4x4 result;
	result.m11 = ((matrix1.m11 * matrix2.m11) + (matrix1.m12 * matrix2.m21) + (matrix1.m13 * matrix2.m31) + (matrix1.m14 * matrix2.m41));
	result.m12 = ((matrix1.m11 * matrix2.m12) + (matrix1.m12 * matrix2.m22) + (matrix1.m13 * matrix2.m32) + (matrix1.m14 * matrix2.m42));
	result.m13 = ((matrix1.m11 * matrix2.m13) + (matrix1.m12 * matrix2.m23) + (matrix1.m13 * matrix2.m33) + (matrix1.m14 * matrix2.m43));
	result.m14 = ((matrix1.m11 * matrix2.m14) + (matrix1.m12 * matrix2.m24) + (matrix1.m13 * matrix2.m34) + (matrix1.m14 * matrix2.m44));
	result.m21 = ((matrix1.m21 * matrix2.m11) + (matrix1.m22 * matrix2.m21) + (matrix1.m23 * matrix2.m31) + (matrix1.m24 * matrix2.m41));
	result.m22 = ((matrix1.m21 * matrix2.m12) + (matrix1.m22 * matrix2.m22) + (matrix1.m23 * matrix2.m32) + (matrix1.m24 * matrix2.m42));
	result.m23 = ((matrix1.m21 * matrix2.m13) + (matrix1.m22 * matrix2.m23) + (matrix1.m23 * matrix2.m33) + (matrix1.m24 * matrix2.m43));
	result.m24 = ((matrix1.m21 * matrix2.m14) + (matrix1.m22 * matrix2.m24) + (matrix1.m23 * matrix2.m34) + (matrix1.m24 * matrix2.m44));
	result.m31 = ((matrix1.m31 * matrix2.m11) + (matrix1.m32 * matrix2.m21) + (matrix1.m33 * matrix2.m31) + (matrix1.m34 * matrix2.m41));
	result.m32 = ((matrix1.m31 * matrix2.m12) + (matrix1.m32 * matrix2.m22) + (matrix1.m33 * matrix2.m32) + (matrix1.m34 * matrix2.m42));
	result.m33 = ((matrix1.m31 * matrix2.m13) + (matrix1.m32 * matrix2.m23) + (matrix1.m33 * matrix2.m33) + (matrix1.m34 * matrix2.m43));
	result.m34 = ((matrix1.m31 * matrix2.m14) + (matrix1.m32 * matrix2.m24) + (matrix1.m33 * matrix2.m34) + (matrix1.m34 * matrix2.m44));
	result.m41 = ((matrix1.m41 * matrix2.m11) + (matrix1.m42 * matrix2.m21) + (matrix1.m43 * matrix2.m31) + (matrix1.m44 * matrix2.m41));
	result.m42 = ((matrix1.m41 * matrix2.m12) + (matrix1.m42 * matrix2.m22) + (matrix1.m43 * matrix2.m32) + (matrix1.m44 * matrix2.m42));
	result.m43 = ((matrix1.m41 * matrix2.m13) + (matrix1.m42 * matrix2.m23) + (matrix1.m43 * matrix2.m33) + (matrix1.m44 * matrix2.m43));
	result.m44 = ((matrix1.m41 * matrix2.m14) + (matrix1.m42 * matrix2.m24) + (matrix1.m43 * matrix2.m34) + (matrix1.m44 * matrix2.m44));
	return result;
}

mtx4x4 mtx4x4_create_rotation_z(float radians) { return (mtx4x4){cosf(radians), sinf(radians), 0, 0, -sinf(radians), cosf(radians), 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; }

mtx4x4 mtx4x4_create_translation(float x, float y, float z) {
	return (mtx4x4){
		1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, x, y, z, 1,
	};
}
