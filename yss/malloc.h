/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file malloc.h
 * @brief Internal cluster-bitmap heap allocator structures and function declarations.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_INTERNAL_MALLOC__H_
#define YSS_INTERNAL_MALLOC__H_

#include <drv/peripherals.h>
#include <stdint.h>

/**
 * @namespace Malloc
 * @brief Low-level cluster-based memory allocator shared by custom YSS heap pools (`lmalloc`, `cmalloc`).
 * @author Yoon-Ki Hong
 */
namespace Malloc
{
/**
 * @struct MallocTable
 * @brief Metadata table entry tracking a single active heap allocation.
 * @author Yoon-Ki Hong
 */
struct MallocTable
{
	void *addr;           ///< Base address of the allocated block (`nullptr` if slot is unused).
	uint32_t begin;       ///< Starting cluster index in the bitmap.
	uint32_t clusterSize; ///< Number of contiguous clusters reserved for this allocation.
};

/**
 * @struct MallocSet
 * @brief Descriptor defining a managed heap pool, its metadata table, and cluster bitmap.
 * @author Yoon-Ki Hong
 */
struct MallocSet
{
	void *heap;               ///< Base address of the raw heap memory region.
	MallocTable *table;       ///< Array of allocation metadata entries (`maxNumOfMalloc` items).
	uint32_t *cluster;        ///< Bitfield array marking used (1) and free (0) clusters.
	uint32_t totalClusterNum; ///< Number of 32-bit words in the `cluster` bitmap array.
	uint32_t clusterSize;     ///< Size of one allocation cluster in bytes.
	uint32_t maxNumOfMalloc;  ///< Maximum simultaneous allocations supported by `table`.
	uint32_t endOfHeapAddr;   ///< Exclusive upper boundary address of the heap pool.
};

/**
 * @brief Allocate a contiguous block of memory from the specified heap pool.
 * @param[in,out] obj Heap pool descriptor tracking the allocation table and cluster bitmap.
 * @param[in] mallocClusterNum Requested allocation size in bytes (rounded up to a whole number of clusters).
 * @return Pointer to the allocated memory block, or `nullptr` if allocation fails.
 * @note Callers must synchronize access when multiple threads share the same `MallocSet`.
 * @author Yoon-Ki Hong
 */
void *malloc(MallocSet &obj, uint32_t mallocClusterNum);

/**
 * @brief Release a previously allocated block back to the specified heap pool.
 * @param[in,out] obj Heap pool descriptor tracking the allocation table and cluster bitmap.
 * @param[in] addr Pointer previously returned by `Malloc::malloc()`.
 * @note Ignored safely if @p addr is not found in `obj.table`.
 * @author Yoon-Ki Hong
 */
void free(MallocSet &obj, void *addr);
}

#endif

