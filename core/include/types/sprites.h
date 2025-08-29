#pragma once

#include "core.h"
#include "types/mat3.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct SpriteInstance {
	mat3 transform;
	f32 tex_u, tex_v, tex_w, tex_h;
	f32 r, g, b, a;
} SpriteInstance;

#ifdef __cplusplus
}
#endif
