#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "core.h"
#include "logger.h"

struct platform_state;

/**
 * @brief Performs platform-specific memory allocation of the given size.
 *
 * @param size The size of the allocation in bytes.
 * @param aligned Indicates if the allocation should be aligned.
 * @return A pointer to a block of allocated memory.
 */
COREAPI void *platform_allocate(u64 size, bool aligned);

/**
 * @brief Frees the given block of memory.
 *
 * @param block The block to be freed.
 * @param aligned Indicates if the block of memory is aligned.
 */
COREAPI void platform_free(void *block, bool aligned);

/**
 * @brief Performs platform-specific zeroing out of the given block of memory.
 *
 * @param block The block to be zeroed out.
 * @param size The size of data to zero out.
 * @return A pointer to the zeroed out block of memory.
 */
COREAPI void *platform_zero_memory(void *block, u64 size);

/**
 * @brief Copies the bytes of memory in source to dest, of the given size.
 *
 * @param dest The destination memory block.
 * @param source The source memory block.
 * @param size The size of data to be copied.
 * @return A pointer to the destination block of memory.
 */
COREAPI void *platform_copy_memory(void *dest, const void *source, u64 size);

/**
 * @brief Sets the bytes of memory to the given value.
 *
 * @param dest The destination block of memory.
 * @param value The value to be set.
 * @param size The size of data to set.
 * @return A pointer to the set block of memory.
 */
COREAPI void *platform_set_memory(void *dest, i32 value, u64 size);

/**
 * @brief Performs platform-specific printing to the console of the given
 * message and log level.
 *
 * @param platform A pointer to the platform state.
 * @param message The message to be printed.
 * @param colour The colour to print the text in (if supported).
 */
COREAPI void platform_console_write(struct platform_state *platform, log_level level, const char *message);

#ifdef __cplusplus
}
#endif
