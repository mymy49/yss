/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// Local heap memory allocator (lmalloc/lfree) backed by external SDRAM.

#include <yss/scheduler.h>
#include <config.h>
#include <yss/malloc.h>
#include <drv/peripherals.h>

#if YSS_L_HEAP_USE == true

// Internal address layout formulas for the SDRAM L-heap metadata and data region (do not modify).
#define	YSS_L_HEAP_TOTAL_CLUSTER_SIZE		(YSS_L_HEAP_SIZE / YSS_L_HEAP_CLUSTER_SIZE / 32)
#define YSS_L_HEAP_CLUSTER_BASE_ADDR		(YSS_SDRAM_ADDR)
#define YSS_L_HEAP_TABLE_BASE_ADDR			(YSS_L_HEAP_CLUSTER_BASE_ADDR + YSS_L_HEAP_TOTAL_CLUSTER_SIZE * sizeof(int32_t))
#define YSS_L_HEAP_BASE_ADDR				(YSS_L_HEAP_TABLE_BASE_ADDR + YSS_L_MAX_NUM_OF_MALLOC * 12)

#if YSS_L_HEAP_SIZE % YSS_L_HEAP_CLUSTER_SIZE
#error "Please configure YSS_L_HEAP_SIZE to be divisible by YSS_L_HEAP_CLUSTER_SIZE."
#endif

#if YSS_L_HEAP_CLUSTER_SIZE % 4
#error "Please configure YSS_L_HEAP_CLUSTER_SIZE to be divisible by 4."
#endif

#if YSS_L_HEAP_SIZE / YSS_L_HEAP_CLUSTER_SIZE < 32
#error "Please configure YSS_L_HEAP_SIZE divided by YSS_L_HEAP_CLUSTER_SIZE to be at least 32."
#endif

static uint32_t gWaitNum, gCurrentNum; // FIFO ticket lock counters serializing L-heap access.

// Cluster-bitmap heap descriptor pointing to the SDRAM bitmap, metadata table, and payload region.
static Malloc::MallocSet gMallocSet = 
{
	(void*)YSS_L_HEAP_BASE_ADDR, 
	(Malloc::MallocTable*)YSS_L_HEAP_TABLE_BASE_ADDR, 
	(uint32_t *)YSS_L_HEAP_CLUSTER_BASE_ADDR, 
	YSS_L_HEAP_TOTAL_CLUSTER_SIZE, YSS_L_HEAP_CLUSTER_SIZE,
	YSS_L_MAX_NUM_OF_MALLOC,
	YSS_SDRAM_ADDR + YSS_L_HEAP_SIZE
};

/**
 * @details Acquires the internal FIFO ticket lock (protecting the calling thread from removal
 *          and yielding while contending), delegates the allocation to `Malloc::malloc()` on
 *          `gMallocSet`, and releases the ticket lock before returning the allocated address.
 * @see lfree(), Malloc::malloc(), yss/lmalloc.h
 */
void* lmalloc(uint32_t size)
{
	void *addr;
	uint32_t myNum;

	// Acquire a ticket lock to serialize access to the local heap allocator.
	thread::protect();
	__disable_irq();
	myNum = gWaitNum;
	gWaitNum++;
	__enable_irq();

	// Wait until all earlier ticket holders have finished.
	while(myNum != gCurrentNum)
	{
		thread::yield();
	}

	// Perform the allocation from the SDRAM L-heap pool.
	addr = Malloc::malloc(gMallocSet, size);

	// Release the ticket lock and restore thread removal protection state.
	__disable_irq();
	gCurrentNum++;
	__enable_irq();
	thread::unprotect();

	return addr;
}

/**
 * @details Acquires the internal FIFO ticket lock, delegates deallocation to `Malloc::free()`
 *          on `gMallocSet`, and releases the ticket lock and thread protection.
 * @see lmalloc(), Malloc::free(), yss/lmalloc.h
 */
void lfree(void *addr)
{
	uint32_t myNum;

	// Acquire the ticket lock before modifying the shared local heap structures.
	thread::protect();
	__disable_irq();
	myNum = gWaitNum;
	gWaitNum++;
	__enable_irq();

	// Wait until all earlier ticket holders have finished.
	while(myNum != gCurrentNum)
	{
		thread::yield();
	}

	// Free the block from the SDRAM L-heap pool.
	Malloc::free(gMallocSet, addr);

	// Release the ticket lock and restore thread removal protection state.
	__disable_irq();
	gCurrentNum++;
	__enable_irq();
	thread::unprotect();
}

#endif