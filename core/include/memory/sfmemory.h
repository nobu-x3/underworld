#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "core.h"
#include "platform/platform.h"

typedef enum memory_tag {
	// For temporary use. Should be assigned one of the below or have a new tag created.
	MEMORY_TAG_UNKNOWN,
	MEMORY_TAG_ARRAY,
	MEMORY_TAG_LINEAR_ALLOCATOR,
	MEMORY_TAG_DARRAY,
	MEMORY_TAG_DICT,
	MEMORY_TAG_RING_QUEUE,
	MEMORY_TAG_BST,
	MEMORY_TAG_STRING,
	MEMORY_TAG_ENGINE,
	MEMORY_TAG_JOB,
	MEMORY_TAG_TEXTURE,
	MEMORY_TAG_MATERIAL_INSTANCE,
	MEMORY_TAG_RENDERER,
	MEMORY_TAG_GAME,
	MEMORY_TAG_TRANSFORM,
	MEMORY_TAG_ENTITY,
	MEMORY_TAG_ENTITY_NODE,
	MEMORY_TAG_SCENE,
	MEMORY_TAG_RESOURCE,
	// Representation of GPU-local/vram
	MEMORY_TAG_GPU_LOCAL,
	MEMORY_TAG_BITMAP_FONT,
	MEMORY_TAG_SYSTEM_FONT,
	MEMORY_TAG_KEYMAP,
	MEMORY_TAG_HASHTABLE,
	MEMORY_TAG_UI,
	MEMORY_TAG_AUDIO,
	MEMORY_TAG_REGISTRY,
	MEMORY_TAG_PLUGIN,
	MEMORY_TAG_PLATFORM,
	MEMORY_TAG_SERIALIZER,
	MEMORY_TAG_ASSET,

	MEMORY_TAG_MAX_TAGS
} memory_tag;

/** @brief The configuration for the memory system. */
typedef struct memory_system_config {
	/** @brief The total memory size in byes used by the internal allocator for this system. */
	u64 total_alloc_size;
} memory_system_config;

/**
 * @brief Initializes the memory system.
 * @param config The configuration for this system.
 */
COREAPI bool sfmem_initialize_system(memory_system_config config);

/**
 * @brief Shuts down the memory system.
 */
COREAPI void sfmem_shutdown_system();

/**
 * @brief Performs an aligned memory allocation from the host of the given size and alignment.
 * The allocation is tracked for the provided tag. NOTE: Memory allocated this way must be freed
 * using mem::free_aligned.
 * @param size The size of the allocation.
 * @param alignment The alignment in bytes.
 * @param tag Indicates the use of the allocated block.
 * @returns If successful, a pointer to a block of allocated memory; otherwise 0.
 **/
COREAPI void *sfalloc_aligned(u64 size, u16 alignment, memory_tag tag);

/**
 * @brief Frees the given block, and untracks its size from the given tag.
 * @param block A pointer to the block of memory to be freed.
 * @param size The size of the block to be freed.
 * @param tag The tag indicating the block's use.
 */
COREAPI void sffree_aligned(void *block, u64 size, u16 alignment, memory_tag tag);

/**
 * @brief Obtains a string containing a "printout" of memory usage, categorized by
 * memory tag. The memory should be freed by the caller.
 * @returns A pointer to a character array containing the string representation of memory usage.
 */
COREAPI char *sfmem_get_usage_str();

/**
 * @brief Obtains the number of times kallocate was called since the memory system was initialized.
 * @returns The total count of allocations since the system's initialization.
 */
COREAPI u64 sfmem_get_alloc_count();

/**
 * @brief Wrapper for platform::zero_memory. Sets block of given size to 0.
 * @param block A pointer to the block of memory to be zeroed.
 * @param size The the size of the block to be zeroed.
 */
COREAPI void sfmemzero(void *block, u64 size);

/**
 * @brief Performs a copy of the memory at source to dest of the given size.
 * @param dest A pointer to the destination block of memory to copy to.
 * @param source A pointer to the source block of memory to copy from.
 * @param size The size in bytes to copy over to.
 * @returns A pointer to the block of memory copied to.
 */
COREAPI void *sfmemcpy(void *dest, const void *source, u64 size);

/**
 * @brief Sets the bytes of memory located at dest to value over the given size.
 * @param dest A pointer to the destination block of memory to be set.
 * @param value The value to be set.
 * @param size The size in bytes to copy over to.
 * @returns A pointer to the destination block of memory.
 */
COREAPI void *sfmemset(void *dest, i32 value, u64 size);

/**
 * @brief Performs a memory allocation from the host of the given size. The allocation
 * is tracked for the provided tag.
 * @param tag Indicates the use of the allocated block.
 * @param size The size of the allocation.
 * @returns If successful, a pointer to a block of allocated memory; otherwise 0.
 */
COREAPI void *sfalloc(memory_tag tag, u64 size);

/**
 * @brief Frees the given block, and untracks its size from the given tag.
 * @param block A pointer to the block of memory to be freed.
 * @param tag The tag indicating the block's use.
 * @param size The size of the block to be freed.
 * @param alignment The alignment of the block to be freed.
 */
COREAPI void sffree(void *block, memory_tag tag, u64 size);

#ifdef __cplusplus
}
#endif
