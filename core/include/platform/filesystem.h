#include "core.h"

COREAPI char *fs_full_path(const char *file_name, char *resolved_name);
COREAPI int fs_make_dir(const char *pathname, int mode);
COREAPI char *fs_dir_name(char *path);
COREAPI int fs_rmrf(char *path);
