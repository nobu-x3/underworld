#pragma once

#include "core.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct mat4 {
    f32 m11, m21, m31, m41; // column 1
    f32 m12, m22, m32, m42; // column 2
    f32 m13, m23, m33, m43; // column 3
    f32 m14, m24, m34, m44; // column 4
} mat4;

COREAPI mat4 mat4_create_ortho_off_center(
    f32 left, f32 right, f32 bottom, f32 top, f32 z_near, f32 z_far);

COREAPI mat4 mat4_create_perspective_fov(
    f32 fov, f32 aspect_ratio, f32 near_distance, f32 far_distance);

COREAPI mat4 mat4_multiply(mat4 matrix1, mat4 matrix2);

COREAPI mat4 mat4_create_rotation_z(f32 radians);

COREAPI mat4 mat4_create_translation(f32 x, f32 y, f32 z);

#ifdef __cplusplus
}
#endif
