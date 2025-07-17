#pragma once

#include "core.h"

typedef struct mtx4x4
{
	float m11, m12, m13, m14;
	float m21, m22, m23, m24;
	float m31, m32, m33, m34;
	float m41, m42, m43, m44;
} mtx4x4;

COREAPI mtx4x4 mtx4x4_create_ortho_off_center(float left, float right, float bottom, float top, float z_near, float z_far);
COREAPI mtx4x4 mtx4x4_create_perspective_fov(float fov, float aspect_ratio, float near_distance, float far_distance);
COREAPI mtx4x4 mtx4x4_multiply(mtx4x4 matrix1, mtx4x4 matrix2);
COREAPI mtx4x4 mtx4x4_create_rotation_z(float radians);
COREAPI mtx4x4 mtx4x4_create_translation(float x, float y, float z);