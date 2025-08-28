#pragma once

#include "core.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct mat4
{
	f32 m11, m12, m13, m14;
	f32 m21, m22, m23, m24;
	f32 m31, m32, m33, m34;
	f32 m41, m42, m43, m44;
} mat4;

COREAPI mat4 mat4_create_ortho_off_center(f32 left, f32 right, f32 bottom, f32 top, f32 z_near, f32 z_far);
COREAPI mat4 mat4_create_perspective_fov(f32 fov, f32 aspect_ratio, f32 near_distance, f32 far_distance);
COREAPI mat4 mat4_multiply(mat4 matrix1, mat4 matrix2);
COREAPI mat4 mat4_create_rotation_z(f32 radians);
COREAPI mat4 mat4_create_translation(f32 x, f32 y, f32 z);

#ifdef __cplusplus
}
#endif
