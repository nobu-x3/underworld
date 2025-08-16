#include "resources/atlas.h"
#include <logger.h>
#include <resources.h>
#include <stdio.h>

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

result_atlas atlas_load(const char *path) {
	FILE *file = fopen(path, "rb");
	if (!file) {
		SFERROR("Failed to open atlas file with given path: %s", path);
		return result_atlas_err("Failed to open atlas file with given path.");
	}
	defer { fclose(file); };
	AtlasFileHeader atlas_header;
	if (fread(&atlas_header, sizeof(AtlasFileHeader), 1, file) != 1) {
		SFERROR("Failed to read the atlas header.");
		return result_atlas_err("Failed to read the atlas header.");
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
			return result_atlas_err("Failed to read texture length.");
		}
		len = le16toh(len);
		// NOTE: I actually don't need add nullchar here because I don't use the relative path at all. I just do it for symmetry with other string reads.
		char *texture_relative_path = alloca(sizeof(char) * (len + 1));
		if (fread(texture_relative_path, sizeof(char), len, file) != len) {
			SFERROR("Count not read atlas path at index %d.", i);
			return result_atlas_err("Count not read atlas path.");
		}
		texture_relative_path[len + 1] = '\0';
	}
	darray_irect rects = darray_irect_reserve(atlas_header.rect_count);
	for (u32 i = 0; i < atlas_header.rect_count; ++i) {
		irect rect;
		if (fread(&rect, sizeof(irect), 1, file) != 1) {
			SFERROR("Failed to read rect data at index %d.", i);
			darray_irect_destroy(&rects);
			return result_atlas_err("Failed to read rect data.");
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
			return result_atlas_err("Failed to read image data of atlas.");
		}
		atlas_img = renderapi_load_image_from_buffer(img_buffer, atlas_header.png_size, 4);
		if (!atlas_img) {
			darray_irect_destroy(&rects);
			return result_atlas_err("renderapi_load_image_from_buffer failed.");
		}
	}
	atlas_t atlas = {atlas_img, rects};
	return result_atlas_ok(atlas);
}

void atlas_deinit(atlas_t *atlas) {
	if (!atlas)
		return;
	if (atlas->img) {
		renderapi_free_image(atlas->img);
		atlas->img = NULL;
	}
	darray_irect_destroy(&atlas->subtexture_rects);
}
