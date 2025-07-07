#include "scene/scene_data.h"
#include "containers/darray.h"
#include "physics/rect.h"
#include "resources.h"
#include "sfstrings.h"
#include <endian.h>
#include <limits.h>
#include <logger.h>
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
		darray_layer layers = darray_layer_reserve(scene_header.layers_size);
		for (int i = 0; i < scene_header.layers_size; ++i) {
			u16 len;
			if (fread(&len, sizeof(u16), 1, file) != 1) {
				SFERROR("Could not read length of string at index %d.", i);
				darray_layer_destroy(&layers);
				return false;
			}
			len = le16toh(len);
			char *atlas_relative_path = alloca(sizeof(char) * (len + 1));
			if (fread(atlas_relative_path, sizeof(char), len, file) != len) {
				SFERROR("Count not read atlas path at index %d.", i);
				darray_layer_destroy(&layers);
				return false;
			}
			atlas_relative_path[len] = '\0';
			char atlas_full_path[PATH_MAX] = "";
			fs_get_asset_path(atlas_relative_path, atlas_full_path);
			u64 atlas_full_path_len = string_nlength(atlas_full_path, PATH_MAX);
			if (!atlas_full_path_len) {
				SFERROR("Atlas with path %s (index %d) does not exist.", atlas_full_path, i);
				darray_layer_destroy(&layers);
				return false;
			}
			Atlas atlas;
			if (!atlas_load(atlas_full_path, &atlas)) {
				SFERROR("Scene will not be loaded because one of the layers (at index %d) failed to load.", i);
				darray_layer_destroy(&layers);
				return false;
			}
			u32 ref_count;
			if (fread(&ref_count, sizeof(u32), 1, file) != 1) {
				SFERROR("Count not read texture reference count of layer at index %d.", i);
				darray_layer_destroy(&layers);
				atlas_deinit(&atlas);
				return false;
			}
			ref_count = le32toh(ref_count);
			darray_texture_ref texture_refs = darray_texture_ref_reserve(ref_count);
			for (u32 j = 0; j < ref_count; ++j) {
				u16 size;
				if (fread(&size, sizeof(u16), 1, file) != 1) {
					SFERROR("Count not read texture reference's path size count at path %d of layer at index %d.", j, i);
					darray_layer_destroy(&layers);
					atlas_deinit(&atlas);
					darray_texture_ref_destroy(&texture_refs);
					return false;
				}
				size = le16toh(size);
				char *atlas_path = alloca(sizeof(char) * (size + 1));
				if (fread(atlas_path, sizeof(char), size, file) != size) {
					SFERROR("Count not read texture reference's path at index %d of layer at index %d.", j, i);
					darray_layer_destroy(&layers);
					atlas_deinit(&atlas);
					darray_texture_ref_destroy(&texture_refs);
					return false;
				}
				atlas_full_path[size] = '\0';
				u32 texture_index;
				if (fread(&texture_index, sizeof(u32), 1, file) != 1) {
					SFERROR("Count not read texture reference's texture index at index %d of layer at index %d.", j, i);
					darray_layer_destroy(&layers);
					atlas_deinit(&atlas);
					darray_texture_ref_destroy(&texture_refs);
					return false;
				}
				texture_index = le32toh(texture_index);
				f64 x, y, w, h;
				if (fread(&x, sizeof(f64), 1, file) != 1) {
					SFERROR("Count not read texture reference rect's x component at index %d of layer at index %d.", j, i);
					darray_layer_destroy(&layers);
					atlas_deinit(&atlas);
					darray_texture_ref_destroy(&texture_refs);
					return false;
				}
				if (fread(&y, sizeof(f64), 1, file) != 1) {
					SFERROR("Count not read texture reference rect's y component at index %d of layer at index %d.", j, i);
					darray_layer_destroy(&layers);
					atlas_deinit(&atlas);
					darray_texture_ref_destroy(&texture_refs);
					return false;
				}
				if (fread(&w, sizeof(f64), 1, file) != 1) {
					SFERROR("Count not read texture reference rect's width at index %d of layer at index %d.", j, i);
					darray_layer_destroy(&layers);
					atlas_deinit(&atlas);
					darray_texture_ref_destroy(&texture_refs);
					return false;
				}
				if (fread(&h, sizeof(f64), 1, file) != 1) {
					SFERROR("Count not read texture reference rect's height component at index %d of layer at index %d.", j, i);
					darray_layer_destroy(&layers);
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
			Layer layer = {atlas, texture_refs};
			darray_layer_push(&layers, layer);
		}
		out_scene->layers = layers;
	}
	return true;
}