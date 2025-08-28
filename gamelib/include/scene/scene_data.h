#pragma once

#include "entities/components/spritebook.h"
#include "entities/components/transform2d.h"
#include "entities/entity.h"
#include "gamelib_defines.h"
#include "resources/atlas.h"
#include <containers/darray.h>
#include <render_platform.h>
#include <types/rect.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
	u64 atlas_hash;
	darray_texture_ref texture_refs;
} TilemapLayer;
DARRAY_TYPE_NAMED(TilemapLayer, tilemap);

GAMEAPI void tilemap_deinit(TilemapLayer *tilemap, atlas_registry *reg);

typedef struct {
	entity_mgr mgr;
	darray_entity_t root_entities;
	transform2d_pool transform_pool;
	spritebook_pool spritebook_pool;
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
	atlas_registry atlas_reg;
	darray_tilemap tilemaps;
	darray_logic_layer logic_layers;
	darray_layer_index layers;
} Scene;

GAMEAPI bool scene_load(const char *full_path, Scene *out_scene);
GAMEAPI void scene_logic_update(Scene* scene, f32 delta_time, int index);

#ifdef __cplusplus
}
#endif
