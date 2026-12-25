/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// yss scheduler implementation.
// This module provides cooperative/threaded scheduling with PendSV
// context switching, thread creation, signal/trigger support, and
// syscall-level synchronization primitives.

#include <drv/mcu.h>
#include <stdint.h>

#include <config.h>
#include <util/runtime.h>
#include <yss/hmalloc.h>
#include <yss/scheduler.h>
#include <instance.h>
#include <drv/Timer.h>
#include <string.h>
#if defined(YSS__CORE_CA35_H_GENERIC)
#include <lib_helpers.h>
#endif

#pragma GCC optimize("O1")

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
#if defined(__FPU_PRESENT) && __FPU_USED == 1
#define MIN_STACK_SIZE		512
#else
#define MIN_STACK_SIZE		256
#endif
#elif defined(YSS__CORE_CA35_H_GENERIC)
#define MIN_STACK_SIZE		2048
#endif

// Scheduler task control block (TCB) descriptor for each thread or trigger slot.
typedef struct
{
	uintptr_t *malloc;               // Base pointer of heap-allocated stack memory.
	uintptr_t *sp;                   // Saved stack pointer used during context switches.
	size_t  size;                    // Allocated stack size in bytes.
	void (*entry)(void *);           // Entry function pointer for the thread or trigger.
	void *var;                       // Opaque argument passed to the entry function.
	threadId_t indexNumber;          // Current index inside gActivatedThreadList.
	int16_t lockCnt;                 // Nested thread-protection reference count.
	bool able;                       // True when the slot is in the runnable active list.
	bool allocated;                  // True when the slot is currently allocated.
	bool trigger;                    // True if this slot represents a one-shot trigger.
	bool triggerContinueFromSignal;  // True when a trigger resumes from a signal instead of restarting.
	bool signalLock;                 // True to block external signal() calls to this slot.
	bool waitingForSignal;           // True while the thread is sleeping in waitForSignal()/delayUs().
	bool waitingForSignalPendingFlag;// Latches a signal delivered before the thread enters sleep().
}volatile task_t;

// Sorted delay-queue entry pairing an absolute wake-up timestamp with a thread ID.
typedef struct
{
	uint64_t endtime;  // Absolute wake-up time in microseconds.
	threadId_t id;     // Thread ID waiting for this deadline.
}delay_t;

// Global task descriptor table; initial slots (0..YSS__CORE_COUNT-1) represent each core's main thread.
volatile task_t gThreadList[MAX_THREAD] = 
{
	{0, 0, 0, 0, 0, 0, 0, true, true, false, false, false},
#if YSS__CORE_COUNT >= 2
	{0, 0, 0, 0, 0, 0, 0, true, true, false, false, false},
#endif
#if YSS__CORE_COUNT >= 3
	{0, 0, 0, 0, 0, 0, 0, true, true, false, false, false},
#endif
#if YSS__CORE_COUNT >= 4
	{0, 0, 0, 0, 0, 0, 0, true, true, false, false, false},
#endif
};

// Dedicated per-core idle/sleep task descriptors (not stored in gActivatedThreadList).
volatile task_t gSleepList[YSS__CORE_COUNT];

// Ascending-sorted list of threads sleeping on the hardware delay timer.
volatile delay_t gDelayList[MAX_THREAD];

static volatile int32_t gNumOfThread = YSS__CORE_COUNT;           // Total allocated thread/trigger slots.
static volatile threadId_t gRoundRobinThreadNum;                  // Current round-robin cursor in gActivatedThreadList.
static volatile threadId_t gPendingSignalThreadList[MAX_THREAD];  // Priority dispatch list for signaled threads and triggers.
static volatile uint32_t gPendingSignalThreadCount;               // Number of entries currently in gPendingSignalThreadList.
static volatile uint32_t gActivatedThreadCount = YSS__CORE_COUNT; // Number of runnable threads in gActivatedThreadList.
static volatile int32_t gDelayCount;                              // Number of active entries in gDelayList.
static volatile uint32_t gActivatedCoreCount = YSS__CORE_COUNT;   // Number of processor cores currently awake (not in gSleepList).
static volatile bool gSleepFlag[YSS__CORE_COUNT];                 // Per-core flag indicating whether the core is running its sleep thread.

// Compact list of runnable thread IDs cycled by the round-robin scheduler.
static volatile threadId_t gActivatedThreadList[MAX_THREAD] = 
{
	0,
#if YSS__CORE_COUNT >= 2
	1,
#endif
#if YSS__CORE_COUNT >= 3
	2,
#endif
#if YSS__CORE_COUNT >= 4
	3,
#endif
};

static volatile threadId_t gLastThreadNum[YSS__CORE_COUNT];      // Previously executing thread ID per core.
static volatile threadId_t gCurrentThreadNum[YSS__CORE_COUNT] =  // Currently executing thread ID per core.
{
	0,
#if YSS__CORE_COUNT >= 2
	1,
#endif
#if YSS__CORE_COUNT >= 3
	2,
#endif
#if YSS__CORE_COUNT >= 4
	3,
#endif
};

void setDelayTimer(threadId_t id, uint64_t sleepTime);

error_t addSleepThread(uint8_t index, uint32_t stackSize);

/**
 * @details Stops the periodic hardware timer that drives preemptive time-slice ticks
 *          (CNTPS on Cortex-A35 or SysTick on Cortex-M cores).
 */
inline void disableSchedulerTimer(void)
{
#if defined(YSS__CORE_CA35_H_GENERIC)
	// Disable the secure physical generic timer on Cortex-A35.
	raw_write_cntps_ctl_el1(0);
#elif defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
	// Clear the SysTick ENABLE bit on Cortex-M cores.
	SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
#endif
}

/**
 * @details Starts the periodic hardware timer that drives preemptive time-slice ticks
 *          (CNTPS on Cortex-A35 or SysTick on Cortex-M cores).
 */
inline void enableSchedulerTimer(void)
{
#if defined(YSS__CORE_CA35_H_GENERIC)
	// Enable the secure physical generic timer on Cortex-A35.
	raw_write_cntps_ctl_el1(1);
#elif defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
	// Set the SysTick ENABLE bit on Cortex-M cores.
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
#endif
}

/**
 * @details Entry routine for each core's dedicated idle/sleep thread stored in gSleepList.
 *          Dispatched by yss_switchContext() when no runnable user thread is available for the
 *          core (with its local scheduler timer disabled). Repeatedly enters low-power standby
 *          via WFI until an interrupt wakes the core, then yields to re-enter scheduling.
 * @see addSleepThread(), yss_switchContext(), thread::yield()
 */
static void thread_sleep()
{
	while(true)
	{
		// Enter low-power standby until an enabled interrupt or cross-core SGI wakes this core.
		__WFI();

		// Request a context switch so any newly runnable thread is dispatched promptly.
		thread::yield();
	}
}

/**
 * @details Initializes the scheduler's per-core idle/sleep threads by allocating and setting up
 *          one sleep task descriptor in gSleepList for every processor core in the system.
 * @see addSleepThread(), initializeYss()
 */
void initializeScheduler()
{
	// Allocate a dedicated minimum-size sleep thread for each processor core.
	for(uint32_t i = 0; i < YSS__CORE_COUNT; i++)
		addSleepThread(i, MIN_STACK_SIZE);
}

/**
 * @details Allocates an aligned stack buffer and constructs the initial architecture-specific
 *          exception frame (pointing PC/ELR to thread_sleep()) for core @p index in gSleepList.
 *          The sleep thread is marked signal-locked and never inserted into gActivatedThreadList;
 *          yss_switchContext() switches to it directly whenever a core has no runnable thread.
 * @see initializeScheduler(), thread_sleep(), yss_switchContext()
 */
error_t addSleepThread(uint8_t index, uint32_t stackSize)
{
	volatile task_t *thread = &gSleepList[index];
	error_t result;

    // 1. Align stack size to an 8-byte (Cortex-M) or 16-byte (Cortex-A35) boundary and enforce minimum size.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    stackSize = (stackSize + 7) & ~0x7;
#elif defined(YSS__CORE_CA35_H_GENERIC)
    stackSize = (stackSize + 15) & ~0xF;
#endif

    if (stackSize < MIN_STACK_SIZE)
        return error_t::WRONG_SIZE;

    // 2. Enter critical section by capturing interrupt status, disabling interrupts, and acquiring the scheduler lock.
	uintptr_t *stackMem;
	uintptr_t wordCount;
	uintptr_t *sp;

    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    // 3. Validate core index bounds and reject duplicate initialization before allocating stack memory.
    if (index >= YSS__CORE_COUNT)
	{
		result = error_t::INDEX_OVER;
		goto error_handler;
	}

	if (gSleepList[index].allocated)
	{
		result = error_t::IT_ALREADY_HAVE;
		goto error_handler;
	}

    // 4. Allocate the dedicated descending stack buffer for this core's sleep thread.
	stackMem = new uintptr_t[stackSize / sizeof(uintptr_t)];
    if (!stackMem)
    {
#if defined(THREAD_MONITOR)
        debug_printf("Thread creation failed!! Stack allocation failed.");
#endif
		result = error_t::MALLOC_FAILED;
		goto error_handler;
    }

#if (FILL_THREAD_STACK)
    // Pre-fill stack buffer with watermark pattern for high-water analysis.
    memset(stackMem, 0xAA, stackSize);
#endif

    // 5. Construct the initial exception frame at the top of the allocated descending stack.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    wordCount = stackSize >> 2;
#elif defined(YSS__CORE_CA35_H_GENERIC)
    wordCount = stackSize >> 3;
#endif
    sp = (uintptr_t *)stackMem + wordCount;

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    // Ensure 8-byte stack alignment at exception entry point.
    if (((uintptr_t)sp & 0x7) == 0)
        sp--;

    *sp-- = 0x61000000;						// xPSR (Thumb state)
    *sp-- = (uintptr_t)thread_sleep;		// PC (Thread entry function)
    *sp-- = (uintptr_t)(void (*)(void))0;	// LR (Null return address; thread_sleep never returns)
    sp -= 13;								// Skip R12, R3, R2, R1, R0, R11, R10, R9, R8, R7, R6, R5, R4
    *sp = 0xfffffffd;						// EXC_RETURN (Thread mode using PSP)
#elif defined(YSS__CORE_CA35_H_GENERIC)
    // Align initial stack pointer to a 16-byte boundary as required by AArch64 AAPCS.
    if ((uintptr_t)sp & 0xF)
        sp--;
	
	// Reserve 100 64-bit slots matching the Cortex-A35 context save/restore frame layout.
	sp -= 100;
	sp[69] = 0;							// Padding (8-byte alignment slot left by 'str x30, [x0, #-16]!')
	sp[68] = (uintptr_t)0;				// X30 (LR - Link Register; thread_sleep never returns)
	sp[67] = (uint64_t)thread_sleep;	// ELR_EL1 (Thread entry point PC)
	sp[66] = 0x04;						// SPSR_EL1 (PSTATE: EL1t mode with IRQ/FIQ unmasked)
	sp[1] = 0;							// FPCR (Floating-point Control Register)
	sp[0] = 0;							// FPSR (Floating-point Status Register)
#endif

    // 6. Initialize sleep task descriptor metadata (signal-locked and dedicated to core @p index).
    thread->malloc = stackMem;
    thread->size = stackSize;
    thread->sp = sp;
    thread->lockCnt = 0;
    thread->trigger = false;
    thread->entry = (void(*)(void*))thread_sleep;
    thread->var = 0;
    thread->able = true;
    thread->signalLock = true;
	thread->waitingForSignal = false;
	thread->triggerContinueFromSignal = false;
	thread->allocated = true;

	result = error_t::ERROR_NONE;

error_handler :
    // 7. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);

    return result;
}

/**
 * @details Inserts a thread into the active runnable list (gActivatedThreadList) if it is
 *          not already active and capacity permits. Records its position in indexNumber so
 *          later removal can compact the array directly from that index.
 */
inline void insertToActivatedThreadList(threadId_t id)
{
	// Only add the thread if it is currently inactive and the active list is not full.
	if(gThreadList[id].able == false && gActivatedThreadCount < MAX_THREAD)
	{
		gActivatedThreadList[gActivatedThreadCount] = id;
		gThreadList[id].able = true;
		gThreadList[id].indexNumber = gActivatedThreadCount++;
	}
}

/**
 * @details Removes a thread from the active runnable list (gActivatedThreadList) and shifts
 *          trailing entries left by one slot while keeping each shifted thread's indexNumber
 *          synchronized. Marks the removed thread's able flag as false.
 */
inline void removeFromActivatedThreadList(threadId_t id)
{
	if(gThreadList[id].able)
	{
		gActivatedThreadCount--;
		// Compact the active list starting at the removed thread's slot.
		for(uint32_t i = gThreadList[id].indexNumber; i < gActivatedThreadCount; i++)
		{
			gActivatedThreadList[i] = gActivatedThreadList[i + 1];
			gThreadList[gActivatedThreadList[i]].indexNumber = i;		
		}
		gThreadList[id].able = false;
	}
}

/**
 * @details Checks whether the supplied thread ID falls within the valid descriptor table
 *          bounds [0, MAX_THREAD).
 */
static inline bool isValidThreadId(threadId_t id)
{
    return id >= 0 && id < MAX_THREAD;
}

/**
 * @details Checks whether the supplied thread ID is within bounds and currently marks an
 *          allocated scheduler slot.
 */
static inline bool isAllocatedThreadId(threadId_t id)
{
    return id >= 0 &&
           id < MAX_THREAD &&
           gThreadList[id].allocated;
}

/**
 * @details Puts the currently executing thread on processor @p cid into the signal-wait
 *          state. Must be entered with interrupts disabled and the scheduler semaphore held.
 *          Removes the thread from gActivatedThreadList, sets waitingForSignal, releases the
 *          scheduler semaphore, and repeatedly yields until thread::signal() clears
 *          waitingForSignal and re-inserts the thread into the runnable list.
 * @see thread::signal(), thread::waitForSignal(), thread::delayUs()
 */
static inline void sleep(uint32_t cid)
{
	threadId_t id = gCurrentThreadNum[cid];

	// Remove the current thread from round-robin scheduling and mark it as waiting.
	removeFromActivatedThreadList(id);
	gThreadList[id].waitingForSignal = true;

	// Release the scheduler lock before yielding so other cores/ISRs can signal this thread.
	semaphore::unlockSchedule();

	// Keep yielding until a signal clears waitingForSignal and wakes this thread.
	while(gThreadList[id].waitingForSignal)
	{
		thread::yield();
	}
}

#if YSS__CORE_COUNT == 1
namespace semaphore
{
/**
 * @details Single-core stub returning constant core ID 0.
 */
uint32_t getId()
{
	return 0;
}

/**
 * @details Single-core stub; cross-core hardware locking is unnecessary on single-core MCUs,
 *          so this returns core ID 0 immediately.
 */
uint32_t lockSchedule()
{
	return 0;
}

/**
 * @details Single-core no-op counterpart to lockSchedule().
 */
void unlockSchedule()
{

}
}
#endif

namespace thread
{
void terminateThread(void);

/**
 * @details Allocates a scheduler slot and aligned stack buffer, builds the architecture-specific
 *          initial exception frame (preloading R0/X0 with @p var, PC/ELR with @p func, LR/X30 with
 *          terminateThread(), and R8-R12 on Cortex-M), initializes the task descriptor, and inserts
 *          the thread into the active runnable list under a critical section.
 * @see thread::remove(), thread::terminateThread()
 */
threadId_t add(void (*func)(void *), void *var, int32_t stackSize, void *r8, void *r9, void *r10, void *r11, void *r12, bool signalLock)
{
	volatile task_t *thread;
    int32_t id = -1;

    // Reject null entry points immediately.
    if (!func)
        return -1;

    // 1. Align stack size to an 8-byte (Cortex-M) or 16-byte (Cortex-A35) boundary and enforce minimum size.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    stackSize = (stackSize + 7) & ~0x7;
#elif defined(YSS__CORE_CA35_H_GENERIC)
    stackSize = (stackSize + 15) & ~0xF;
#endif

    if (stackSize < MIN_STACK_SIZE)
        return -1;

    // 2. Enter critical section by capturing interrupt status, disabling interrupts, and acquiring the scheduler lock.
	uintptr_t *stackMem;
	uintptr_t wordCount;
	uintptr_t *sp;

    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    // 3. Validate slot capacity and allocate stack buffer.
    if (gNumOfThread >= MAX_THREAD)
		 goto error_handler;

	stackMem = new uintptr_t[stackSize / sizeof(uintptr_t)];
    if (!stackMem)
    {
#if defined(THREAD_MONITOR)
        debug_printf("Thread creation failed!! Stack allocation failed.");
#endif
		 goto error_handler;
    }

#if (FILL_THREAD_STACK)
    // Pre-fill stack buffer with watermark pattern for high-water analysis.
    memset(stackMem, 0xAA, stackSize);
#endif

    // 4. Locate an available scheduler slot (index 0 is reserved for Core 0 main thread).
    for (uint32_t i = 1; i < MAX_THREAD; i++)
    {
        if (!gThreadList[i].allocated)
        {
            id = i;
			thread = &gThreadList[id];
            thread->allocated = true;
            break;
        }
    }

    if (id < 0)
    {
        // Release the allocated stack if no free descriptor slot was found.
        delete[] stackMem;
		goto error_handler;
    }

    // 5. Construct the initial exception frame at the top of the allocated descending stack.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    wordCount = stackSize >> 2;
#elif defined(YSS__CORE_CA35_H_GENERIC)
    wordCount = stackSize >> 3;
#endif
    sp = (uintptr_t *)stackMem + wordCount;

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    // Ensure 8-byte stack alignment at exception entry point.
    if (((uintptr_t)sp & 0x7) == 0)
        sp--;

    *sp-- = 0x61000000;                                     // xPSR (Thumb state)
    *sp-- = (uintptr_t)func;                                 // PC (Thread entry function)
    *sp-- = (uintptr_t)(void (*)(void))terminateThread;      // LR (Return stub upon thread completion)
    *sp-- = (uintptr_t)r12;                                  // R12
    sp -= 3;                                                // Skip R3, R2, R1
    *sp-- = (uintptr_t)var;                                  // R0 (Parameter)
    *sp-- = (uintptr_t)r11;                                  // R11
    *sp-- = (uintptr_t)r10;                                  // R10
    *sp-- = (uintptr_t)r9;                                   // R9
    *sp-- = (uintptr_t)r8;                                   // R8
    sp -= 4;                                                // Skip R7-R4
    *sp = 0xfffffffd;                                       // EXC_RETURN (Thread mode using PSP)
#elif defined(YSS__CORE_CA35_H_GENERIC)
    // Align initial stack pointer to a 16-byte boundary as required by AArch64 AAPCS.
    if ((uintptr_t)sp & 0xF)
        sp--;
	
	// Reserve 100 64-bit slots matching the Cortex-A35 context save/restore frame layout.
	sp -= 100;
	sp[98] = (uintptr_t )var;                             // X0 (First argument passed to the thread entry function)
	sp[69] = 0;                                           // Padding (8-byte alignment slot left by 'str x30, [x0, #-16]!')
	sp[68] = (uintptr_t)(void (*)(void))terminateThread;  // X30 (LR - Link Register)
	sp[67] = (uint64_t)func;                              // ELR_EL1 (Thread entry point PC)
	sp[66] = 0x04;                                        // SPSR_EL1 (PSTATE: EL1t mode with IRQ/FIQ unmasked)
	sp[1] = 0;                                            // FPCR (Floating-point Control Register)
	sp[0] = 0;                                            // FPSR (Floating-point Status Register)
#endif

    // 6. Initialize task descriptor metadata.
    thread->malloc = stackMem;
    thread->size = stackSize;
    thread->sp = sp;
    thread->lockCnt = 0;
    thread->trigger = false;
    thread->entry = func;
    thread->var = var;
    thread->able = false;
    thread->signalLock = signalLock;
	thread->waitingForSignal = false;
	thread->triggerContinueFromSignal = false;

    // 7. Insert the new thread into the active runnable list and increment total thread count.
    insertToActivatedThreadList(id);
    gNumOfThread++;

error_handler :
    // 8. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);

    return id;
}

/**
 * @details Delegates to the full thread::add() overload with initial R8-R12 registers zeroed.
 */
threadId_t add(void (*func)(void *var), void *var, int32_t stackSize, bool signalLock)
{
	return add(func, var, stackSize, 0, 0, 0, 0, 0, signalLock);
}

/**
 * @details Casts the parameterless entry function to void(*)(void*) and delegates to thread::add()
 *          with a null parameter pointer.
 */
threadId_t add(void (*func)(void), int32_t stackSize, bool signalLock)
{
	return add((void (*)(void *))func, 0, stackSize, signalLock);
}

/**
 * @details Casts the parameterless entry function to void(*)(void*) and delegates to the
 *          register-preloading thread::add() overload with a null parameter pointer.
 */
threadId_t add(void (*func)(void), int32_t stackSize, void *r8, void *r9, void *r10, void *r11, void *r12, bool signalLock)
{
	return add((void (*)(void *))func, 0, stackSize, r8, r9, r10, r11, r12, signalLock);
}

/**
 * @details Safely removes a thread from scheduling and frees its stack memory:
 *          1. Validates the thread ID and rejects self-removal or core-active slots.
 *          2. Yields until the target thread's protection count (lockCnt) drops to zero.
 *          3. Removes the thread from gActivatedThreadList, gPendingSignalThreadList, and
 *             (when YSS_DELAY_TIMER is defined) gDelayList, rescheduling the delay timer
 *             if the head entry was purged.
 *          4. Frees the heap stack buffer, resets descriptor fields, and clears @p id to 0.
 * @see thread::add(), thread::protect(), thread::unprotect(), thread::terminateThread()
 */
void remove(threadId_t &id)
{
	// 1. Enter critical section by capturing interrupt status, disabling interrupts, and acquiring the scheduler lock.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();
	uint32_t cid = semaphore::lockSchedule();
	task_t *thread = &gThreadList[id];

	if (!isAllocatedThreadId(id))
		goto error_handler;

	// 2. A thread cannot remove itself via remove() (use terminateThread() instead), and invalid IDs are rejected.
	if (id == gCurrentThreadNum[0]
#if YSS__CORE_COUNT >= 2
		|| id == gCurrentThreadNum[1]
#endif
#if YSS__CORE_COUNT >= 3
		|| id == gCurrentThreadNum[2]
#endif
#if YSS__CORE_COUNT >= 4
		|| id == gCurrentThreadNum[3]
#endif
		|| id <= 0)
	{
		goto error_handler;
	}

	// 3. Wait until the thread's protection count drops to zero before proceeding.
	while (thread->lockCnt > 0)
	{
		semaphore::unlockSchedule();
		yield();
		cid = semaphore::lockSchedule();
	}

	if (thread->allocated)
	{
		// 4. Remove from active scheduling and mark as inactive.
		removeFromActivatedThreadList(id);
		thread->allocated = false;
		thread->signalLock = true;

		// 5. Purge any pending signal entries for this thread to prevent Use-After-Free in PendSV.
		for (uint32_t i = 0; i < gPendingSignalThreadCount; i++)
		{
			if (gPendingSignalThreadList[i] == id)
			{
				for (uint32_t j = i; j < gPendingSignalThreadCount - 1; j++)
					gPendingSignalThreadList[j] = gPendingSignalThreadList[j + 1];
				gPendingSignalThreadCount--;
				gPendingSignalThreadList[gPendingSignalThreadCount] = 0;
				break;
			}
		}

#if defined(YSS_DELAY_TIMER)
		// Purge any remaining entry in the delay queue and reschedule the timer if the earliest deadline changed.
		for (uint32_t i = 0; i < gDelayCount; i++)
		{
			if (gDelayList[i].id == id)
			{
				gDelayCount--;
				for (uint32_t j = i; j < gDelayCount; j++)
				{
					gDelayList[j].endtime = gDelayList[j + 1].endtime;
					gDelayList[j].id = gDelayList[j + 1].id;
				}

				if (i == 0 && gDelayCount > 0)
				{
					uint64_t curTime = runtime::getUsec();
					// Re-arm the delay timer if more than 1 ms remains; otherwise wake immediately.
					if (gDelayList[0].endtime > curTime + 1000)
						setDelayTimer(gDelayList[0].id, gDelayList[0].endtime - curTime - 1000);
					else
						signal(gDelayList[0].id, false);
				}
				break;
			}
		}
#endif

		// 6. Free the allocated stack memory and reset task descriptor fields.
		delete[] thread->malloc;
		thread->malloc = nullptr;
		thread->sp = nullptr;
		thread->size = 0;
		gNumOfThread--;
	}

	// 7. Invalidate the caller's thread ID reference.
	id = 0;

	// 8. Release the scheduler lock and restore the previous interrupt state.
error_handler :
	semaphore::unlockSchedule();
	__setCoreInterruptStatus(primask);
}

/**
 * @details Looks up and returns the thread ID currently running on the calling processor core.
 */
threadId_t getCurrentThreadId(void)
{
	return gCurrentThreadNum[semaphore::getId()];
}

/**
 * @details Atomically increments lockCnt for the calling thread under an IRQ and scheduler
 *          critical section so concurrent thread::remove() calls wait until unprotect() is
 *          invoked a matching number of times.
 * @see thread::unprotect(), thread::remove()
 */
void protect(void)
{
    // 1. Capture current interrupt state and enter critical section.
    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    // 2. Atomically increment the protection count for the currently running thread.
    gThreadList[gCurrentThreadNum[cid]].lockCnt++;

    // 3. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);
}

/**
 * @details Atomically decrements lockCnt (clamped at 0) for the calling thread. When the
 *          count reaches zero, invokes yield() after releasing locks so any thread blocked in
 *          thread::remove() can proceed promptly.
 * @see thread::protect(), thread::remove()
 */
void unprotect(void)
{
    // 1. Capture current interrupt state and enter critical section.
    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    // 2. Atomically decrement the protection count, preventing negative underflow.
    if (gThreadList[gCurrentThreadNum[cid]].lockCnt > 0)
        gThreadList[gCurrentThreadNum[cid]].lockCnt--;

    bool isUnprotected = (gThreadList[gCurrentThreadNum[cid]].lockCnt == 0);

    // 3. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);

    // 4. If fully unprotected, yield to let any waiting remove() call proceed.
    if (isUnprotected)
        yield();
}

/**
 * @details Placed in the LR/X30 slot of a newly created thread's exception frame so it runs
 *          automatically if the thread's entry function returns. Frees the thread's heap stack,
 *          disables signaling, removes it from the active list, marks the slot unallocated,
 *          decrements gNumOfThread, and yields to PendSV/SGI to switch to the next runnable thread.
 * @see thread::add()
 */
void terminateThread(void)
{
	__disable_irq();
	uint32_t cid = semaphore::lockSchedule();

	// Release the current thread's stack before requesting a context switch.
	// This is intentional: PendSV must perform the final context save using the
	// current stack pointer before switching to another thread. yss guarantees that this
	// stack cannot be reallocated during this transition, so the memory remains
	// available until PendSV completes the context save.
	delete[] gThreadList[gCurrentThreadNum[cid]].malloc;
	gThreadList[gCurrentThreadNum[cid]].signalLock = true;
	removeFromActivatedThreadList(gCurrentThreadNum[cid]);
	gThreadList[gCurrentThreadNum[cid]].allocated = false;
	gNumOfThread--;

	semaphore::unlockSchedule();

	// Yield to let PendSV select the next runnable thread.
	thread::yield();
}

/**
 * @details Converts the millisecond duration to microseconds and delegates to delayUs().
 * @see thread::delayUs()
 */
void delay(uint32_t delayTime)
{
	delayUs(delayTime * 1000);
}

/**
 * @details Delays the calling thread until the microsecond deadline @c runtime::getUsec()+delayTime
 *          is reached. When YSS_DELAY_TIMER is configured and @p delayTime > 500 us (and, on
 *          Cortex-A35, when extra runnable threads exist), inserts the thread into the sorted
 *          gDelayList, programs the hardware delay timer 500 us ahead of the deadline, and calls
 *          sleep() so the core can switch to another thread or its dedicated sleep thread; upon
 *          waking, removes its delay entry, reschedules the next earliest deadline, and finishes
 *          the remaining sub-millisecond window via yielding. Without YSS_DELAY_TIMER, repeatedly
 *          yields until the deadline expires.
 * @see thread::delay(), sleep(), setDelayTimer()
 */
void delayUs(uint32_t delayTime)
{
#if defined(YSS_DELAY_TIMER)
	// Capture interrupt state and lock the scheduler while manipulating gDelayList.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();
	uint32_t cid = semaphore::lockSchedule();
	volatile task_t *thread = &gThreadList[gCurrentThreadNum[cid]];

	// Compute the absolute wake-up deadline in microseconds.
	uint64_t curTime = runtime::getUsec();
	uint64_t endTime = curTime + delayTime;
#if defined(YSS__CORE_CA35_H_GENERIC)
	if(gActivatedThreadCount > YSS__CORE_COUNT  && gDelayCount < MAX_THREAD && delayTime > 500)
#else
	if(gDelayCount < MAX_THREAD && delayTime > 500)
#endif
	{
		int32_t index;

		// Find the sorted insertion index so gDelayList remains ordered by earliest endtime.
		for(index = 0; index < gDelayCount; index++)
		{
			if(gDelayList[index].endtime > endTime)
				break;		
		}

		// Shift later deadlines right by one slot to make room at index.
		for(int32_t i = gDelayCount; index < i; i--)
		{
			gDelayList[i].endtime = gDelayList[i - 1].endtime;
			gDelayList[i].id = gDelayList[i - 1].id;
		}

		// Store this thread's deadline and ID in the delay queue.
		gDelayList[index].endtime = endTime;
		gDelayList[index].id = gCurrentThreadNum[cid];

		gDelayCount++;

		// Clear any stale pending-signal latch before sleeping.
		thread->waitingForSignalPendingFlag = false;

		// If this thread now has the earliest deadline, arm the hardware delay timer 500 us early.
		if(index == 0)
		{
			setDelayTimer(gCurrentThreadNum[cid], endTime - curTime - 500);
		}

		// Suspend this thread until the delay timer ISR (or another signal) wakes it.
		sleep(cid);

		// Re-enter critical section to remove this thread from gDelayList.
		__disable_irq();
		cid = semaphore::lockSchedule();

		for(index = 0; index < gDelayCount; index++)
		{
			if(gCurrentThreadNum[cid] == gDelayList[index].id)
				break;
		}

	    gDelayCount--;
		if(index < gDelayCount)
		{
			// Compact trailing entries after removing this thread's slot.
		    for(int32_t i = index; i < gDelayCount; i++)
			{
				gDelayList[i].endtime = gDelayList[i + 1].endtime;
				gDelayList[i].id = gDelayList[i + 1].id;
			}

			// If the head entry was removed, reprogram the hardware delay timer for the next thread.
		    if(index == 0 && gDelayCount > 0)
		    {
		        curTime = runtime::getUsec();
		        if(gDelayList[0].endtime > curTime + 1000)
		        {
		            setDelayTimer(gDelayList[0].id, gDelayList[0].endtime - curTime - 500);
		        }
		        else
		        {
		            // Next deadline is already imminent or overdue; wake it immediately.
		            signal(gDelayList[0].id, false);
		        }
		    }
		}
	}
	
	semaphore::unlockSchedule();
	__setCoreInterruptStatus(primask);

	// Spin-yield for the remaining sub-millisecond window (or full delay if hardware sleep was skipped).
	while (1)
	{
		// Return as soon as the current time meets or exceeds the deadline.
		if (runtime::getUsec() >= endTime)
			return;

		// Yield the CPU so other threads can execute during the delay.
		thread::yield();
	}
#else
	// Compute the absolute wake-up time in microseconds.
	uint64_t endTime = runtime::getUsec() + delayTime;

	while (1)
	{
		// Return as soon as the current time meets or exceeds the deadline.
		if (runtime::getUsec() >= endTime)
			return;

		// Yield the CPU so other threads can execute during the delay.
		thread::yield();
	}
#endif
}

/**
 * @details Clears waitingForSignalPendingFlag on the calling thread under a critical section
 *          so a subsequent waitForSignal() call will not return prematurely due to an earlier
 *          unconsumed signal.
 * @see thread::waitForSignal(), thread::signal()
 */
void resetWaitingSignalPendingFlag(void)
{
	uint32_t cid = semaphore::lockSchedule();
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();
	task_t *thread = &gThreadList[gCurrentThreadNum[cid]];
	
	// Discard any latched signal flag for the current thread.
	thread->waitingForSignalPendingFlag = false;

	__setCoreInterruptStatus(primask);
	semaphore::unlockSchedule();		
}

/**
 * @details Blocks the calling thread until thread::signal() wakes it or @p timeout milliseconds
 *          elapse. If a signal was already latched in waitingForSignalPendingFlag, consumes the
 *          flag and returns immediately. Otherwise inserts the timeout deadline into gDelayList,
 *          sleeps via sleep() (allowing the core to run another thread or its dedicated sleep
 *          thread), and cleans up the delay entry upon wake-up; if the delay list is full (or
 *          sleep is skipped on Cortex-A35), spins waiting for the pending flag.
 * @see thread::signal(), thread::resetWaitingSignalPendingFlag(), sleep()
 */
void waitForSignal(uint32_t timeout)
{
	// Zero timeout returns immediately without blocking.
	if(timeout == 0)
		return;

	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();
	uint32_t cid = semaphore::lockSchedule();
	volatile task_t *thread = &gThreadList[gCurrentThreadNum[cid]];

	// Consume an already-pending signal without entering sleep.
	if(thread->waitingForSignalPendingFlag)
	{
		thread->waitingForSignalPendingFlag = false;
		__setCoreInterruptStatus(primask);
		semaphore::unlockSchedule();
		return;
	}

	// Calculate the timeout deadline in microseconds.
	uint64_t curTime = runtime::getUsec();
	uint64_t endTime = curTime + timeout * 1000;

#if defined(YSS__CORE_CA35_H_GENERIC)
	if(gActivatedThreadCount > YSS__CORE_COUNT && gDelayCount < MAX_THREAD)
#else
	if(gDelayCount < MAX_THREAD)
#endif
	{
		int32_t index;

		// Locate the sorted insertion position in gDelayList.
		for(index = 0; index < gDelayCount; index++)
		{
			if(gDelayList[index].endtime > endTime)
				break;		
		}

		// Shift later entries right by one slot.
		for(int32_t i = gDelayCount; index < i; i--)
		{
			gDelayList[i].endtime = gDelayList[i - 1].endtime;
			gDelayList[i].id = gDelayList[i - 1].id;
		}

		// Register this thread's timeout deadline.
		gDelayList[index].endtime = endTime;
		gDelayList[index].id = gCurrentThreadNum[cid];

		gDelayCount++;

		// Arm the hardware delay timer if this entry is now the earliest deadline.
		if(index == 0)
		{
			setDelayTimer(gCurrentThreadNum[cid], endTime - curTime - 500);
		}

		// Sleep until signaled externally or by the delay timer ISR.
		sleep(cid);

		// Re-lock scheduler to purge this thread's timeout entry from gDelayList.
		__disable_irq();
		cid = semaphore::lockSchedule();

		for(index = 0; index < gDelayCount; index++)
		{
			if(gCurrentThreadNum[cid] == gDelayList[index].id)
				break;
		}

	    gDelayCount--;
		if(index < gDelayCount)
		{
			// Compact remaining delay entries.
		    for(int32_t i = index; i < gDelayCount; i++)
			{
				gDelayList[i].endtime = gDelayList[i + 1].endtime;
				gDelayList[i].id = gDelayList[i + 1].id;
			}

			// Re-arm the hardware delay timer for the new earliest entry if the head was removed.
		    if(index == 0 && gDelayCount > 0)
		    {
		        curTime = runtime::getUsec();
		        if(gDelayList[0].endtime > curTime + 1000)
		        {
		            setDelayTimer(gDelayList[0].id, gDelayList[0].endtime - curTime - 500);
		        }
		        else
		        {
		            signal(gDelayList[0].id, false);
		        }
		    }
		}
	
		semaphore::unlockSchedule();
	}
	else
	{
		// No other thread can run or delay list is full; re-enable IRQs and wait for the latch.
		thread->waitingForSignal = false;
		semaphore::unlockSchedule();
		__enable_irq();

		while(!thread->waitingForSignalPendingFlag);
	}

	__setCoreInterruptStatus(primask);
}

/**
 * @details Wakes a sleeping thread and schedules it with priority in the pending dispatch queue:
 *          1. Optionally disables interrupts and locks the scheduler semaphore when @p lock is true.
 *          2. Validates that @p id is allocated, not running on another core, and not signal-locked.
 *          3. If the target is not currently waiting in sleep(), latches waitingForSignalPendingFlag
 *             so its next waitForSignal() call returns immediately.
 *          4. Re-inserts the target into gActivatedThreadList, marks triggerContinueFromSignal if it
 *             is a trigger resuming mid-execution, clears waitingForSignal, and enqueues @p id at the
 *             tail of gPendingSignalThreadList (moving any existing entry to the tail).
 *          5. Requests a context switch via PendSV (Cortex-M) or SGI0 (Cortex-A35).
 * @see thread::waitForSignal(), thread::resetWaitingSignalPendingFlag(), yss_switchContext()
 */
void signal(threadId_t id, bool lock)
{	
    // 1. Capture current interrupt state and enter critical section if requested.
    uint32_t primask;
	uint32_t cid;

	if(lock)
	{
		primask = __getCoreInterruptStatus();
	    __disable_irq();
		cid = semaphore::lockSchedule();
	}
	else
	{
		cid = semaphore::getId();
	}

	volatile task_t *thread = &gThreadList[id];

	// Reject unallocated IDs or threads currently executing on another processor core.
	switch(cid)
	{
	case 0 :
	    if (!isAllocatedThreadId(id)
#if YSS__CORE_COUNT >= 2
		 || id == gCurrentThreadNum[1]
#endif
#if YSS__CORE_COUNT >= 3
		 || id == gCurrentThreadNum[2]
#endif
#if YSS__CORE_COUNT >= 4
		 || id == gCurrentThreadNum[3]
#endif
		)
			goto error_handler;
		break;

	case 1 :
	    if (!isAllocatedThreadId(id)
#if YSS__CORE_COUNT >= 2
		 || id == gCurrentThreadNum[0]
#endif
#if YSS__CORE_COUNT >= 3
		 || id == gCurrentThreadNum[2]
#endif
#if YSS__CORE_COUNT >= 4
		 || id == gCurrentThreadNum[3]
#endif
		)
			goto error_handler;
		break;

	case 2 :
	    if (!isAllocatedThreadId(id)
#if YSS__CORE_COUNT >= 2
		 || id == gCurrentThreadNum[0]
#endif
#if YSS__CORE_COUNT >= 3
		 || id == gCurrentThreadNum[1]
#endif
#if YSS__CORE_COUNT >= 4
		 || id == gCurrentThreadNum[3]
#endif
		)
			goto error_handler;
		break;

	case 3 :
	    if (!isAllocatedThreadId(id)
#if YSS__CORE_COUNT >= 2
		 || id == gCurrentThreadNum[0]
#endif
#if YSS__CORE_COUNT >= 3
		 || id == gCurrentThreadNum[1]
#endif
#if YSS__CORE_COUNT >= 4
		 || id == gCurrentThreadNum[2]
#endif
		)
			goto error_handler;
		break;
	}

    // 2. Reject invalid IDs or threads that explicitly disallow signaling.
    if (id < 0 || thread->signalLock)
		goto error_handler;

	// If the target is not currently sleeping, latch the signal for its upcoming waitForSignal().
	if(thread->waitingForSignal == false)
	{
		thread->waitingForSignalPendingFlag = true;
		goto error_handler;
	}

    // 3. Guard against pending dispatch queue overflow.
    if (gPendingSignalThreadCount >= MAX_THREAD)
		goto error_handler;

	if(thread->able)
	{
		// Thread is already active in the runnable list; nothing more to enqueue.
		goto error_handler;
	}
	else
	{
	    // 4. Re-insert the target thread into the active runnable list and clear its wait flag.
	    insertToActivatedThreadList(id);
		if(thread->trigger)
			// Tell yss_switchContext() to resume this trigger's saved stack rather than rebuilding it.
			thread->triggerContinueFromSignal = true;

		thread->waitingForSignal = false;

	    // 5. Check if the thread is already in the pending dispatch queue; if so, move it to the tail.
	    for (uint32_t i = 0; i < gPendingSignalThreadCount; i++)
	    {
	        if (gPendingSignalThreadList[i] == id)
	        {
	            uint32_t count = gPendingSignalThreadCount - 1;
	            for (uint32_t j = i; j < count; j++)
	                gPendingSignalThreadList[j] = gPendingSignalThreadList[j + 1];

	            gPendingSignalThreadList[count] = id;

	            goto finish;
	        }
	    }

	    // 6. Enqueue the thread into the pending signal list for prioritized dispatch in PendSV.
	    gPendingSignalThreadList[gPendingSignalThreadCount++] = id;
	}


finish:
    // 7. Request a context switch to immediately schedule the signaled thread.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
#elif defined(YSS__CORE_CA35_H_GENERIC)
	GIC_SendSGI((IRQn_Type)0, 0, 2);
#endif

    // 8. Release the scheduler lock and restore the previous interrupt state if locked here.
error_handler :
	if(lock)
	{
		semaphore::unlockSchedule();
	    __setCoreInterruptStatus(primask);
	}
}

/**
 * @details Saves the current interrupt mask, temporarily enables interrupts, triggers a
 *          context switch via SCB_ICSR_PENDSVSET (Cortex-M) or GIC SGI0 (Cortex-A35),
 *          and restores the original interrupt mask once execution returns to this thread.
 * @see PendSV_Handler(), yss_switchContext()
 */
void yield(void)
{
    // Save caller's interrupt mask so PendSV/SGI can execute even if invoked with IRQs masked.
    uint32_t primask = __getCoreInterruptStatus();

	__enable_irq();
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
	// Pend the lowest-priority PendSV exception to perform a context switch.
	SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
#elif defined(YSS__CORE_CA35_H_GENERIC)
	// Send Software Generated Interrupt 0 to self to trigger a context switch on Cortex-A35.
	GIC_SendSGI((IRQn_Type)0, 0, 2);
#endif

	// Restore the caller's original interrupt mask after resuming.
	__setCoreInterruptStatus(primask);
}
}

namespace trigger
{
void disable(void);

/**
 * @details Reserves a scheduler slot and allocates an aligned stack buffer for a one-shot
 *          trigger task. Unlike thread::add(), the trigger starts dormant (able = false) and
 *          its exception frame is not initialized until dispatched via trigger::run() and
 *          prepareStack().
 * @see trigger::run(), trigger::remove(), trigger::prepareStack()
 */
triggerId_t add(void (*func)(void *), void *var, int32_t stackSize)
{
	volatile task_t *thread;
    int32_t id = -1;

    // Reject null entry points immediately.
    if (!func)
        return id;

    // 1. Align stack size to an 8-byte (Cortex-M) or 16-byte (Cortex-A35) boundary and enforce minimum size.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    stackSize = (stackSize + 7) & ~0x7;
#elif defined(YSS__CORE_CA35_H_GENERIC)
    stackSize = (stackSize + 15) & ~0xF;
#endif
    if (stackSize < MIN_STACK_SIZE)
        return id;

    // 2. Pre-allocate stack buffer outside the critical section.
    uintptr_t *stackMem = new uintptr_t[stackSize / sizeof(uintptr_t)];
    if (!stackMem)
        return id;

#if (FILL_THREAD_STACK)
    // Pre-fill stack buffer with watermark pattern for diagnostic analysis.
    memset(stackMem, 0xAA, stackSize);
#endif

    // 3. Enter critical section by capturing interrupt status, disabling interrupts, and acquiring the scheduler lock.
    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    // 4. Validate slot capacity and locate an available scheduler slot.
    if (gNumOfThread >= MAX_THREAD)
		goto error_handler;

    for (uint32_t i = 1; i < MAX_THREAD; i++)
    {
        if (!gThreadList[i].allocated)
        {
            id = i;
			thread = &gThreadList[id];
            thread->allocated = true;
            break;
        }
    }

    if (id < 0)
    {
        // Free the pre-allocated stack buffer if no scheduler slot was available.
        delete[] stackMem;
		goto error_handler;
    }

    // 5. Initialize trigger task descriptor metadata.
    // The initial exception frame is constructed on demand inside prepareStack() when dispatched.
    thread->malloc = stackMem;
    thread->size = stackSize;
    thread->sp = nullptr;
    thread->var = var;
    thread->lockCnt = 0;
    thread->trigger = true;
    thread->entry = func;
    thread->able = false;
    thread->signalLock = false;
	thread->waitingForSignal = false;
	thread->waitingForSignalPendingFlag = false;
	thread->triggerContinueFromSignal = false;

    gNumOfThread++;

error_handler :
    // 6. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);

    return id;
}

/**
 * @details Casts the parameterless entry function to void(*)(void*) and delegates to
 *          trigger::add() with a null argument pointer.
 */
triggerId_t add(void (*func)(void), int32_t  stackSize)
{
	return add((void (*)(void *))func, 0, stackSize);
}

/**
 * @details Removes a trigger slot from scheduling and frees its stack memory:
 *          1. Validates the trigger ID and rejects self-removal or active-core slots.
 *          2. Waits via thread::yield() until lockCnt drops to zero.
 *          3. Removes the slot from gActivatedThreadList, gPendingSignalThreadList, and
 *             gDelayList (when YSS_DELAY_TIMER is enabled), frees the stack, clamps the
 *             round-robin cursor, and sets @p id to -1.
 * @see trigger::add(), trigger::protect(), trigger::unprotect()
 */
void remove(triggerId_t &id)
{
    // 1. Enter critical section by capturing interrupt status, disabling interrupts, and acquiring the scheduler lock.
    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();
	volatile task_t *thread = &gThreadList[id];

    if (!isAllocatedThreadId(id))
		goto error_handler;

    // 2. A running trigger cannot remove itself directly, and invalid IDs are rejected.
    if (id == gCurrentThreadNum[0]
#if YSS__CORE_COUNT >= 2
		|| id == gCurrentThreadNum[1]
#endif	
#if YSS__CORE_COUNT >= 3
		|| id == gCurrentThreadNum[2]
#endif	
#if YSS__CORE_COUNT >= 4
		|| id == gCurrentThreadNum[3]
#endif	
		|| id <= 0)
		goto error_handler;

    // 3. Wait until the trigger's protection count drops to zero before proceeding.
    while (thread->lockCnt > 0)
    {
		semaphore::unlockSchedule();
        thread::yield();
		cid = semaphore::lockSchedule();
    }
	
    if (thread->allocated)
    {
        // 4. Remove from active scheduling and mark as inactive.
        removeFromActivatedThreadList(id);
        thread->allocated = false;
        thread->signalLock = true;
        thread->trigger = false;

        // 5. Purge any pending trigger entries for this ID to prevent Use-After-Free in PendSV.
        for (uint32_t i = 0; i < gPendingSignalThreadCount; i++)
        {
            if (gPendingSignalThreadList[i] == id)
            {
                for (uint32_t j = i; j < gPendingSignalThreadCount - 1; j++)
                    gPendingSignalThreadList[j] = gPendingSignalThreadList[j + 1];
                gPendingSignalThreadCount--;
                gPendingSignalThreadList[gPendingSignalThreadCount] = 0;
                break;
            }
        }

#if defined(YSS_DELAY_TIMER)
        // Purge any remaining entry in the delay queue and reschedule the timer if needed.
		for (uint32_t i = 0; i < gDelayCount; i++)
		{
			if (gDelayList[i].id == id)
			{
				gDelayCount--;
				for (uint32_t j = i; j < gDelayCount; j++)
				{
					gDelayList[j].endtime = gDelayList[j + 1].endtime;
					gDelayList[j].id = gDelayList[j + 1].id;
				}

				if (i == 0 && gDelayCount > 0)
				{
					uint64_t curTime = runtime::getUsec();
					// Re-arm the hardware delay timer or signal immediately if the next deadline is imminent.
					if (gDelayList[0].endtime > curTime + 1000)
						setDelayTimer(gDelayList[0].id, gDelayList[0].endtime - curTime - 1000);
					else
						thread::signal(gDelayList[0].id, false);
				}
				break;
			}
		}
#endif

        // 6. Free the allocated stack memory and reset task descriptor fields.
        delete[] thread->malloc;
        thread->malloc = nullptr;
        thread->sp = nullptr;
        thread->size = 0;
        gNumOfThread--;

        // 7. Ensure the round-robin index stays within valid active thread bounds.
        if (gRoundRobinThreadNum >= gActivatedThreadCount)
            gRoundRobinThreadNum = 0;
    }

    // 8. Invalidate the caller's trigger ID reference.
    id = -1;

error_handler :
    // 9. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);
}

/**
 * @details Reconstructs a fresh initial exception frame at the top of a trigger's stack buffer
 *          immediately before dispatch so the trigger always begins executing from its entry
 *          function with LR/X30 pointing to trigger::disable(). Resets signal-wait flags.
 * @see yss_switchContext(), trigger::run(), trigger::disable()
 */
static inline void prepareStack(triggerId_t id)
{
	volatile task_t *thread = &gThreadList[id];

    // Reconstruct the initial exception frame on the trigger's pre-allocated stack buffer.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    uintptr_t stackSize = thread->size >> 2;
#elif defined(YSS__CORE_CA35_H_GENERIC)
    uintptr_t stackSize = thread->size >> 3;
#endif
    uintptr_t *sp = (uintptr_t *)thread->malloc + stackSize;

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    // Ensure 8-byte stack alignment at exception entry point.
    if (((uintptr_t)sp & 0x7) == 0)
        sp--;

    *sp-- = 0x61000000;                              // xPSR (Thumb state)
    *sp-- = (uintptr_t)thread->entry;                // PC (Trigger entry function)
    *sp-- = (uintptr_t)(void (*)(void))disable;      // LR (Return stub that puts trigger into dormant state)
    sp -= 4;                                         // Skip hardware-saved R12, R3, R2, R1
    *sp-- = (uintptr_t)thread->var;                  // R0 (Parameter passed to trigger)
    sp -= 8;                                         // Skip callee-saved R11-R4
    *sp = 0xfffffffd;                                // EXC_RETURN (Return to Thread mode using PSP)
#elif defined(YSS__CORE_CA35_H_GENERIC)
    // Align stack pointer to a 16-byte boundary per AArch64 ABI.
    if ((uintptr_t)sp & 0xF)
        sp--;
	
	// Reserve 100 64-bit slots matching the Cortex-A35 context frame layout.
	sp -= 100;
	sp[98] = (uintptr_t )thread->var;                // X0 (First argument passed to the trigger entry function)
    sp[69] = 0;                                      // Padding (8-byte alignment slot left by 'str x30, [x0, #-16]!')
    sp[68] = (uintptr_t)(void (*)(void))disable;     // X30 (LR - Link Register)
    sp[67] = (uintptr_t)thread->entry;               // ELR_EL1 (Trigger entry point PC)
    sp[66] = 0x04;                                   // SPSR_EL1 (PSTATE: EL1t mode with IRQ/FIQ unmasked)
    sp[1] = 0;                                       // FPCR (Floating-point Control Register)
    sp[0] = 0;                                       // FPSR (Floating-point Status Register)
#endif

    // Commit rebuilt stack pointer and clear transient signal-wait flags.
    thread->sp = sp;
	thread->waitingForSignal = false;
	thread->waitingForSignalPendingFlag = false;
	thread->triggerContinueFromSignal = false;
}

/**
 * @details Activates a dormant trigger for one-shot execution by inserting it into
 *          gActivatedThreadList, pushing its ID onto gPendingSignalThreadList, and pending
 *          a context switch (PendSV or SGI0). Ignores requests if the ID is invalid, already
 *          active, waiting on a signal, or already queued.
 * @see trigger::add(), trigger::prepareStack(), yss_switchContext()
 */
void run(triggerId_t id)
{
	volatile task_t *thread = &gThreadList[id];

    // 1. Capture current interrupt state and enter critical section.
    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    if (!isAllocatedThreadId(id))
        goto error_handler;

    // 2. Reject tasks that are not configured as triggers or are already active/sleeping.
    if (!thread->trigger || thread->able || thread->waitingForSignal || gPendingSignalThreadCount >= MAX_THREAD)
        goto error_handler;

    // 3. Prevent duplicate enqueueing if the trigger ID is already pending.
    for (uint32_t i = 0; i < gPendingSignalThreadCount; i++)
    {
        if (gPendingSignalThreadList[i] == id)
	        goto error_handler;
    }


    // 4. Mark the trigger as active and push it into the pending dispatch queue.
    insertToActivatedThreadList(id);
    gPendingSignalThreadList[gPendingSignalThreadCount++] = id;

    // 5. Request a context switch to dispatch the trigger.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
    SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
#elif defined(YSS__CORE_CA35_H_GENERIC)
	GIC_SendSGI((IRQn_Type)0, 0, 2);
#endif

error_handler :
    // 6. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);
}

/**
 * @details Placed in the LR/X30 slot of a trigger's exception frame by prepareStack() so that
 *          it runs automatically when the trigger entry function returns. Loops indefinitely,
 *          clearing signal-wait state, removing the trigger from gActivatedThreadList, and
 *          yielding until the next trigger::run() rebuilds its stack frame. Looping guarantees
 *          dormancy even if PendSV is delayed (for example, when triggered from an ISR).
 * @see trigger::prepareStack(), trigger::run()
 */
void disable(void)
{
	uint32_t cid = semaphore::lockSchedule();
	__disable_irq();

	volatile task_t *thread = &gThreadList[gCurrentThreadNum[cid]];

	// Keep this trigger dormant until it is explicitly re-triggered.
	// Repeating the removal inside a loop handles delayed PendSV switches safely.
	while(1)
	{
		thread->waitingForSignal = false;
		thread->waitingForSignalPendingFlag = false;
		thread->triggerContinueFromSignal = false;

		removeFromActivatedThreadList(gCurrentThreadNum[cid]);

		semaphore::unlockSchedule();
		thread::yield();
		cid = semaphore::lockSchedule();
	}
}

/**
 * @details Atomically increments lockCnt for the currently executing trigger task under an
 *          IRQ and scheduler critical section so trigger::remove() waits until unprotect()
 *          releases all nested protections.
 * @see trigger::unprotect(), trigger::remove()
 */
void protect(void)
{
    // 1. Capture current interrupt state and enter critical section.
    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    // 2. Atomically increment the protection count for the current trigger task.
    gThreadList[gCurrentThreadNum[cid]].lockCnt++;

    // 3. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);
}

/**
 * @details Atomically decrements lockCnt (clamped at 0) for the currently executing trigger
 *          task, yielding immediately once the count reaches zero so any blocked
 *          trigger::remove() call can continue.
 * @see trigger::protect(), trigger::remove()
 */
void unprotect(void)
{
    // 1. Capture current interrupt state and enter critical section.
    uint32_t primask = __getCoreInterruptStatus();
    __disable_irq();
	uint32_t cid = semaphore::lockSchedule();

    // 2. Decrement protection count and check if it reached zero.
    if (gThreadList[gCurrentThreadNum[cid]].lockCnt > 0)
        gThreadList[gCurrentThreadNum[cid]].lockCnt--;

    bool isUnprotected = (gThreadList[gCurrentThreadNum[cid]].lockCnt == 0);

    // 3. Release the scheduler lock and restore the previous interrupt state.
	semaphore::unlockSchedule();
    __setCoreInterruptStatus(primask);

    // 4. Yield CPU if protection is fully released to allow pending trigger::remove() calls to execute.
    if (isUnprotected)
        thread::yield();
}
}

// System exception handlers used by the scheduler for context switching.
extern "C"
{
	/**
	 * @details SysTick interrupt handler invoked at the configured scheduler tick rate.
	 *          Rather than switching contexts inline (which would delay higher-priority
	 *          peripheral ISRs), it sets SCB_ICSR_PENDSVSET to defer context switching to
	 *          the lowest-priority PendSV exception.
	 * @see PendSV_Handler(), yss_switchContext()
	 */
	void SysTick_Handler(void)
	{
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
		// Do not disable interrupts here to minimize latency for higher-priority interrupts.
		SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
#endif
	}

uintptr_t yss_switchContext(uintptr_t currentSp) __attribute__((optimize("-O2")));

/**
 * @details Core scheduler dispatcher called from PendSV_Handler() (Cortex-M) or the SGI
 *          context-switch assembly handler (Cortex-A35):
 *          1. Stores @p currentSp into either this core's sleep descriptor in gSleepList (when
 *             waking from thread_sleep(), clearing gSleepFlag[cid] and incrementing
 *             gActivatedCoreCount) or the interrupted user task descriptor in gThreadList.
 *          2. Gives priority to gPendingSignalThreadList (LIFO pop), rebuilding a trigger's
 *             initial stack via trigger::prepareStack() unless it is resuming from a signal.
 *          3. If fewer runnable threads exist than active cores (gActivatedThreadCount <
 *             gActivatedCoreCount), parks this core on its dedicated gSleepList[cid] thread,
 *             decrements gActivatedCoreCount, sets gSleepFlag[cid], and clears
 *             gCurrentThreadNum[cid] to -1.
 *          4. Otherwise advances the round-robin cursor across gActivatedThreadList (skipping
 *             threads currently executing on other cores in multi-core configurations).
 *          5. Stops this core's local scheduler timer when entering sleep, or reloads and enables
 *             it for a full new time slice when dispatching a runnable thread, releases the
 *             scheduler lock (and re-enables Cortex-M IRQs), and returns the next stack pointer.
 * @see PendSV_Handler(), trigger::prepareStack(), thread_sleep()
 */
uintptr_t yss_switchContext(uintptr_t currentSp)
{
	uint32_t cid = semaphore::lockSchedule();
	uint32_t id;
	volatile task_t *thread;

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
	__disable_irq();
#endif
	// 1. Save the updated stack pointer into either the per-core sleep descriptor or the user task descriptor.
	if(gSleepFlag[cid])
	{
		// Exiting this core's sleep thread: restore active core count and persist the sleep stack pointer.
		gSleepFlag[cid] = false;
		gActivatedCoreCount++;
		thread = &gSleepList[cid];
		thread->sp = (uintptr_t *)currentSp;
	}
	else
	{
		id = gCurrentThreadNum[cid];
		thread = &gThreadList[id];
		thread->sp = (uintptr_t *)currentSp;
		gLastThreadNum[cid] = gCurrentThreadNum[cid];
	}

	// 2. Select the next runnable thread based on priority.
	if (gPendingSignalThreadCount > 0)
	{
		// Highest priority: pop the most recently queued pending signal or trigger.
		gPendingSignalThreadCount--;
		id = gCurrentThreadNum[cid] = gPendingSignalThreadList[gPendingSignalThreadCount];
		gPendingSignalThreadList[gPendingSignalThreadCount] = 0;

		thread = &gThreadList[id];
	
		// Build a fresh exception frame for newly dispatched triggers; skip when resuming from waitForSignal().
		if(thread->trigger && !thread->triggerContinueFromSignal)
			trigger::prepareStack(id);

		thread->triggerContinueFromSignal = false;
	}
	else if(gActivatedThreadCount < gActivatedCoreCount)
	{
		// No unscheduled runnable thread available for this core: switch to its dedicated sleep thread.
		gActivatedCoreCount--;
		thread = &gSleepList[cid];
		gSleepFlag[cid] = true;
		gCurrentThreadNum[cid] = -1;
	}
	else
	{
#if YSS__CORE_COUNT >= 2
		// Release this core's active thread slot before searching for an idle runnable thread.
		gCurrentThreadNum[cid] = -1;

		// Advance round-robin cursor until finding a runnable thread not executing on another core.
		do
		{
			gRoundRobinThreadNum++;
			if (gRoundRobinThreadNum >= gActivatedThreadCount)
				gRoundRobinThreadNum = 0;
		}while (gActivatedThreadList[gRoundRobinThreadNum] == gCurrentThreadNum[0]
#if YSS__CORE_COUNT >= 2
		 || gActivatedThreadList[gRoundRobinThreadNum] == gCurrentThreadNum[1]
#endif
#if YSS__CORE_COUNT >= 3
		 || gActivatedThreadList[gRoundRobinThreadNum] == gCurrentThreadNum[2]
#endif
#if YSS__CORE_COUNT >= 4
		 || gActivatedThreadList[gRoundRobinThreadNum] == gCurrentThreadNum[3]
#endif
		);

		id = gCurrentThreadNum[cid] = gActivatedThreadList[gRoundRobinThreadNum];
		thread = &gThreadList[id];
#else
		// Standard round-robin selection among active runnable threads.
		gRoundRobinThreadNum++;
		if ((uint32_t)gRoundRobinThreadNum >= gActivatedThreadCount)
			gRoundRobinThreadNum = 0;

		id = gCurrentThreadNum[0] = gActivatedThreadList[gRoundRobinThreadNum];
		thread = &gThreadList[id];
#endif
	}

	// 3. Disable this core's scheduler timer while sleeping, or reload and enable it for a full time slice.
	if(gSleepFlag[cid])
	{
		disableSchedulerTimer();
	}
	else
	{
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
		SysTick->VAL = 0;
#elif defined(YSS__CORE_CA35_H_GENERIC)
		raw_write_cntps_tval_el1(raw_read_cntfrq_el0() / THREAD_GIVEN_CLOCK);
#endif
		enableSchedulerTimer();
	}

	// Release the cross-core scheduler lock before re-enabling interrupts and returning the next SP.
	semaphore::unlockSchedule();

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC) || defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) 
	// Re-enable Cortex-M interrupts; Cortex-A35 restores DAIF automatically on ERET from SPSR_EL1.
	__enable_irq();
#endif

	// 4. Return the next thread's saved top-of-stack pointer.
	return (uintptr_t)thread->sp;
}

void PendSV_Handler(void) __attribute__((naked));

/**
 * @details Naked Cortex-M PendSV exception handler performing low-level thread context save
 *          and restore using the Process Stack Pointer (PSP). Saves EXC_RETURN, callee-saved
 *          core registers R4-R11, and (when FPU lazy/active framing is enabled) S16-S31 onto
 *          the outgoing thread's stack, calls yss_switchContext() on MSP to select the next
 *          thread's PSP, restores the incoming thread's registers, updates PSP, and returns
 *          from exception via BX LR.
 * @see yss_switchContext(), SysTick_Handler()
 */
void PendSV_Handler(void)
{
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM33_H_GENERIC)
    __asm volatile(
        // ----------------------------------------------------------------------
        // 1. SAVE CURRENT THREAD CONTEXT TO PSP
        // ----------------------------------------------------------------------
        "mrs     r0, psp                 \n" // R0 = Current Process Stack Pointer (PSP)

#if defined(__FPU_PRESENT) && __FPU_USED == 1
        // Test EXC_RETURN bit 4: 0 = FPU frame active (extended), 1 = Standard frame
        "tst     lr, #0x10               \n" // Check if outgoing thread uses extended FPU frame
        "it      eq                      \n" // Conditionally execute next instruction if bit 4 == 0
        "vstmdbeq r0!, {s16-s31}         \n" // Push callee-saved FPU registers S16-S31 onto PSP
#endif
        "mov     r3, lr                  \n" // Copy EXC_RETURN from LR into R3 for stacking
        "stmdb   r0!, {r3-r11}           \n" // Push EXC_RETURN (R3) and callee-saved R4-R11

        // ----------------------------------------------------------------------
        // 2. DISPATCH SCHEDULER (MSP Context)
        // ----------------------------------------------------------------------
        "bl      yss_switchContext       \n" // Pass currentSp in R0; receive nextSp in R0

        // ----------------------------------------------------------------------
        // 3. RESTORE NEXT THREAD CONTEXT FROM PSP (R0)
        // ----------------------------------------------------------------------
        "ldmia   r0!, {r3-r11}           \n" // Pop EXC_RETURN (into R3) and callee-saved R4-R11
        "mov     lr, r3                  \n" // Restore EXC_RETURN into LR

#if defined(__FPU_PRESENT) && __FPU_USED == 1
        // Test restored EXC_RETURN bit 4: restore FPU registers if next thread used FPU
        "tst     lr, #0x10               \n" // Check if incoming thread has saved FPU state
        "it      eq                      \n" // Conditionally execute next instruction if bit 4 == 0
        "vldmiaeq r0!, {s16-s31}         \n" // Pop callee-saved FPU registers S16-S31 from PSP
#endif
        "msr     psp, r0                 \n" // Load incoming thread's top-of-stack into PSP
        "bx      lr                      \n" // Exception return using restored EXC_RETURN
    );

#elif defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
    // Cortex-M0 / Cortex-M23 context save/restore using Thumb-1 low-register instructions.
    // Stack layout below hardware-saved frame (36 bytes total):
    //   [sp +  0..19]: R3 (EXC_RETURN), R4, R5, R6, R7
    //   [sp + 20..35]: R8, R9, R10, R11
    __asm volatile(
        // ----------------------------------------------------------------------
        // 1. SAVE CURRENT THREAD CONTEXT TO PSP (9 words = 36 bytes)
        // ----------------------------------------------------------------------
        "mrs     r0, psp                 \n" // R0 = current Process Stack Pointer (PSP)
        "mov     r3, lr                  \n" // Copy EXC_RETURN from LR into R3
        "sub     r0, r0, #36             \n" // Reserve 36 bytes (9 words) below hardware frame
        "stm     r0!, {r3-r7}            \n" // Store EXC_RETURN (R3) and low registers R4-R7; R0 += 20
        "mov     r3, r8                  \n" // Move high register R8 into low register R3
        "mov     r4, r9                  \n" // Move high register R9 into low register R4
        "mov     r5, r10                 \n" // Move high register R10 into low register R5
        "mov     r6, r11                 \n" // Move high register R11 into low register R6
        "stm     r0!, {r3-r6}            \n" // Store R8-R11 at [base + 20..35]; R0 += 16
        "sub     r0, r0, #36             \n" // Rewind R0 back to the new bottom-of-frame SP

        // ----------------------------------------------------------------------
        // 2. DISPATCH SCHEDULER (MSP Context)
        // ----------------------------------------------------------------------
        "bl      yss_switchContext       \n" // Pass currentSp in R0; receive nextSp in R0

        // ----------------------------------------------------------------------
        // 3. RESTORE NEXT THREAD CONTEXT FROM PSP (R0)
        // ----------------------------------------------------------------------
        "add     r0, r0, #20             \n" // Advance R0 to saved R8-R11 slot ([nextSp + 20])
        "ldm     r0!, {r3-r6}            \n" // Load saved R8-R11 into R3-R6; R0 += 16
        "mov     r8, r3                  \n" // Restore high register R8
        "mov     r9, r4                  \n" // Restore high register R9
        "mov     r10, r5                 \n" // Restore high register R10
        "mov     r11, r6                 \n" // Restore high register R11
        "sub     r0, r0, #36             \n" // Rewind R0 back to saved R3-R7 slot ([nextSp + 0])
        "ldm     r0!, {r3-r7}            \n" // Load EXC_RETURN (R3) and R4-R7; R0 += 20
        "mov     lr, r3                  \n" // Restore EXC_RETURN into LR
        "add     r0, r0, #16             \n" // Skip past already-restored R8-R11 to hardware frame
        "msr     psp, r0                 \n" // Update PSP with incoming thread's hardware frame SP
        "bx      lr                      \n" // Exception return using restored EXC_RETURN
    );
#endif
}
}

