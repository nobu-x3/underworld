#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "core.h"

typedef struct sfmutex {
	void *internal_data;
} sfmutex;

/**
 * Creates a mutex.
 * @param out_mutex A pointer to hold the created mutex.
 * @returns True if created successfully; otherwise false.
 */
COREAPI bool mutex_create(sfmutex *out_mutex);

/**
 * @brief Destroys the provided mutex.
 *
 * @param mutex A pointer to the mutex to be destroyed.
 */
COREAPI void mutex_destroy(sfmutex *mutex);

/**
 * Creates a mutex lock.
 * @param mutex A pointer to the mutex.
 * @returns True if locked successfully; otherwise false.
 */
COREAPI bool mutex_lock(sfmutex *mutex);

/**
 * Unlocks the given mutex.
 * @param mutex The mutex to unlock.
 * @returns True if unlocked successfully; otherwise false.
 */
COREAPI bool mutex_unlock(sfmutex *mutex);

#ifdef __cplusplus
}
#endif
