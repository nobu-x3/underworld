#include "memory/sfmemory.h"
#include "platform/platform.h"
#include "sfstrings.h"
#include "threads/mutex.h"
#include <errno.h>
#include <limits.h>
#include <linux/limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void *platform_allocate(u64 size, bool aligned) { return malloc(size); }
void platform_free(void *block, bool aligned) { free(block); }
void *platform_zero_memory(void *block, u64 size) { return memset(block, 0, size); }
void *platform_copy_memory(void *dest, const void *source, u64 size) { return memcpy(dest, source, size); }
void *platform_set_memory(void *dest, i32 value, u64 size) { return memset(dest, value, size); }

typedef struct platform_state {
} platform_state;

void platform_console_write(struct platform_state *platform, log_level level, const char *message) {
	bool is_error = (level == LOG_LEVEL_ERROR || level == LOG_LEVEL_FATAL);
	FILE *console_handle = is_error ? stderr : stdout;
	// FATAL,ERROR,WARN,INFO,DEBUG,TRACE
	const char *colour_strings[] = {"0;41", "1;31", "1;33", "1;32", "1;34", "1;30"};
	fprintf(console_handle, "\033[%sm%s\033[0m", colour_strings[level], message);
}

bool mutex_create(sfmutex *out_mutex) {
	if (!out_mutex) {
		return false;
	}

	// Initialize
	pthread_mutexattr_t mutex_attr;
	pthread_mutexattr_init(&mutex_attr);
	pthread_mutexattr_settype(&mutex_attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_t mutex;
	i32 result = pthread_mutex_init(&mutex, &mutex_attr);
	if (result != 0) {
		SFERROR("Mutex creation failure!");
		return false;
	}

	// Save off the mutex handle.
	out_mutex->internal_data = platform_allocate(sizeof(pthread_mutex_t), false);
	*(pthread_mutex_t *)out_mutex->internal_data = mutex;

	return true;
}

void mutex_destroy(sfmutex *mutex) {
	if (mutex) {
		i32 result = pthread_mutex_destroy((pthread_mutex_t *)mutex->internal_data);
		switch (result) {
		case 0:
			SFTRACE("Mutex destroyed.");
			break;
		case EBUSY:
			SFERROR("Unable to destroy mutex: mutex is locked or referenced.");
			break;
		case EINVAL:
			SFERROR("Unable to destroy mutex: the value specified by mutex is invalid.");
			break;
		default:
			SFERROR("An handled error has occurred while destroy a mutex: errno=%i", result);
			break;
		}
		platform_free(mutex->internal_data, false);
		mutex->internal_data = 0;
	}
}

bool mutex_lock(sfmutex *mutex) {
	if (!mutex) {
		return false;
	}
	// Lock
	i32 result = pthread_mutex_lock((pthread_mutex_t *)mutex->internal_data);
	switch (result) {
	case 0:
		// Success, everything else is a failure.
		// KTRACE("Obtained mutex lock.");
		return true;
	case EOWNERDEAD:
		SFERROR("Owning thread terminated while mutex still active.");
		return false;
	case EAGAIN:
		SFERROR("Unable to obtain mutex lock: the maximum number of recursive mutex locks has been reached.");
		return false;
	case EBUSY:
		SFERROR("Unable to obtain mutex lock: a mutex lock already exists.");
		return false;
	case EDEADLK:
		SFERROR("Unable to obtain mutex lock: a mutex deadlock was detected.");
		return false;
	default:
		SFERROR("An handled error has occurred while obtaining a mutex lock: errno=%i", result);
		return false;
	}
}

bool mutex_unlock(sfmutex *mutex) {
	if (!mutex) {
		return false;
	}
	if (mutex->internal_data) {
		i32 result = pthread_mutex_unlock((pthread_mutex_t *)mutex->internal_data);
		switch (result) {
		case 0:
			// KTRACE("Freed mutex lock.");
			return true;
		case EOWNERDEAD:
			SFERROR("Unable to unlock mutex: owning thread terminated while mutex still active.");
			return false;
		case EPERM:
			SFERROR("Unable to unlock mutex: mutex not owned by current thread.");
			return false;
		default:
			SFERROR("An handled error has occurred while unlocking a mutex lock: errno=%i", result);
			return false;
		}
	}

	return false;
}

#include "platform/filesystem.h"

#include <libgen.h>
#include <sys/stat.h>
#include <sys/types.h>
#define __USE_XOPEN_EXTENDED
#include <ftw.h>

static bool get_executable_path(char *out_path) {
	ssize_t len = readlink("/proc/self/exe", out_path, PATH_MAX - 1);
	if (len == -1) {
		return false;
	}
	out_path[len] = '\0';
	return true;
}

bool fs_get_asset_path(const char *relative_path, char *full_path) {
	char exe_path[PATH_MAX] = "";
	if (!get_executable_path(exe_path))
		return false;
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
	sfmemcpy(full_path + exe_dir_len + assets_len, relative_path, rel_path_len + 1); // +1 for null terminator
	return true;
}

char *fs_full_path(const char *file_name, char *resolved_name) { return realpath(file_name, resolved_name); }

int fs_make_dir(const char *pathname, int mode) { return mkdir(pathname, (mode_t)mode); }

char *fs_dir_name(char *pathname) { return dirname(pathname); }

int unlink_cb(const char *fpath, const struct stat *sb, int typeflag, struct FTW *ftwbuf) {
	int rv = remove(fpath);

	if (rv)
		perror(fpath);

	return rv;
}

int fs_rmrf(char *path) { return nftw(path, unlink_cb, 64, FTW_DEPTH | FTW_PHYS); }
