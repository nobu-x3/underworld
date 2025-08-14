#include "scene/scene_data.h"
#include "containers/darray.h"
#include "entities/components/transform2d.h"
#include "entities/entity.h"
#include "memory/sfmemory.h"
#include "resources.h"
#include "sfstrings.h"
#include <endian.h>
#include <limits.h>
#include <logger.h>
#include <memory/dynamic_allocator.h>
#include <platform/filesystem.h>
#include <stdio.h>

#define LVLE_MAGIC 0x4C564C45 // u32
#define CURRENT_FILE_VERSION 1
#define ATLAS_MAGIC 0x41544C53; // "ATLS"
#define ATLAS_VERSION 1;

#pragma pack(push, 1)
typedef struct {
	u32 magic;
	u16 version;
	u16 texture_count;
	u32 rect_count;
	u32 png_size;
} AtlasFileHeader;
#pragma pack(pop)

bool atlas_load(const char *path, Atlas *out_atlas) {
	FILE *file = fopen(path, "rb");
	if (!file) {
		SFERROR("Failed to open atlas file with given path: %s", path);
		return false;
	}
	defer { fclose(file); };
	AtlasFileHeader atlas_header;
	if (fread(&atlas_header, sizeof(AtlasFileHeader), 1, file) != 1) {
		SFERROR("Failed to read the atlas header.");
		return false;
	}
	atlas_header.magic = le32toh(atlas_header.magic);
	atlas_header.version = le16toh(atlas_header.version);
	atlas_header.texture_count = le16toh(atlas_header.texture_count);
	atlas_header.rect_count = le32toh(atlas_header.rect_count);
	atlas_header.png_size = le32toh(atlas_header.png_size);
	for (u32 i = 0; i < atlas_header.texture_count; ++i) {
		u16 len;
		if (fread(&len, sizeof(u16), 1, file) != 1) {
			SFERROR("Failed to read texture length.");
			return false;
		}
		len = le16toh(len);
		// NOTE: I actually don't need add nullchar here because I don't use the relative path at all. I just do it for symmetry with other string reads.
		char *texture_relative_path = alloca(sizeof(char) * (len + 1));
		if (fread(texture_relative_path, sizeof(char), len, file) != len) {
			SFERROR("Count not read atlas path at index %d.", i);
			return false;
		}
		texture_relative_path[len + 1] = '\0';
	}
	darray_irect rects = darray_irect_reserve(atlas_header.rect_count);
	for (u32 i = 0; i < atlas_header.rect_count; ++i) {
		// u32 x, y, width, height;
		// if (fread(&x, sizeof(u32), 1, file) != 1) {
		// 	SFERROR("Failed to read x of rect number %d.", i);
		// 	darray_irect_destroy(&rects);
		// 	return NULL;
		// }
		// x = le32toh(x);
		// if (fread(&y, sizeof(u32), 1, file) != 1) {
		// 	SFERROR("Failed to read y of rect number %d.", i);
		// 	darray_irect_destroy(&rects);
		// 	return NULL;
		// }
		// y = le32toh(y);
		// if (fread(&width, sizeof(u32), 1, file) != 1) {
		// 	SFERROR("Failed to read width of rect number %d.", i);
		// 	darray_irect_destroy(&rects);
		// 	return NULL;
		// }
		// width = le32toh(width);
		// if (fread(&height, sizeof(u32), 1, file) != 1) {
		// 	SFERROR("Failed to read height of rect number %d.", i);
		// 	darray_irect_destroy(&rects);
		// 	return NULL;
		// }
		// height = le32toh(height);
		irect rect;
		if (fread(&rect, sizeof(irect), 1, file) != 1) {
			SFERROR("Failed to read rect data at index %d", i);
			darray_irect_destroy(&rects);
			return false;
		}
		rect.x = le32toh(rect.x);
		rect.y = le32toh(rect.y);
		rect.width = le32toh(rect.width);
		rect.height = le32toh(rect.height);
		darray_irect_push(&rects, rect);
	}
	Image *atlas_img = NULL;
	if (atlas_header.png_size > 0) {
		char *img_buffer = alloca(sizeof(char) * atlas_header.png_size);
		if (fread(img_buffer, sizeof(char), atlas_header.png_size, file) != atlas_header.png_size) {
			SFERROR("Failed to read image data of atlas at path %s", path);
			darray_irect_destroy(&rects);
			return false;
		}
		atlas_img = renderapi_load_image_from_buffer(img_buffer, atlas_header.png_size, 4);
		if (!atlas_img) {
			darray_irect_destroy(&rects);
			return false;
		}
	}
	out_atlas->img = atlas_img;
	out_atlas->subtexture_rects = rects;
	return true;
}

void atlas_deinit(Atlas *atlas) {
	if (!atlas)
		return;
	if (atlas->img) {
		renderapi_free_image(atlas->img);
		atlas->img = NULL;
	}
	darray_irect_destroy(&atlas->subtexture_rects);
}

#pragma pack(push, 1)
typedef struct {
	u32 magic;
	u16 version;
	u32 layers_size;
} SceneHeader;
#pragma pack(pop)

static double le64toh_double(double value) {
	union {
		double d;
		uint64_t u;
	} converter;
	converter.d = value;
	converter.u = le64toh(converter.u);
	return converter.d;
}

static bool parse_tilemap_layer(FILE *file, int index, darray_tilemap *tilemaps) {
	u16 len;
	if (fread(&len, sizeof(u16), 1, file) != 1) {
		SFERROR("Could not read length of string at index %d.", index);
		return false;
	}
	len = le16toh(len);
	char *atlas_relative_path = alloca(sizeof(char) * (len + 1));
	if (fread(atlas_relative_path, sizeof(char), len, file) != len) {
		SFERROR("Count not read atlas path at index %d.", index);
		return false;
	}
	atlas_relative_path[len] = '\0';
	char atlas_full_path[PATH_MAX] = "";
	fs_get_asset_path(atlas_relative_path, atlas_full_path);
	u64 atlas_full_path_len = string_nlength(atlas_full_path, PATH_MAX);
	if (!atlas_full_path_len) {
		SFERROR("Atlas with path %s (index %d) does not exist.", atlas_full_path, index);
		return false;
	}
	Atlas atlas;
	if (!atlas_load(atlas_full_path, &atlas)) {
		SFERROR("Scene will not be loaded because one of the layers (at index %d) failed to load.", index);
		return false;
	}
	u32 ref_count;
	if (fread(&ref_count, sizeof(u32), 1, file) != 1) {
		SFERROR("Count not read texture reference count of layer at index %d.", index);
		atlas_deinit(&atlas);
		return false;
	}
	ref_count = le32toh(ref_count);
	darray_texture_ref texture_refs = darray_texture_ref_reserve(ref_count);
	for (u32 j = 0; j < ref_count; ++j) {
		u16 size;
		if (fread(&size, sizeof(u16), 1, file) != 1) {
			SFERROR("Count not read texture reference's path size count at path %d of layer at index %d.", j, index);
			atlas_deinit(&atlas);
			darray_texture_ref_destroy(&texture_refs);
			return false;
		}
		size = le16toh(size);
		char *atlas_path = alloca(sizeof(char) * (size + 1));
		if (fread(atlas_path, sizeof(char), size, file) != size) {
			SFERROR("Count not read texture reference's path at index %d of layer at index %d.", j, index);
			atlas_deinit(&atlas);
			darray_texture_ref_destroy(&texture_refs);
			return false;
		}
		atlas_full_path[size] = '\0';
		u32 texture_index;
		if (fread(&texture_index, sizeof(u32), 1, file) != 1) {
			SFERROR("Count not read texture reference's texture index at index %d of layer at index %d.", j, index);
			atlas_deinit(&atlas);
			darray_texture_ref_destroy(&texture_refs);
			return false;
		}
		texture_index = le32toh(texture_index);
		f64 x, y, w, h;
		if (fread(&x, sizeof(f64), 1, file) != 1) {
			SFERROR("Count not read texture reference rect's x component at index %d of layer at index %d.", j, index);
			atlas_deinit(&atlas);
			darray_texture_ref_destroy(&texture_refs);
			return false;
		}
		if (fread(&y, sizeof(f64), 1, file) != 1) {
			SFERROR("Count not read texture reference rect's y component at index %d of layer at index %d.", j, index);
			atlas_deinit(&atlas);
			darray_texture_ref_destroy(&texture_refs);
			return false;
		}
		if (fread(&w, sizeof(f64), 1, file) != 1) {
			SFERROR("Count not read texture reference rect's width at index %d of layer at index %d.", j, index);
			atlas_deinit(&atlas);
			darray_texture_ref_destroy(&texture_refs);
			return false;
		}
		if (fread(&h, sizeof(f64), 1, file) != 1) {
			SFERROR("Count not read texture reference rect's height component at index %d of layer at index %d.", j, index);
			atlas_deinit(&atlas);
			darray_texture_ref_destroy(&texture_refs);
			return false;
		}
		x = le64toh_double(x);
		y = le64toh_double(y);
		w = le64toh_double(w);
		h = le64toh_double(h);
		rect ref_rect = {x, y, w, h};
		TextureRef ref = {ref_rect, texture_index};
		darray_texture_ref_push(&texture_refs, ref);
	}
	TilemapLayer layer = {atlas, texture_refs};
	darray_tilemap_push(tilemaps, layer);
	return true;
}

void *entity_alloc_fn(u64 size) { return sfalloc(MEMORY_TAG_ENTITY, size); }

void entity_free_fn(void *mem, u64 size) { sffree(mem, MEMORY_TAG_ENTITY, size); }

void logic_layer_deinit(LogicLayer *layer) {
	if (!layer)
		return;
	entity_mgr_shutdown(&layer->mgr, entity_free_fn);
	transform2d_shutdown(&layer->transform_pool, entity_free_fn);
	darray_entity_t_destroy(&layer->root_entities);
}

void tilemap_deinit(TilemapLayer *tilemap) {
	if (!tilemap)
		return;
	atlas_deinit(&tilemap->atlas);
	darray_texture_ref_destroy(&tilemap->texture_refs);
}

typedef struct {
	transform2d_pool transform_pool;
} SceneComponentPools;

static result_entity parse_entity(FILE *file, entity_mgr *mgr, SceneComponentPools *pools, void *(*alloc_fn)(u64), void (*free_fn)(void *, u64), entity_t parent_entity) {
	assert(file && mgr && pools);
	u128 uuid;
	if (fread(&uuid, sizeof(u128), 1, file) != 1) {
		SFERROR("Failed to read uuid of entity with parent entity index %d.", parent_entity);
		return result_entity_err("Failed to read uuid of entity with parent entity");
	}
	entity_t this_entity = entity_create(mgr);
	int type;
	if (fread(&type, sizeof(type), 1, file) != 1) {
		SFERROR("Failed to read name component's type of entity with uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read name component's type of entity - broken format.");
	}
	u64 name_len;
	if (fread(&name_len, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity name component's length, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity name component's length - broken format.");
	}
	name_len = le64toh(name_len);
	char name[256] = "";
	if (fread(name, sizeof(u8), name_len, file) != name_len) {
		SFERROR("Failed to read entity's name, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's name - broken format.");
	}
	if (fread(&type, sizeof(type), 1, file) != 1) {
		SFERROR("Failed to read transform component's type of entity with uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read name component's type of entity - broken format.");
	}
	u64 x = 0, y = 0;
	if (fread(&x, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's x position, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's position - broken format.");
	}
	if (fread(&y, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's y position, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's position - broken format.");
	}
	x = le64toh(x);
	y = le64toh(y);
	vec2 position = {0};
	sfmemcpy(&position.x, &x, sizeof(f64));
	sfmemcpy(&position.y, &y, sizeof(f64));
	if (fread(&x, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's x scale, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's scale - broken format.");
	}
	if (fread(&y, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's y scale, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's scale - broken format.");
	}
	x = le64toh(x);
	y = le64toh(y);
	vec2 scale = {0};
	sfmemcpy(&scale.x, &x, sizeof(f64));
	sfmemcpy(&scale.y, &y, sizeof(f64));
	if (fread(&x, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's rotation, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's rotation - broken format.");
	}
	x = le64toh(x);
	f64 rotation;
	sfmemcpy(&rotation, &x, sizeof(f64));
	transform2d_t transform = {position, scale, rotation};
	transform2d_add(&pools->transform_pool, this_entity, transform, alloc_fn, free_fn);
	result res = transform2d_set_parent(mgr, &pools->transform_pool, this_entity, parent_entity);
	if (!res.ok) {
		return result_entity_err(res.error);
	}
	u64 components_size = 0;
	if (fread(&components_size, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's component count, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's component count - broken format.");
	}
	components_size = le64toh(components_size);
	for (u64 i = 0; i < components_size; ++i) {
		// parse other component types
	}
	u64 children_count = 0;
	if (fread(&children_count, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read entity's children count, uuid %d - broken format.", uuid);
		return result_entity_err("Failed to read entity's children count - broken format.");
	}
	children_count = le64toh(children_count);
	for (u64 i = 0; i < children_count; ++i) {
		result_entity child = parse_entity(file, mgr, pools, alloc_fn, free_fn, this_entity);
		if (!child.ok) {
			return result_entity_err(child.error);
		}
	}
	return result_entity_ok(this_entity);
}

static bool parse_logic_layer(FILE *file, u32 index, darray_logic_layer *logic_layers) {
	assert(file && logic_layers);
	u64 total_entity_count;
	if (fread(&total_entity_count, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read number of entities.");
		return false;
	}
	total_entity_count = le64toh(total_entity_count);
	u64 top_level_entities_size;
	if (fread(&top_level_entities_size, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read number of entities.");
		return false;
	}
	top_level_entities_size = le64toh(top_level_entities_size);
	LogicLayer logic_layer = {0};
	entity_mgr mgr = {0};
	entity_t root = entity_null();
	entity_mgr_init(&mgr, total_entity_count, entity_alloc_fn, entity_free_fn);
	SceneComponentPools pools = {0};
	transform2d_init(&pools.transform_pool, total_entity_count, total_entity_count, entity_alloc_fn);
	logic_layer.root_entities = darray_entity_t_reserve(top_level_entities_size);
	for (u64 i = 0; i < top_level_entities_size; ++i) {
		result_entity parsed_entity_result = parse_entity(file, &mgr, &pools, entity_alloc_fn, entity_free_fn, root);
		if (!parsed_entity_result.ok) {
			SFERROR(parsed_entity_result.error);
			return false;
		}
		darray_entity_t_push(&logic_layer.root_entities, parsed_entity_result.value);
	}
	logic_layer.mgr = mgr;
	logic_layer.transform_pool = pools.transform_pool;
	darray_logic_layer_push(logic_layers, logic_layer);
	return true;
}

bool scene_load(const char *path, Scene *out_scene) {
	FILE *file = fopen(path, "rb");
	if (!file) {
		SFERROR("Failed to open scene file with given path: %s", path);
		return false;
	}
	defer { fclose(file); };
	SceneHeader scene_header;
	if (fread(&scene_header, sizeof(SceneHeader), 1, file) != 1) {
		SFERROR("Failed to read the scene header.");
		return false;
	}
	scene_header.magic = le32toh(scene_header.magic);
	scene_header.version = le16toh(scene_header.version);
	scene_header.layers_size = le32toh(scene_header.layers_size);
	if (scene_header.magic != LVLE_MAGIC) {
		SFERROR("Broken scene format.");
		return false;
	}
	if (scene_header.version != CURRENT_FILE_VERSION) {
		SFERROR("Incompatible file version.");
		return false;
	}
	if (scene_header.layers_size) {
		darray_tilemap graphic_layers = darray_tilemap_create();
		darray_logic_layer logic_layers = darray_logic_layer_create();
		darray_layer_index layer_indices = darray_layer_index_reserve(scene_header.layers_size);
		for (int i = 0; i < scene_header.layers_size; ++i) {
			u32 type;
			if (fread(&type, sizeof(u32), 1, file) != 1) {
				SFERROR("Could not read layer type %d.", i);
				for (u32 i = 0; i < logic_layers.base.length; ++i) {
					logic_layer_deinit(&logic_layers.data[i]);
				}
				darray_logic_layer_destroy(&logic_layers);
				for (u32 i = 0; i < graphic_layers.base.length; ++i) {
					tilemap_deinit(&graphic_layers.data[i]);
				}
				darray_layer_index_destroy(&layer_indices);
				darray_tilemap_destroy(&graphic_layers);
				return false;
			}
			ELayerType layer_type = (ELayerType)type;
			switch (layer_type) {
			case LAYERTYPE_LOGIC:
				if (!parse_logic_layer(file, i, &logic_layers)) {
					for (u32 i = 0; i < logic_layers.base.length; ++i) {
						logic_layer_deinit(&logic_layers.data[i]);
					}
					darray_logic_layer_destroy(&logic_layers);
					for (u32 i = 0; i < graphic_layers.base.length; ++i) {
						tilemap_deinit(&graphic_layers.data[i]);
					}
					darray_layer_index_destroy(&layer_indices);
					darray_tilemap_destroy(&graphic_layers);
					return false;
				}
				break;
			case LAYERTYPE_TILEMAP:
				if (!parse_tilemap_layer(file, i, &graphic_layers)) {
					for (u32 i = 0; i < logic_layers.base.length; ++i) {
						logic_layer_deinit(&logic_layers.data[i]);
					}
					darray_logic_layer_destroy(&logic_layers);
					for (u32 i = 0; i < graphic_layers.base.length; ++i) {
						tilemap_deinit(&graphic_layers.data[i]);
					}
					darray_layer_index_destroy(&layer_indices);
					darray_tilemap_destroy(&graphic_layers);
					return false;
				}
				break;
			}
			darray_layer_index_push(&layer_indices, (LayerIndex){i, layer_type});
		}
		out_scene->tilemaps = graphic_layers;
		out_scene->layers = layer_indices;
		out_scene->logic_layers = logic_layers;
	}
	return true;
}
