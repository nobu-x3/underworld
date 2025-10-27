#include "memory/dynamic_allocator.h"
#include "memory/sfmemory.h"
#include <cstdlib>
#include <gtest/gtest.h>

TEST(corelib_tests, dyn_allocator_create_and_destroy) {
	core::mem::dynamic_allocator allocator;
	u64 memory_requirement = 0;
	bool result = core::mem::dynalloc::create(1024, &memory_requirement, nullptr, nullptr);
	EXPECT_TRUE(result);
	char *memory = core::mem::alloc<char>(core::mem::MEMORY_TAG_ENGINE, memory_requirement);
	result = core::mem::dynalloc::create(1024, &memory_requirement, memory, &allocator);
	EXPECT_TRUE(result);
	EXPECT_TRUE(allocator.memory);
	u64 free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(1024, free_space);
	core::mem::dynalloc::destroy(&allocator);
	EXPECT_EQ(0, allocator.memory);
	core::mem::free<char>(memory, core::mem::MEMORY_TAG_ENGINE);
}

TEST(corelib_tests, dyn_allocator_single_alloc_all_space) {
	core::mem::dynamic_allocator allocator;
	u64 memory_requirement = 0;
	constexpr u64 allocator_size = 1024;
	constexpr u64 alignment = 1;
	// Total size needed, including headers.
	const u64 total_allocator_size = allocator_size + (core::mem::dynalloc::header_size() + alignment);
	// Get mem req
	bool result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, nullptr, nullptr);
	EXPECT_TRUE(result);
	// Create allocator
	char *memory = core::mem::alloc<char>(core::mem::MEMORY_TAG_ENGINE, memory_requirement);
	result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, memory, &allocator);
	EXPECT_TRUE(result);
	EXPECT_TRUE(allocator.memory);
	u64 free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	// Allocate the whole thing
	void *block = core::mem::dynalloc::allocate(&allocator, allocator_size);
	EXPECT_TRUE(block);
	// Verify free space
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(0, free_space);
	// Free allocation
	core::mem::dynalloc::free(&allocator, block, allocator_size);
	// Verify
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	// Destroy allocator
	core::mem::dynalloc::destroy(&allocator);
	EXPECT_FALSE(allocator.memory);
	core::mem::free<char>(memory, core::mem::MEMORY_TAG_ENGINE, memory_requirement);
}

TEST(corelib_tests, dyn_allocator_multi_allocation_all_space) {
	core::mem::dynamic_allocator allocator;
	u64 memory_requirement = 0;
	constexpr u64 allocator_size = 1024;
	constexpr u64 alignment = 1;
	const u64 header_size = core::mem::dynalloc::header_size() + alignment;
	// Total size needed, including headers.
	const u64 total_allocator_size = allocator_size + (header_size * 3);
	// Get mem req
	bool result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, nullptr, nullptr);
	EXPECT_TRUE(result);
	// Create allocator
	char *memory = core::mem::alloc<char>(core::mem::MEMORY_TAG_ENGINE, memory_requirement);
	result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, memory, &allocator);
	EXPECT_TRUE(result);
	EXPECT_TRUE(allocator.memory);
	u64 free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	// Allocate part
	void *block = core::mem::dynalloc::allocate(&allocator, 256);
	EXPECT_TRUE(block);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(768 + (header_size * 2), free_space);
	// Allocate another block
	void *block2 = core::mem::dynalloc::allocate(&allocator, 512);
	EXPECT_TRUE(block2);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(256 + header_size, free_space);
	// Another block
	void *block3 = core::mem::dynalloc::allocate(&allocator, 256);
	EXPECT_TRUE(block3);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(0, free_space);
	// Free last block
	core::mem::dynalloc::free(&allocator, block3, 256);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(256 + header_size, free_space);
	// Free first block
	core::mem::dynalloc::free(&allocator, block, 256);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(512 + (header_size * 2), free_space);
	// Free middle block
	core::mem::dynalloc::free(&allocator, block2, 512);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	core::mem::dynalloc::destroy(&allocator);
	EXPECT_FALSE(allocator.memory);
	core::mem::free<char>(memory, core::mem::MEMORY_TAG_ENGINE);
}

TEST(corelib_tests, dyn_allocator_multi_allocation_over_allocation) {
	core::mem::dynamic_allocator allocator;
	u64 memory_requirement = 0;
	constexpr u64 allocator_size = 1024;
	constexpr u64 alignment = 1;
	const u64 header_size = core::mem::dynalloc::header_size() + alignment;
	const u64 total_allocator_size = allocator_size + (header_size * 3);
	bool result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, nullptr, nullptr);
	EXPECT_TRUE(result);
	char *memory = core::mem::alloc<char>(core::mem::MEMORY_TAG_ENGINE, memory_requirement);
	result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, memory, &allocator);
	EXPECT_TRUE(result);
	EXPECT_TRUE(allocator.memory);
	u64 free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	void *block = core::mem::dynalloc::allocate(&allocator, 256);
	EXPECT_TRUE(block);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(768 + (header_size * 2), free_space);
	void *block2 = core::mem::dynalloc::allocate(&allocator, 512);
	EXPECT_TRUE(block2);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(256 + header_size, free_space);
	void *block3 = core::mem::dynalloc::allocate(&allocator, 256);
	EXPECT_TRUE(block3);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(0, free_space);
	// Overallocate
	void *fail_block = core::mem::dynalloc::allocate(&allocator, 256);
	EXPECT_FALSE(fail_block);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(0, free_space);
	core::mem::dynalloc::destroy(&allocator);
	EXPECT_FALSE(allocator.memory);
	core::mem::free<char>(memory, core::mem::MEMORY_TAG_ENGINE, memory_requirement);
}

TEST(corelib_tests, dyn_allocator_multi_allocation_request_too_big) {
	core::mem::dynamic_allocator allocator;
	u64 memory_requirement = 0;
	constexpr u64 allocator_size = 1024;
	constexpr u64 alignment = 1;
	const u64 header_size = core::mem::dynalloc::header_size() + alignment;
	const u64 total_allocator_size = allocator_size + (header_size * 3);
	bool result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, nullptr, nullptr);
	EXPECT_TRUE(result);
	char *memory = core::mem::alloc<char>(core::mem::MEMORY_TAG_ENGINE, memory_requirement);
	result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, memory, &allocator);
	EXPECT_TRUE(result);
	EXPECT_TRUE(allocator.memory);
	u64 free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	void *block = core::mem::dynalloc::allocate(&allocator, 256);
	EXPECT_TRUE(block);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(768 + (header_size * 2), free_space);
	void *block2 = core::mem::dynalloc::allocate(&allocator, 512);
	EXPECT_TRUE(block2);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(256 + header_size, free_space);
	void *block3 = core::mem::dynalloc::allocate(&allocator, 128);
	EXPECT_TRUE(block3);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(128, free_space);
	// Overallocate
	void *fail_block = core::mem::dynalloc::allocate(&allocator, 256);
	EXPECT_FALSE(fail_block);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(128, free_space);
	core::mem::dynalloc::destroy(&allocator);
	EXPECT_FALSE(allocator.memory);
	core::mem::free<char>(memory, core::mem::MEMORY_TAG_ENGINE, memory_requirement);
}

TEST(corelib_tests, dyn_allocator_single_alloc_aligned) {
	core::mem::dynamic_allocator allocator;
	u64 memory_requirement = 0;
	constexpr u64 allocator_size = 1024;
	constexpr u64 alignment = 16;
	const u64 header_size = core::mem::dynalloc::header_size() + alignment;
	const u64 total_allocator_size = allocator_size + (header_size * 1);
	bool result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, nullptr, nullptr);
	EXPECT_TRUE(result);
	char *memory = core::mem::alloc<char>(core::mem::MEMORY_TAG_ENGINE, memory_requirement);
	result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, memory, &allocator);
	EXPECT_TRUE(result);
	EXPECT_TRUE(allocator.memory);
	u64 free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	void *block = core::mem::dynalloc::allocate_aligned(&allocator, 1024, alignment);
	EXPECT_TRUE(block);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(0, free_space);
	// Verify alignment
	u64 block_size;
	u16 block_alignment;
	result = core::mem::dynalloc::get_size_alignment(&allocator, block, &block_size, &block_alignment);
	EXPECT_TRUE(result);
	EXPECT_EQ(alignment, block_alignment);
	EXPECT_EQ(1024, block_size);
	core::mem::dynalloc::free_aligned(&allocator, block);
	free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	core::mem::dynalloc::destroy(&allocator);
	EXPECT_FALSE(allocator.memory);
	core::mem::free<char>(memory, core::mem::MEMORY_TAG_ENGINE, memory_requirement);
}

typedef struct alloc_data {
	void *block;
	u16 alignment;
	u64 size;
} alloc_data;

TEST(corelib_tests, dyn_allocator_multi_alloc_aligned_different_alignments) {
	core::mem::dynamic_allocator allocator;
	u64 memory_requirement = 0;
	u64 currently_allocated = 0;
	const u64 header_size = core::mem::dynalloc::header_size();
	const u32 alloc_data_count = 4;
	alloc_data alloc_datas[4] = {
		{0, 1, 31},
		{0, 16, 82},
		{0, 1, 59},
		{0, 8, 73},
	};
	u64 total_allocator_size = 0;
	for (int i = 0; i < alloc_data_count; ++i) {
		total_allocator_size += alloc_datas[i].alignment + header_size + alloc_datas[i].size;
	}
	bool result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, nullptr, nullptr);
	EXPECT_TRUE(result);
	u8 *memory = core::mem::alloc<u8>(core::mem::MEMORY_TAG_ENGINE, memory_requirement);
	EXPECT_TRUE(memory);
	result = core::mem::dynalloc::create(total_allocator_size, &memory_requirement, memory, &allocator);
	EXPECT_TRUE(result);
	EXPECT_TRUE(allocator.memory);
	u64 free_space = core::mem::dynalloc::get_free_space(&allocator);
	EXPECT_EQ(total_allocator_size, free_space);
	auto &&allocate_test = [&](const u32 idx) {
		alloc_datas[idx].block = core::mem::dynalloc::allocate_aligned(&allocator, alloc_datas[idx].size, alloc_datas[idx].alignment);
		EXPECT_TRUE(alloc_datas[idx].block);
		u64 block_size;
		u16 block_alignment;
		result = core::mem::dynalloc::get_size_alignment(&allocator, alloc_datas[idx].block, &block_size, &block_alignment);
		EXPECT_TRUE(result);
		EXPECT_EQ(alloc_datas[idx].size, block_size);
		EXPECT_EQ(alloc_datas[idx].alignment, block_alignment);
		currently_allocated += alloc_datas[idx].size + header_size + alloc_datas[idx].alignment;
		free_space = core::mem::dynalloc::get_free_space(&allocator);
		EXPECT_EQ(total_allocator_size - currently_allocated, free_space);
	};
	allocate_test(0);
	allocate_test(1);
	allocate_test(2);
	allocate_test(3);
	auto&& free_test = [&](const u32 idx) {
		core::mem::dynalloc::free_aligned(&allocator, alloc_datas[idx].block);
		alloc_datas[idx].block = nullptr;
		currently_allocated -= alloc_datas[idx].size + header_size + alloc_datas[idx].alignment;
		free_space = core::mem::dynalloc::get_free_space(&allocator);
		EXPECT_EQ(total_allocator_size - currently_allocated, free_space);
	};
	// Free out of order
	free_test(1);
	free_test(3);
	free_test(2);
	free_test(0);
	core::mem::dynalloc::destroy(&allocator);
	EXPECT_FALSE(allocator.memory);
	core::mem::free<u8>(memory, core::mem::MEMORY_TAG_ENGINE, memory_requirement);
}