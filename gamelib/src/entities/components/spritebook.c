#include "entities/components/spritebook.h"
#include "resources/atlas.h"
#include <containers/hashmap.h>
#include <endian.h>
#include <limits.h>
#include <logger.h>
#include <platform/filesystem.h>
#include <stdlib.h>

result_spritebook_t spritebook_parse(FILE *file, u128 uuid, atlas_registry *reg) {
	assert(file && reg);
	u64 path_len;
	if (fread(&path_len, sizeof(u64), 1, file) != 1) {
		SFERROR("Failed to read spritebook path's length, while parsing spritebook component of entity with uuid %d - broken format.", uuid);
		return result_spritebook_t_err("Failed to read spritebook path's length - broken format.");
	}
	path_len = le64toh(path_len);
	char *path = alloca(sizeof(char) * (path_len + 1));
	sfmemset(path, 0, sizeof(char) * (path_len + 1));
	if (fread(path, sizeof(char), path_len, file) != path_len) {
		SFERROR("Failed to read spritebook's path, while parsing spritebook component of entity with uuid %d - broken format.", uuid);
		return result_spritebook_t_err("Failed to read spritebook's path - broken format.");
	}
	u32 rate;
	if (fread(&rate, sizeof(u32), 1, file) != 1) {
		SFERROR("Failed to read spritebook's rate, while parsing spritebook component of entity with uuid %d - broken format.", uuid);
		return result_spritebook_t_err("Failed to read spritebook rate - broken format.");
	}
	rate = le32toh(rate);
	char atlas_full_path[PATH_MAX] = "";
	fs_get_asset_path(path, atlas_full_path);
	u64 atlas_full_path_hash = hashmap_default_hash_str(atlas_full_path);
	if (!hashmap_atlas_contains(&reg->map, &atlas_full_path_hash)) {
		result_atlas atlas_result = atlas_load(atlas_full_path);
		if (!atlas_result.ok) {
			return result_spritebook_t_err(atlas_result.error);
		}
		atlas_t atlas = atlas_result.value;
		hashmap_atlas_insert(&reg->map, atlas_full_path_hash, atlas);
	}
	atlas_t *atlas = hashmap_atlas_get(&reg->map, &atlas_full_path_hash);
	SFINFO("path: %s, rate %d", path, rate);
	return result_spritebook_t_err("not implemented yet.");
}
