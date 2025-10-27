#include "memory/sfmemory.h"
#include "platform/filesystem.h"
#include "sfstrings.h"
#include <limits.h>
#include <linux/limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

bool fs_get_asset_path(const char *relative_path, char *full_path) {
	char exe_path[PATH_MAX] = "";
	DWORD len = GetModuleFileNameA(NULL, exe_path, PATH_MAX);
	if (len == 0 || len >= PATH_MAX)
		return false;
	exe_path[len] = '\0';
	char *last_sep = NULL;
	char *last_backslash = strrchr(exe_path, '\\');
	char *last_slash = strrchr(exe_path, '/');
	if (last_backslash && last_slash) {
		last_sep = (last_backslash > last_slash) ? last_backslash : last_slash;
	} else {
		last_sep = last_backslash ? last_backslash : last_slash;
	}
	if (!last_sep)
		return false;
	*last_sep = '\0';
	u64 exe_dir_len = string_length(exe_path);
	u64 assets_len = string_length("\\assets\\");
	u64 rel_path_len = string_length(relative_path);
	if (exe_dir_len + assets_len + rel_path_len >= PATH_MAX)
		return false;
	sfmemcpy(full_path, exe_path, exe_dir_len);
	sfmemcpy(full_path + exe_dir_len, "\\assets\\", assets_len);
	sfmemcpy(full_path + exe_dir_len + assets_len, relative_path, rel_path_len + 1);
	return true;
}