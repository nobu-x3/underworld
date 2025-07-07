#pragma once

#include "gamelib_defines.h"
#include "physics/rect.h"
#include <containers/darray.h>
#include <render_platform.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	Image *img;
	darray_irect subtexture_rects;
} Atlas;

GAMEAPI void atlas_deinit(Atlas* atlas);

typedef struct {
	rect position;
	u32 subtexture_index;
} TextureRef;

DARRAY_TYPE_NAMED(TextureRef, texture_ref)

typedef struct {
	Atlas atlas;
	darray_texture_ref texture_refs;
} Layer;

DARRAY_TYPE_NAMED(Layer, layer);

typedef struct {
	darray_layer layers;
} Scene;

GAMEAPI bool scene_load(const char* full_path, Scene* out_scene);

#ifdef __cplusplus
}
#endif