#pragma once
#include "gamelib_defines.h"
#include "types/result.h"
#include <render_platform.h>
#include <types/rect.h>

typedef struct {
	Image *img;
	darray_irect subtexture_rects;
} atlas_t;
RESULT_TYPE(result_atlas, atlas_t, char *, NULL, string_free);

GAMEAPI void atlas_deinit(atlas_t *atlas);
GAMEAPI result_atlas atlas_load(const char *path);

typedef struct {
	rect position;
	u32 subtexture_index;
} texture_ref_t;
DARRAY_TYPE_NAMED(texture_ref_t, texture_ref)
