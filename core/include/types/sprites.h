#pragma once

#include "core.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct SpriteInstance {
	f32 x, y, z;
	f32 rotation;
	f32 w, h, padding_a, padding_b;
	f32 tex_u, tex_v, tex_w, tex_h;
	f32 r, g, b, a;
} SpriteInstance;

#ifdef __cplusplus
}
#endif
