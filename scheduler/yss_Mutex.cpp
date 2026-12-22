/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <yss/Mutex.h>
#include <drv/mcu.h>
#include <drv/peripherals.h>
#include <yss/scheduler.h>
#include <config.h>
#include <util/runtime.h>

#pragma GCC optimize("O1")

bool Mutex::mInit = false;

/**
 * @details Default weak watchdog handler invoked when a mutex acquisition times out.
 *          Applications may override this weak symbol to implement a custom deadlock
 *          recovery policy. On Cortex-M cores, the default implementation triggers a
 *          system reset via NVIC_SystemReset() / __NVIC_SystemReset().
 * @see Mutex::lock()
 */
void  __attribute__((weak)) mutexWatchdogHandler(void)
{
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined (YSS__CORE_CM23_H_GENERIC)
	// Perform a hardware system reset using the CMSIS version-appropriate API.
#if __CM4_CMSIS_VERSION_MAIN == 3
	NVIC_SystemReset();
#else
	__NVIC_SystemReset();
#endif
#elif defined(YSS__CORE_CA35_H_GENERIC)
	// Cortex-A35 system reset recovery is currently unimplemented.
#endif
}

/**
 * @details Marks the mutex subsystem as initialized by setting the static mInit flag
 *          to true. Once initialized, mutex operations can safely interact with the
 *          active scheduler state.
 */
void Mutex::initializeMutex(void)
{
	// Flag the mutex subsystem as ready for runtime scheduling operations.
	mInit = true;
}

/**
 * @details Initializes the FIFO ticket counters (mWaitNum and mCurrentNum) to zero so
 *          the mutex starts in the unlocked state, and sets mIrqNum to -1 to indicate
 *          that no peripheral interrupt is associated with this mutex.
 */
Mutex::Mutex(void)
{
	mWaitNum = 0;                 // Next ticket number to issue.
	mCurrentNum = 0;              // Ticket number currently being served.
	mIrqNum = (IRQn_Type)-1;      // No peripheral IRQ bound by default.
}

/**
 * @details Implements a fair FIFO ticket lock:
 *          1. Protects the calling thread from removal while waiting or holding the lock.
 *          2. Atomically reads and increments mWaitNum under a PRIMASK critical section
 *             (and inter-core hardware semaphore on multi-core builds) to obtain a ticket.
 *          3. Spins with thread::yield() until mCurrentNum matches the issued ticket,
 *             invoking mutexWatchdogHandler() if THREAD_WATCHDOG_ENABLE is active and
 *             the acquisition deadline is exceeded.
 *          4. Once ownership is granted, disables the associated peripheral IRQ (if any)
 *             and records the caller's link register when __YSS_MUTEX_DEBUG__ is enabled.
 * @see Mutex::unlock(), Mutex::setIrq(), mutexWatchdogHandler()
 */
uint32_t Mutex::lock(void)
{
#if __YSS_MUTEX_DEBUG__
	// Capture the caller's return address (Link Register) to track the current lock holder
	// when diagnosing deadlocks or watchdog timeouts in a debugger.
	void *lr = __builtin_return_address(0);
#endif

#if !defined(__MCU_SMALL_SRAM_NO_SCHEDULE)
	// Prevent thread removal while waiting for or holding the mutex.
	thread::protect();

#if THREAD_WATCHDOG_ENABLE
	// Capture the acquisition deadline timestamp before entering the wait loop.
	uint64_t timeout = runtime::getMsec() + THREAD_WATCHDOG_OVERFLOW_TIME;
#endif

	// 1. Atomically issue a ticket number while preserving the current PRIMASK state.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

#if YSS__CORE_COUNT > 1
	// Acquire cross-core mutex semaphore before updating shared ticket state.
	semaphore::lockMutex();
#endif

	uint32_t num = mWaitNum++;
	__setCoreInterruptStatus(primask);

	// 2. Wait until the service counter matches our issued ticket number.
	while (num != mCurrentNum)
	{
#if THREAD_WATCHDOG_ENABLE
		// Trigger watchdog recovery if the acquisition deadline is exceeded.
		if (timeout < runtime::getMsec())
			mutexWatchdogHandler();
#endif
#if YSS__CORE_COUNT > 1
		// Release cross-core semaphore before yielding to avoid cross-core deadlock.
		semaphore::unlockMutex();
#endif

		// Relinquish remaining time slice so other threads (including the holder) can run.
		thread::yield();

#if YSS__CORE_COUNT > 1
		// Re-acquire cross-core semaphore before re-checking mCurrentNum.
		semaphore::lockMutex();
#endif
	}

	// 3. Disable the associated peripheral IRQ only after acquiring ownership.
	// This prevents earlier unlock() calls from prematurely re-enabling the IRQ.
	if (mIrqNum >= 0)
		__disableInterrupt(mIrqNum);

#if __YSS_MUTEX_DEBUG__
	// Store the caller's return address as a function pointer so debuggers
	// automatically resolve and display the symbol name of the lock holder.
	mLinkRegister = (void (*)(void))lr;
#endif

#if YSS__CORE_COUNT > 1
	// Release cross-core semaphore now that lock acquisition is complete.
		semaphore::unlockMutex();
#endif

	return num;
#else
	// Scheduling is disabled on small-SRAM targets; return a dummy ticket value.
	return 0;
#endif
}

/**
 * @details Releases ownership of the mutex:
 *          1. Enters a critical section (inter-core semaphore + IRQ mask).
 *          2. Re-enables any associated peripheral IRQ before handing over the lock.
 *          3. Increments mCurrentNum to pass ownership to the next waiting ticket holder
 *             and clears the debug return address if __YSS_MUTEX_DEBUG__ is enabled.
 *          4. Restores interrupts and decrements the calling thread's protection count.
 * @see Mutex::lock()
 */
void Mutex::unlock(void)
{
#if !defined(__MCU_SMALL_SRAM_NO_SCHEDULE)

#if YSS__CORE_COUNT > 1
	// Acquire cross-core semaphore before updating shared ticket state.
	semaphore::lockMutex();
#endif

	// 1. Re-enable peripheral IRQ and advance the service counter atomically.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

	if (mIrqNum >= 0)
		__enableInterrupt(mIrqNum); // Restore the peripheral IRQ as lock ownership is released.

	mCurrentNum++; // Advance ticket counter to hand over ownership to the next waiter.

#if __YSS_MUTEX_DEBUG__
	mLinkRegister = nullptr; // Clear the recorded lock holder address upon release.
#endif
	__setCoreInterruptStatus(primask);

	// 2. Allow thread removal operations to resume now that the lock is released.
	thread::unprotect();

	// Objects frequently call Mutex::unlock(), perform a quick action, and immediately
	// re-acquire the lock with Mutex::lock(), so yielding on every unlock is commented out
	// to avoid unnecessary context-switch overhead.

	// 3. Optional immediate yield when other threads are waiting for this mutex.
	//if (mInit && mWaitNum != mCurrentNum)
	//	thread::yield();

#if YSS__CORE_COUNT > 1
	// Release cross-core semaphore after finishing unlock operations.
	semaphore::unlockMutex();
#endif
#endif
}

/**
 * @details Stores the peripheral interrupt number in mIrqNum so that subsequent lock()
 *          calls disable this IRQ upon acquisition and unlock() calls re-enable it upon
 *          release.
 * @see Mutex::lock(), Mutex::unlock()
 */
void Mutex::setIrq(IRQn_Type irq)
{
	// Bind the specified peripheral IRQ to this mutex instance.
	mIrqNum = irq;
}
