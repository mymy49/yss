/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// Standard heap memory allocator (hmalloc/hfree) and global C++ new/delete operators.

#include <drv/peripherals.h>
#include <stdlib.h>
#include <yss/scheduler.h>

static uint32_t gWaitNum, gCurrentNum;       // FIFO ticket counters protecting heap access.
static uint32_t gFreeSpace = __HEAP_SIZE__;  // Tracked remaining free heap bytes.

/**
 * @details Acquires the heap FIFO ticket lock: protects the calling thread from removal,
 *          atomically issues a ticket from `gWaitNum` under an IRQ critical section (and
 *          inter-core semaphore on multi-core builds), and yields until `gCurrentNum` matches
 *          the issued ticket.
 * @see unlockHmalloc(), hmalloc(), hfree()
 */
void lockHmalloc(void)
{
	uint32_t myNum;

#if defined(YSS__MULTI_CORE)
	// Acquire inter-core hardware semaphore before accessing shared ticket counters.
	semaphore::lockMutex();
#endif

	// Protect against thread removal and interrupts while issuing a ticket number.
    uint32_t primask = __getCoreInterruptStatus();
	thread::protect();
	__disable_irq();
	myNum = gWaitNum;
	gWaitNum++;

	// Spin-yield until all earlier ticket holders have released the heap lock.
	while (myNum != gCurrentNum)
	{
#if defined(YSS__MULTI_CORE)
		semaphore::unlockMutex();
#endif
		__enable_irq();
		thread::yield();
#if defined(YSS__MULTI_CORE)
		semaphore::lockMutex();
#endif
	}

	// Restore original interrupt mask now that ownership is held.
	__setCoreInterruptStatus(primask);

#if defined(YSS__MULTI_CORE)
	semaphore::unlockMutex();
#endif
}

/**
 * @details Advances `gCurrentNum` under an IRQ critical section to pass heap ownership to
 *          the next waiting ticket holder, then calls `thread::unprotect()`.
 * @see lockHmalloc()
 */
void unlockHmalloc(void)
{
#if defined(YSS__MULTI_CORE)
	semaphore::lockMutex();
#endif

    uint32_t primask = __getCoreInterruptStatus();

	// Atomically advance the served ticket counter and restore interrupts.
	__disable_irq();
	gCurrentNum++;
	__setCoreInterruptStatus(primask);

	// Allow thread removal now that the heap lock has been released.
	thread::unprotect();

#if defined(YSS__MULTI_CORE)
	semaphore::unlockMutex();
#endif
}

/**
 * @details Delegates allocation to C standard `malloc()` and deducts the runtime allocator's
 *          preceding chunk-size header word (`((uint32_t*)addr)[-1]`) from `gFreeSpace`.
 *          Intentionally does not call `lockHmalloc()`/`unlockHmalloc()` so callers can group
 *          multiple allocations inside one critical section.
 * @see lockHmalloc(), unlockHmalloc(), hfree()
 */
void *hmalloc(uint32_t size)
{
	void* addr = malloc(size);

	if(addr != nullptr)
	{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
		// The runtime allocator stores the allocated block size immediately before the returned pointer.
		uint32_t *size = &((uint32_t*)addr)[-1];
		gFreeSpace -= *size;	
#pragma GCC diagnostic pop
	}

	return addr;
}

/**
 * @details Returns immediately if @p addr is `nullptr`. Otherwise reads the chunk-size metadata
 *          word preceding @p addr to add the reclaimed bytes back to `gFreeSpace`, then calls C
 *          standard `free()`. Intentionally omits internal locking so callers can batch
 *          operations under `lockHmalloc()`/`unlockHmalloc()`.
 * @see lockHmalloc(), unlockHmalloc(), hmalloc()
 */
void hfree(void *addr)
{
	// Ignore null pointer deallocation safely.
	if(addr == nullptr)
		return;

	// Retrieve the stored allocation size from the metadata header preceding addr.
	uint32_t *size = &((uint32_t*)addr)[-1];
	gFreeSpace += *size;
	free(addr);
}

/**
 * @details Returns the current value of `gFreeSpace` tracking remaining heap bytes.
 * @see hmalloc(), hfree()
 */
uint32_t getHeapRemainingCapacity(void)
{
	return gFreeSpace;
}

/**
 * @details Thread-safe global C++ array `operator new[]` implementation. Acquires the heap
 *          lock via `lockHmalloc()`, allocates with `malloc()`, deducts the chunk header size
 *          from `gFreeSpace`, and releases the lock with `unlockHmalloc()`.
 * @see operator delete[](), lockHmalloc(), unlockHmalloc()
 */
void *operator new[](size_t size)
{
	void *addr;
	
	// Serialize heap allocation to update free space atomically.
	lockHmalloc();
	addr = malloc(size);

	if(addr != nullptr)
	{
		// Deduct the recorded allocation size from the global heap budget.
		uint32_t *msize = &((uint32_t*)addr)[-1];
		gFreeSpace -= *msize;
	}
	unlockHmalloc();

	return addr;
}

/**
 * @details Thread-safe global C++ `operator new` implementation. Acquires the heap lock via
 *          `lockHmalloc()`, allocates with `malloc()`, deducts the chunk header size from
 *          `gFreeSpace`, and releases the lock with `unlockHmalloc()`.
 * @see operator delete(), lockHmalloc(), unlockHmalloc()
 */
void *operator new(size_t size)
{
	void *addr;

	// Serialize heap allocation to protect global free space tracking.
	lockHmalloc();
	addr = malloc(size);

	if(addr != nullptr)
	{
		// Deduct the recorded allocation size from the global heap budget.
		uint32_t *size = &((uint32_t*)addr)[-1];
		gFreeSpace -= *size;	
	}
	unlockHmalloc();

	return addr;
}

/**
 * @details Thread-safe global C++ `operator delete` implementation. Returns immediately if
 *          `pt == nullptr` as required by the C++ standard; otherwise acquires the heap lock,
 *          credits the chunk header size back to `gFreeSpace`, frees the block via `free()`,
 *          and releases the lock.
 * @see operator new(), lockHmalloc(), unlockHmalloc()
 */
void operator delete(void *pt) noexcept 
{
	// Deleting a null pointer is a guaranteed no-op in C++.
	if(pt == nullptr)
		return;

	lockHmalloc();
	// Reclaim the allocated block size recorded immediately before pt.
	uint32_t *size = &((uint32_t*)pt)[-1];
	gFreeSpace += *size;	
	free(pt);
	unlockHmalloc();
}

/**
 * @details Thread-safe global C++ array `operator delete[]` implementation. Returns immediately
 *          if `pt == nullptr` as required by the C++ standard; otherwise acquires the heap lock,
 *          credits the chunk header size back to `gFreeSpace`, frees the block via `free()`,
 *          and releases the lock.
 * @see operator new[](), lockHmalloc(), unlockHmalloc()
 */
void operator delete[](void *pt) noexcept 
{
	// Deleting a null pointer is a guaranteed no-op in C++.
	if(pt == nullptr)
		return;

	lockHmalloc();
	// Reclaim the allocated block size recorded immediately before pt.
	uint32_t *size = &((uint32_t*)pt)[-1];
	gFreeSpace += *size;	
	free(pt);
	unlockHmalloc();
}

