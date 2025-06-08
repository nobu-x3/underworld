#pragma once

#include "core.h"

namespace core::mt {
typedef struct sfmutex {
	void *internal_data;
} sfmutex;

namespace mutex {
/**
 * Creates a mutex.
 * @param out_mutex A pointer to hold the created mutex.
 * @returns True if created successfully; otherwise false.
 */
COREAPI bool create(sfmutex *out_mutex);

/**
 * @brief Destroys the provided mutex.
 *
 * @param mutex A pointer to the mutex to be destroyed.
 */
COREAPI void destroy(sfmutex *mutex);

/**
 * Creates a mutex lock.
 * @param mutex A pointer to the mutex.
 * @returns True if locked successfully; otherwise false.
 */
COREAPI bool lock(sfmutex *mutex);

/**
 * Unlocks the given mutex.
 * @param mutex The mutex to unlock.
 * @returns True if unlocked successfully; otherwise false.
 */
COREAPI bool unlock(sfmutex *mutex);

} // namespace mutex
} // namespace core::mt
