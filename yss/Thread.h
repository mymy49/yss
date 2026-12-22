/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */
 
/**
 * @file Thread.h
 * @brief Thread base class for scheduler-managed thread objects.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_THREAD_CLASS__H_
#define YSS_THREAD_CLASS__H_

#include "scheduler.h"
#include <yss/error.h>

/**
 * @class Thread
 * @brief Abstract base class encapsulating a scheduler-managed continuous thread.
 * @author Yoon-Ki Hong
 * @note
 * Derived classes override `thread()` to implement a single pass of their task body;
 * the internal adapter invokes `thread()` in an infinite loop once `runThread()` is called.
 * Calling `stopThread()` (or destroying the object) unregisters the thread and frees its stack.
 */
class Thread
{
public:
	/**
	 * @brief Construct a new Thread object in the stopped state (`mId = 0`).
	 * @author Yoon-Ki Hong
	 */
	Thread(void);

	/**
	 * @brief Destroy the Thread object and stop its scheduler thread if running.
	 * @post The scheduler slot and allocated stack buffer are released.
	 * @author Yoon-Ki Hong
	 */
	~Thread(void);

	/**
	 * @brief Main thread body executed repeatedly by the scheduler.
	 * @note Derived classes do not need an explicit infinite loop inside `thread()`;
	 *       the internal scheduler adapter calls this method continuously until stopped.
	 * @author Yoon-Ki Hong
	 */
	virtual void thread(void) = 0;

	/**
	 * @brief Register and start this thread in the YSS scheduler.
	 * @param[in] stackSize Stack size to allocate for the thread, in bytes (default: 512).
	 * @return `error_t::ERROR_NONE` on success, or `error_t::FAILED_THREAD_ADDING` if registration
	 *         or stack allocation fails.
	 * @note Calling `runThread()` on an already-running thread is a safe no-op.
	 * @author Yoon-Ki Hong
	 */
	error_t runThread(uint32_t stackSize = 512);

	/**
	 * @brief Stop this thread and remove it from the YSS scheduler.
	 * @post Resets `mId` to 0 so `runThread()` may be called again later.
	 * @note Safe to call even if the thread is not currently running.
	 * @author Yoon-Ki Hong
	 */
	void stopThread(void);

private:
	threadId_t mId; ///< Scheduler thread identifier (0 when stopped).
};

#endif