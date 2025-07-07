#include "core.h"

#ifdef __cplusplus
extern "C" {
#endif

COREAPI bool fs_get_asset_path(const char *relative_path, char *full_path);
COREAPI char *fs_full_path(const char *file_name, char *resolved_name);
COREAPI int fs_make_dir(const char *pathname, int mode);
COREAPI char *fs_dir_name(char *path);
COREAPI int fs_rmrf(char *path);

#ifdef __cplusplus
}
#endif
