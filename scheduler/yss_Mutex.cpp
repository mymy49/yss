/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <yss/Mutex.h>
#include <drv/mcu.h>
#include <drv/peripheral.h>
#include <yss/scheduler.h>
#include <config.h>
#include <util/runtime.h>

#pragma GCC optimize("O1")

bool Mutex::mInit = false;

/// @brief Default watchdog handler called when a mutex acquisition times out.
/// @details This weak symbol can be overridden by the application to implement a
///          custom recovery strategy.  The default implementation performs a system
///          reset via NVIC_SystemReset() to recover from a detected deadlock condition.

void  __attribute__((weak)) mutexWatchdogHandler(void)
{
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined (YSS__CORE_CM23_H_GENERIC)
#if __CM4_CMSIS_VERSION_MAIN == 3
	NVIC_SystemReset();
#else
	__NVIC_SystemReset();
#endif
#elif defined(YSS__CORE_CA35_H_GENERIC)

#endif
}

void Mutex::initializeMutex(void)
{
	mInit = true;
}

Mutex::Mutex(void)
{
	mWaitNum = 0;
	mCurrentNum = 0;
	mIrqNum = (IRQn_Type)-1;
}

uint32_t Mutex::lock(void)
{
#if __YSS_MUTEX_DEBUG__
	// Capture the caller's return address (Link Register) to track the current lock holder
	// when diagnosing deadlocks or watchdog timeouts in a debugger.
	void *lr = __builtin_return_address(0);
#endif

#if !defined(__MCU_SMALL_SRAM_NO_SCHEDULE)
	thread::protect(); // Prevent thread removal while waiting for or holding the mutex[cite: 2, 6].

#if THREAD_WATCHDOG_ENABLE
	// Capture the deadline timestamp before entering the wait loop.
	uint64_t timeout = runtime::getMsec() + THREAD_WATCHDOG_OVERFLOW_TIME;
#endif

	// 1. Atomically issue a ticket number using PRIMASK preservation.
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

#if YSS__CORE_COUNT > 1
	semaphore::lockMutex();
#endif

	uint32_t num = mWaitNum++;
	__setCoreInterruptStatus(primask);

	// 2. Wait until the service counter matches our ticket number[cite: 2].
	while (num != mCurrentNum)
	{
#if THREAD_WATCHDOG_ENABLE
		// Trigger watchdog recovery if acquisition deadline is exceeded[cite: 2].
		if (timeout < runtime::getMsec())
			mutexWatchdogHandler();
#endif
#if YSS__CORE_COUNT > 1
		semaphore::unlockMutex();
#endif

		thread::yield(); // Relinquish remaining time slice to allow other threads to run[cite: 2].

#if YSS__CORE_COUNT > 1
		semaphore::lockMutex();
#endif
	}

	// 3. Disable the associated peripheral IRQ only after acquiring ownership[cite: 2, 6].
	// This prevents earlier unlock() calls from prematurely re-enabling the IRQ.
	if (mIrqNum >= 0)
		__disableInterrupt(mIrqNum);

#if __YSS_MUTEX_DEBUG__
	// Store the caller's return address as a function pointer so debuggers
	// automatically resolve and display the symbol name of the lock holder.
	mLinkRegister = (void (*)(void))lr;
#endif

#if YSS__CORE_COUNT > 1
		semaphore::unlockMutex();
#endif

	return num;
#else
	return 0;
#endif
}

void Mutex::unlock(void)
{
#if !defined(__MCU_SMALL_SRAM_NO_SCHEDULE)

#if YSS__CORE_COUNT > 1
	semaphore::lockMutex();
#endif

	// 1. Re-enable peripheral IRQ and advance service counter atomically[cite: 2].
	uint32_t primask = __getCoreInterruptStatus();
	__disable_irq();

	if (mIrqNum >= 0)
		__enableInterrupt(mIrqNum); // Restore the peripheral IRQ as lock ownership is released[cite: 2, 6].

	mCurrentNum++; // Advance ticket counter to hand over ownership to the next waiter[cite: 2, 6].

#if __YSS_MUTEX_DEBUG__
	mLinkRegister = nullptr; // Clear the recorded lock holder address upon release.
#endif
	__setCoreInterruptStatus(primask);

	// 2. Allow thread removal operations to resume[cite: 2].
	thread::unprotect();

	// It seems that objects are frequently called with Mutex::unlock(), taken quick, 
	// light action, and then locked again with Mutex::lock(),
	// so I commented out the part calling yield() in the Mutex::unlock() function.

	// 3. Yield immediately if other threads are waiting for this mutex[cite: 2, 6].
	//if (mInit && mWaitNum != mCurrentNum)
	//	thread::yield();

#if YSS__CORE_COUNT > 1
	semaphore::unlockMutex();
#endif
#endif
}

void Mutex::setIrq(IRQn_Type irq)
{
	mIrqNum = irq;
}
