#pragma once

#include "entities/components/transform2d.h"
#include "entities/entity.h"
#include "gamelib_defines.h"
#include <containers/darray.h>
#include <render_platform.h>
#include <types/rect.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	Image *img;
	darray_irect subtexture_rects;
} Atlas;

GAMEAPI void atlas_deinit(Atlas *atlas);

typedef struct {
	rect position;
	u32 subtexture_index;
} TextureRef;
DARRAY_TYPE_NAMED(TextureRef, texture_ref)

typedef struct {
	Atlas atlas;
	darray_texture_ref texture_refs;
} TilemapLayer;
DARRAY_TYPE_NAMED(TilemapLayer, tilemap);

GAMEAPI void tilemap_deinit(TilemapLayer *tilemap);

typedef struct {
	entity_mgr mgr;
	darray_entity_t root_entities;
	transform2d_pool transform_pool;
} LogicLayer;
DARRAY_TYPE_NAMED(LogicLayer, logic_layer);

GAMEAPI void logic_layer_deinit(LogicLayer *layer);

typedef enum {
	LAYERTYPE_LOGIC = 0,
	LAYERTYPE_TILEMAP,
} ELayerType;

typedef struct {
	u32 index;
	ELayerType layer_type;
} LayerIndex;
DARRAY_TYPE_NAMED(LayerIndex, layer_index);

typedef struct {
	darray_tilemap tilemaps;
	darray_logic_layer logic_layers;
	darray_layer_index layers;
} Scene;

GAMEAPI bool scene_load(const char *full_path, Scene *out_scene);

#ifdef __cplusplus
}
#endif
