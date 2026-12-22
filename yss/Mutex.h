/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Mutex.h
 * @brief Mutex synchronization primitive for thread-safe resource access.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_MUTEX__H_
#define YSS_MUTEX__H_	`

#include <stdint.h>
#include <drv/peripherals.h>

#define __YSS_MUTEX_DEBUG__		false

/**
 * @class Mutex
 * @brief Fair FIFO ticket-lock mutex for synchronizing access across threads and optional peripheral IRQs.
 * @author Yoon-Ki Hong
 * @note
 * Acquiring a Mutex issues a monotonically increasing ticket number (`mWaitNum`) and yields the
 * calling thread until the service counter (`mCurrentNum`) reaches that ticket. If a peripheral
 * interrupt number is bound via `setIrq()`, that IRQ is masked while the mutex is held to
 * prevent ISR re-entrancy on shared hardware driver state.
 *
 * When `THREAD_WATCHDOG_ENABLE` is enabled, exceeding `THREAD_WATCHDOG_OVERFLOW_TIME` while
 * waiting triggers `mutexWatchdogHandler()`.
 * @warning Do NOT call `lock()` from an ISR, as waiting invokes `thread::yield()`.
 */
class Mutex
{
public:

	/**
	 * @brief Lock the mutex using a FIFO ticket-lock algorithm, blocking until ownership is acquired.
	 * @return Ticket number (lock key) issued to the calling thread.
	 * @note Protects the calling thread from removal (`thread::protect()`) until `unlock()` is called,
	 *       and disables any IRQ bound via `setIrq()` once ownership is acquired.
	 * @warning Must not be called from an ISR or recursively by the same thread (non-reentrant).
	 * @author Yoon-Ki Hong
	 */
	uint32_t lock(void);
	
	/**
	 * @brief Unlock the previously acquired mutex and hand ownership to the next waiting thread.
	 * @pre The calling thread must currently hold this mutex.
	 * @post Any IRQ disabled on `lock()` is re-enabled and `thread::unprotect()` is called.
	 * @warning Calling `unlock()` without a matching prior `lock()` results in undefined behavior.
	 * @author Yoon-Ki Hong
	 */
	void unlock(void);
	
	/**
	 * @brief Associate a peripheral IRQ with this mutex so it is masked while the mutex is held.
	 * @param[in] irq Peripheral IRQ number to disable upon `lock()` and re-enable upon `unlock()`.
	 * @author Yoon-Ki Hong
	 */
	void setIrq(IRQn_Type irq);

	/**
	 * @brief Construct a new Mutex object initialized in the unlocked state with no bound IRQ.
	 * @author Yoon-Ki Hong
	 */
	Mutex(void);

	/**
	 * @brief Initialize the global mutex subsystem state.
	 * @pre Must be called once during system startup before scheduling begins.
	 * @author Yoon-Ki Hong
	 */
	void initializeMutex(void);

private:
	volatile uint32_t mWaitNum, mCurrentNum; ///< Ticket counter issued on lock() and served on unlock().
	IRQn_Type mIrqNum;                       ///< Optional peripheral IRQ masked while locked (-1 if unused).
	static bool mInit;                       ///< Global mutex subsystem initialization flag.

#if __YSS_MUTEX_DEBUG__
	/// @brief Return address (Link Register) of the caller currently holding the mutex.
	/// @note Stored as a function pointer so debuggers automatically resolve the symbol
	///       name when diagnosing deadlocks or watchdog timeouts. Cleared to nullptr on unlock().
	void (*mLinkRegister)(void);
#endif
};

#endif