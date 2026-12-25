/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file scheduler.h
 * @brief Thread, one-shot trigger, and inter-core semaphore scheduler interfaces for YSS OS.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_THREAD__H_
#define YSS_THREAD__H_

#include <drv/mcu.h>
#include <yss/Mutex.h>
#include <yss/error.h>

typedef int32_t		threadId_t; ///< Signed identifier for a scheduler-managed thread slot.

/**
 * @namespace thread
 * @brief Thread creation, synchronization, signaling, delay, and context-switching APIs.
 * @author Yoon-Ki Hong
 */
namespace thread
{
	/**
	 * @brief Create a new thread with an entry function, argument pointer, and stack size.
	 * @param[in] func Thread entry point receiving a single `void*` argument.
	 * @param[in] var Argument pointer passed to @p func in R0/X0.
	 * @param[in] stackSize Requested stack size in bytes (aligned up and validated against `MIN_STACK_SIZE`).
	 * @param[in] signalLock If `true`, external `signal()` calls to this thread are rejected.
	 * @return Assigned positive thread ID on success, or `-1` on failure.
	 * @author Yoon-Ki Hong
	 */
	threadId_t add(void (*func)(void *), void *var, int32_t stackSize, bool signalLock = false);

	/**
	 * @brief Create a new thread while preloading initial registers R8-R12.
	 * @param[in] func Thread entry point receiving a single `void*` argument.
	 * @param[in] var Argument pointer passed to @p func in R0/X0.
	 * @param[in] stackSize Requested stack size in bytes.
	 * @param[in] r8 Initial value loaded into R8 on thread startup.
	 * @param[in] r9 Initial value loaded into R9 on thread startup.
	 * @param[in] r10 Initial value loaded into R10 on thread startup.
	 * @param[in] r11 Initial value loaded into R11 on thread startup.
	 * @param[in] r12 Initial value loaded into R12 on thread startup.
	 * @param[in] signalLock If `true`, external `signal()` calls to this thread are rejected.
	 * @return Assigned positive thread ID on success, or `-1` on failure.
	 * @author Yoon-Ki Hong
	 */
	threadId_t add(void (*func)(void *), void *var, int32_t stackSize, void *r8, void *r9, void *r10, void *r11, void *r12, bool signalLock = false);

	/**
	 * @brief Create a new parameterless thread.
	 * @param[in] func Parameterless entry point for the new thread.
	 * @param[in] stackSize Requested stack size in bytes.
	 * @param[in] signalLock If `true`, external `signal()` calls to this thread are rejected.
	 * @return Assigned positive thread ID on success, or `-1` on failure.
	 * @author Yoon-Ki Hong
	 */
	threadId_t add(void (*func)(void), int32_t stackSize, bool signalLock = false);

	/**
	 * @brief Create a new parameterless thread while preloading registers R8-R12.
	 * @param[in] func Parameterless entry point for the new thread.
	 * @param[in] stackSize Requested stack size in bytes.
	 * @param[in] r8 Initial value loaded into R8 on thread startup.
	 * @param[in] r9 Initial value loaded into R9 on thread startup.
	 * @param[in] r10 Initial value loaded into R10 on thread startup.
	 * @param[in] r11 Initial value loaded into R11 on thread startup.
	 * @param[in] r12 Initial value loaded into R12 on thread startup.
	 * @param[in] signalLock If `true`, external `signal()` calls to this thread are rejected.
	 * @return Assigned positive thread ID on success, or `-1` on failure.
	 * @author Yoon-Ki Hong
	 */
	threadId_t add(void (*func)(void), int32_t stackSize, void *r8, void *r9, void *r10, void *r11, void *r12, bool signalLock = false);

	/**
	 * @brief Remove a thread from scheduling and free its stack and descriptor resources.
	 * @param[in,out] id Reference to the thread ID to remove; reset to `0` on success.
	 * @warning A thread cannot remove itself via `remove()`; return from the thread entry function instead.
	 * @note Waits via `yield()` if the target thread is currently protected via `protect()`.
	 * @author Yoon-Ki Hong
	 */
	void remove(threadId_t &id);

	/**
	 * @brief Return the thread ID currently executing on the calling processor core.
	 * @return Current thread identifier.
	 * @author Yoon-Ki Hong
	 */
	threadId_t getCurrentThreadId(void);

	/**
	 * @brief Increment the removal-protection counter for the currently executing thread.
	 * @note Calls may be nested; every `protect()` must be balanced by a matching `unprotect()`.
	 * @author Yoon-Ki Hong
	 */
	void protect(void);

	/**
	 * @brief Increment the removal-protection counter for the specified thread.
	 * @param[in] id Thread ID to protect.
	 * @author Yoon-Ki Hong
	 */
	void protect(threadId_t id);

	/**
	 * @brief Decrement the removal-protection counter for the currently executing thread.
	 * @note When the protection counter reaches zero, yields so any pending `remove()` can proceed.
	 * @author Yoon-Ki Hong
	 */
	void unprotect(void);

	/**
	 * @brief Decrement the removal-protection counter for the specified thread.
	 * @param[in] id Thread ID to unprotect.
	 * @author Yoon-Ki Hong
	 */
	void unprotect(threadId_t id);

	/**
	 * @brief Delay the current thread for the specified duration in milliseconds.
	 * @param[in] delayTime Delay duration in milliseconds.
	 * @warning Do not call from an ISR.
	 * @author Yoon-Ki Hong
	 */
	void delay(uint32_t delayTime);

	/**
	 * @brief Delay the current thread for the specified duration in microseconds.
	 * @param[in] delayTime Delay duration in microseconds.
	 * @warning Do not call from an ISR.
	 * @author Yoon-Ki Hong
	 */
	void delayUs(uint32_t delayTime);

	/**
	 * @brief Clear any latched pending-signal flag on the currently executing thread.
	 * @note Call before initiating an asynchronous operation that will signal this thread,
	 *       ensuring `waitForSignal()` does not return early on a stale signal.
	 * @author Yoon-Ki Hong
	 */
	void resetWaitingSignalPendingFlag(void);

	/**
	 * @brief Block the current thread until signaled or until the timeout elapses.
	 * @param[in] timeout Maximum wait duration in milliseconds (returns immediately if `0`).
	 * @warning Do not call from an ISR.
	 * @author Yoon-Ki Hong
	 */
	void waitForSignal(uint32_t timeout);

	/**
	 * @brief Signal a thread to wake it from `waitForSignal()` and schedule it with priority.
	 * @param[in] id Target thread ID to signal.
	 * @param[in] lock If `true`, disables interrupts and acquires the scheduler semaphore internally;
	 *                 pass `false` only when the caller already holds the scheduler lock.
	 * @note Safe to call from both thread and ISR contexts (with `lock = true`).
	 * @author Yoon-Ki Hong
	 */
	void signal(threadId_t id, bool lock = true);

extern "C"
{
	/**
	 * @brief Voluntarily yield the remaining time slice and request a context switch.
	 * @note Safe to call from thread context; triggers PendSV (Cortex-M) or SGI0 (Cortex-A35).
	 * @author Yoon-Ki Hong
	 */
	void yield(void);
}
}

typedef int32_t		triggerId_t; ///< Signed identifier for a scheduler-managed one-shot trigger slot.

/**
 * @namespace trigger
 * @brief One-shot trigger task registration, execution, protection, and removal APIs.
 * @author Yoon-Ki Hong
 */
namespace trigger
{
	/**
	 * @brief Register a new one-shot trigger task with an argument pointer.
	 * @param[in] func Trigger entry function receiving a single `void*` argument.
	 * @param[in] var Argument pointer passed to @p func on each trigger run.
	 * @param[in] stackSize Stack size in bytes to allocate for the trigger task.
	 * @return Assigned positive trigger ID on success, or `-1` on failure.
	 * @note Newly registered triggers remain dormant until `trigger::run()` is called.
	 * @author Yoon-Ki Hong
	 */
	triggerId_t add(void (*func)(void *), void *var, int32_t stackSize);

	/**
	 * @brief Register a new parameterless one-shot trigger task.
	 * @param[in] func Parameterless trigger entry function.
	 * @param[in] stackSize Stack size in bytes to allocate for the trigger task.
	 * @return Assigned positive trigger ID on success, or `-1` on failure.
	 * @author Yoon-Ki Hong
	 */
	triggerId_t add(void (*func)(void), int32_t stackSize);

	/**
	 * @brief Remove a trigger task from the scheduler and free its stack memory.
	 * @param[in,out] num Reference to the trigger ID to remove; set to `-1` on success.
	 * @warning A trigger cannot remove itself while running.
	 * @author Yoon-Ki Hong
	 */
	void remove(triggerId_t &num);

	/**
	 * @brief Activate a dormant trigger for a single execution.
	 * @param[in] num Trigger ID to dispatch.
	 * @note Safe to invoke from an ISR. Duplicate requests while active or pending are ignored.
	 * @author Yoon-Ki Hong
	 */
	void run(triggerId_t num);

	/**
	 * @brief Increment the removal-protection counter for the currently executing trigger.
	 * @note Every `protect()` call must be paired with a corresponding `unprotect()`.
	 * @author Yoon-Ki Hong
	 */
	void protect(void);

	/**
	 * @brief Increment the removal-protection counter for the specified trigger.
	 * @param[in] num Trigger ID to protect.
	 * @author Yoon-Ki Hong
	 */
	void protect(triggerId_t num);

	/**
	 * @brief Decrement the removal-protection counter for the currently executing trigger.
	 * @note Yields once the counter reaches zero so any pending `trigger::remove()` can run.
	 * @author Yoon-Ki Hong
	 */
	void unprotect(void);

	/**
	 * @brief Decrement the removal-protection counter for the specified trigger.
	 * @param[in] num Trigger ID to unprotect.
	 * @author Yoon-Ki Hong
	 */
	void unprotect(triggerId_t num);
}

/**
 * @namespace semaphore
 * @brief Low-level multi-core hardware semaphore and processor core-ID abstraction.
 * @author Yoon-Ki Hong
 */
namespace semaphore
{
	/**
	 * @brief Return the hardware core ID of the processor currently executing.
	 * @return Zero-based processor core index (always `0` on single-core targets).
	 * @author Yoon-Ki Hong
	 */
	uint32_t getId();

	/**
	 * @brief Acquire the cross-core scheduler hardware semaphore.
	 * @return Zero-based core ID of the calling processor.
	 * @note No-op returning `0` on single-core targets.
	 * @author Yoon-Ki Hong
	 */
	uint32_t lockSchedule();

	/**
	 * @brief Release the cross-core scheduler hardware semaphore.
	 * @author Yoon-Ki Hong
	 */
	void unlockSchedule();

	/**
	 * @brief Acquire the cross-core mutex hardware semaphore.
	 * @author Yoon-Ki Hong
	 */
	void lockMutex();

	/**
	 * @brief Release the cross-core mutex hardware semaphore.
	 * @author Yoon-Ki Hong
	 */
	void unlockMutex();

	/**
	 * @brief Acquire the cross-core peripheral-access hardware semaphore.
	 * @author Yoon-Ki Hong
	 */
	void lockPeripherals();

	/**
	 * @brief Release the cross-core peripheral-access hardware semaphore.
	 * @author Yoon-Ki Hong
	 */
	void unlockPeripherals();
}

#endif


