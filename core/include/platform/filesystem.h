#include "core.h"

namespace core::fs {
    COREAPI char* full_path(const char* file_name, char* resolved_name);
    COREAPI int make_dir(const char* pathname, int mode);
    COREAPI char* dir_name(char* path);
    COREAPI int rmrf(char *path);
}