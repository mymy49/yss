/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// Common cluster-bitmap heap allocation and deallocation implementation.

#include <config.h>
#include <yss/malloc.h>
#include <stddef.h>
namespace Malloc
{
/**
 * @details Allocates a contiguous run of clusters from @p obj large enough to cover @p size bytes:
 *          1. Rounds @p size up to `needNumOfCluster` clusters.
 *          2. Finds a free entry in `obj.table` (`addr == nullptr`).
 *          3. Scans the 32-bit word bitmap `obj.cluster` (inverting each word so free clusters
 *             appear as 1-bits and skipping fully occupied 32-cluster words) until a contiguous
 *             run of `needNumOfCluster` free bits is located.
 *          4. Computes the byte address and verifies it stays within `obj.endOfHeapAddr`.
 *          5. Marks all reserved cluster bits as 1 (in bulk 32-bit words where aligned) and
 *             records the allocation in `obj.table`.
 * @see Malloc::free(), yss/malloc.h
 */
void *malloc(MallocSet &obj, uint32_t size)
{
	MallocTable *table;
	uint32_t buffer = 0;
	uint32_t cnt = 0, begin = 0, shifter = 0, index;
	ptrdiff_t addr;
	uint32_t *cluster = obj.cluster;
	uint32_t needNumOfCluster = size / obj.clusterSize;
	bool checking = false, complete = false;

	// Round up by one cluster if size is not an exact multiple of clusterSize.
	if (size % obj.clusterSize)
		needNumOfCluster++;

	// 1. Find an unused allocation metadata table entry.
	for (uint32_t i = 0; i < obj.maxNumOfMalloc; i++)
	{
		if (!obj.table[i].addr)
		{
			table = &obj.table[i];
			goto next1;
		}
	}
	return 0;

next1:
	// 2. Scan the cluster bitmap for a contiguous run of needNumOfCluster free bits.
	for (uint32_t i = 0, index = 0xffffffff; i < obj.totalClusterNum * 32; i++)
	{
		if (i % 32 == 0)
		{
			// Load the next 32-cluster bitmap word; invert bits so 1 means free.
			index++;
			buffer = ~cluster[index];
			if (buffer == 0)
			{
				// All 32 clusters in this word are occupied; skip the entire word.
				i += 31;
				goto next;
			}
			shifter = 1;
		}

		if (checking)
		{
			// Extend the current contiguous run, or reset if an occupied cluster breaks it.
			if (buffer & shifter)
			{
				cnt++;
			}
			else
			{
				checking = false;
				cnt = 0;
			}
		}
		else
		{
			// Start tracking a new candidate run at the first free cluster found.
			if (buffer & shifter)
			{
				checking = true;
				begin = i;
				cnt++;
			}
		}

		// Stop scanning as soon as enough contiguous clusters have been found.
		if (needNumOfCluster == cnt)
		{
			complete = true;
			break;
		}
	next:
		shifter <<= 1;
	}

	if (complete == false)
		return 0;

	// 3. Calculate the block address from heap base and starting cluster index.
	addr = (ptrdiff_t)obj.heap;
	addr += begin * obj.clusterSize;

	// Reject allocation if the computed region exceeds the configured heap upper bound.
	if (addr + size > obj.endOfHeapAddr)
		return 0;

	// 4. Mark all allocated cluster bits as occupied in the cluster bitmap.
	shifter = 1 << (begin % 32);
	index = begin / 32;
	while (cnt)
	{
		if (shifter == 0)
		{
			// Advance to the next 32-bit bitmap word when shifter wraps past bit 31.
			shifter = 1;
			index++;
		}
		if (shifter == 1 && cnt > 32)
		{
			// Fast-path: mark a full aligned 32-cluster word in one write.
			cluster[index] = 0xffffffff;
			shifter = 0;
			cnt -= 32;
		}
		else
		{
			// Mark an individual cluster bit and advance the bit mask.
			cluster[index] |= shifter;
			shifter <<= 1;
			cnt--;
		}
	}

	// 5. Store allocation metadata in the reserved table entry.
	table->addr = (void *)addr;
	table->begin = begin;
	table->clusterSize = needNumOfCluster;

	return (void *)addr;
}

/**
 * @details Locates the metadata entry matching @p addr in `obj.table`, clears the corresponding
 *          cluster bits in `obj.cluster` (using 32-bit bulk clears for full aligned words), and
 *          resets the metadata entry fields to zero so the slot can be reused.
 * @see Malloc::malloc(), yss/malloc.h
 */
void free(MallocSet &obj, void *addr)
{
	uint32_t shifter, index, cnt;
	MallocTable *table;

	// 1. Locate the allocation metadata entry corresponding to addr.
	for (uint32_t i = 0; i < obj.maxNumOfMalloc; i++)
	{
		if (obj.table[i].addr == addr)
		{
			table = &obj.table[i];
			goto next;
		}
	}
	return;

next:
	// 2. Clear all cluster bitmap bits belonging to this allocation.
	cnt = table->clusterSize;
	shifter = 1 << (table->begin % 32);
	index = table->begin / 32;
	while (cnt)
	{
		if (shifter == 0)
		{
			// Advance to the next 32-bit bitmap word when shifter wraps past bit 31.
			shifter = 1;
			index++;
		}
		if (shifter == 1 && cnt > 32)
		{
			// Fast-path: clear an entire aligned 32-cluster word in one write.
			obj.cluster[index] = 0x0;
			shifter = 0;
			cnt -= 32;
		}
		else
		{
			// Clear an individual cluster bit and advance the bit mask.
			obj.cluster[index] &= ~shifter;
			shifter <<= 1;
			cnt--;
		}
	}

	// 3. Release the allocation metadata table entry.
	table->addr = 0;
	table->begin = 0;
	table->clusterSize = 0;
}
}