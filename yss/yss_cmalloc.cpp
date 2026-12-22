/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// Core Coupled Memory (CCM) RAM heap allocator (cmalloc/cfree) implementation.

#include <yss/scheduler.h>
#include <config.h>
#include <drv/peripherals.h>

#if defined(CCMSRAM_BASE)
#define CCMDATARAM_BASE	CCMSRAM_BASE
#endif

#if YSS_C_HEAP_USE && defined(CCMDATARAM_BASE)

static uint32_t gWaitNum, gCurrentNum; // FIFO ticket lock counters serializing CCM heap access.

// Cluster-bitmap heap descriptor for the Core Coupled Memory (CCM) pool.
static Malloc::MallocSet gMallocSet = 
{
	(void*)YSS_C_HEAP_BASE_ADDR, 
	(Malloc::MallocTable*)YSS_C_HEAP_TABLE_BASE_ADDR, 
	(uint32_t *)YSS_C_HEAP_CLUSTER_BASE_ADDR, 
	YSS_C_HEAP_TOTAL_CLUSTER_SIZE, YSS_C_HEAP_CLUSTER_SIZE,
	YSS_C_MAX_NUM_OF_MALLOC,
	CCMDATARAM_BASE + YSS_C_HEAP_SIZE
};

/**
 * @details Allocates a block of @p size bytes from Core Coupled Memory (CCM RAM).
 *          Acquires an internal FIFO ticket lock (protecting the calling thread and yielding
 *          while contending), delegates to `Malloc::malloc()` on `gMallocSet`, and releases
 *          the ticket lock before returning the allocated pointer.
 * @see cfree(), Malloc::malloc()
 */
void* cmalloc(uint32_t size)
{
	void *addr;
	uint32_t myNum;
	
	// Atomically obtain a ticket number while protecting the thread from removal.
	thread::protect();
	__disable_irq();
	myNum = gWaitNum;
	gWaitNum++;
	__enable_irq();

	// Yield until all earlier ticket holders have released the CCM heap lock.
	while(myNum != gCurrentNum)
	{
		thread::yield();
	}

	// Allocate requested memory from the CCM cluster pool.
	addr = Malloc::malloc(gMallocSet, size);

	// Advance the service counter to release ownership and unprotect the thread.
	__disable_irq();
	gCurrentNum++;
	__enable_irq();
	thread::unprotect();

	return addr;
}

/**
 * @details Frees a block previously allocated from Core Coupled Memory (CCM RAM) via `cmalloc()`.
 *          Serializes access using the internal FIFO ticket lock and delegates deallocation to
 *          `Malloc::free()` on `gMallocSet`.
 * @see cmalloc(), Malloc::free()
 */
void cfree(void *addr)
{
	uint32_t myNum;
	
	// Atomically obtain a ticket number while protecting the thread from removal.
	thread::protect();
	__disable_irq();
	myNum = gWaitNum;
	gWaitNum++;
	__enable_irq();

	// Yield until all earlier ticket holders have released the CCM heap lock.
	while(myNum != gCurrentNum)
	{
		thread::yield();
	}

	// Return the block's clusters and metadata slot to the CCM pool.
	Malloc::free(gMallocSet, addr);

	// Advance the service counter to release ownership and unprotect the thread.
	__disable_irq();
	gCurrentNum++;
	__enable_irq();
	thread::unprotect();
}

#endif

