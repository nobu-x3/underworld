#include "memory/sfmemory.h"
#include "platform/filesystem.h"
#include "sfstrings.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include <mach-o/dyld.h>

bool fs_get_asset_path(const char *relative_path, char *full_path) {
	char exe_path[PATH_MAX] = "";
	uint32_t size = PATH_MAX;
	if (_NSGetExecutablePath(exe_path, &size) != 0)
		return false;
	char resolved[PATH_MAX];
	if (realpath(exe_path, resolved)) {
		u64 len = string_nlength(resolved, PATH_MAX);
		sfmemcpy(exe_path, resolved, len + 1);
	}
	char *last_sep = strrchr(exe_path, '/');
	if (!last_sep)
		return false;
	*last_sep = '\0';
	u64 exe_dir_len = string_length(exe_path);
	u64 assets_len = string_length("/assets/");
	u64 rel_path_len = string_length(relative_path);
	if (exe_dir_len + assets_len + rel_path_len >= PATH_MAX)
		return false;
	sfmemcpy(full_path, exe_path, exe_dir_len);
	sfmemcpy(full_path + exe_dir_len, "/assets/", assets_len);
	sfmemcpy(full_path + exe_dir_len + assets_len, relative_path, rel_path_len + 1);
	return true;
}