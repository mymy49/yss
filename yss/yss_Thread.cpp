/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */
 
#include <yss/Thread.h>

#pragma GCC optimize("O1")

/**
 * @details Internal static adapter that bridges the scheduler's C-style callback
 *          interface to the C++ virtual method dispatch of the Thread class. It is
 *          registered with thread::add() as the entry function with @p var pointing to
 *          the owning Thread instance.
 *
 *          The loop repeatedly invokes the derived class's thread() method so the
 *          override only needs to implement a single iteration body. Execution ends
 *          only when thread::remove() frees the scheduler slot externally or when
 *          Thread::~Thread() calls stopThread().
 * @see Thread::runThread(), Thread::thread()
 */
static void thread_thread(void *var)
{
	// Cast the opaque scheduler argument back to the owning Thread instance.
	Thread *obj = (Thread*)var;

	// Repeatedly invoke the derived class's thread() implementation to keep the thread alive.
	while (true)
		obj->thread();
}

/**
 * @details Initializes mId to 0 (invalid / unregistered) so runThread() can detect
 *          that this instance has not yet been added to the scheduler.
 */
Thread::Thread(void)
{
	// Mark the thread ID as inactive until runThread() registers it.
	mId = 0;
}

/**
 * @details Ensures the associated scheduler slot and stack buffer are released by
 *          invoking stopThread() before the Thread object is destroyed.
 * @see Thread::stopThread()
 */
Thread::~Thread(void)
{
	// Stop and unregister the thread if it is currently active.
	stopThread();
}

/**
 * @details Registers the thread with the scheduler via thread::add() using the static
 *          thread_thread() adapter and @c this as the context pointer. If mId is already
 *          non-zero, registration is skipped to avoid creating duplicate scheduler slots.
 *          Returns error_t::FAILED_THREAD_ADDING when thread::add() yields a non-positive ID.
 * @see thread::add(), Thread::stopThread()
 */
error_t Thread::runThread(uint32_t stackSize)
{
	// Skip registration if the thread is already running.
	if (mId == 0)
		mId = thread::add(thread_thread, this, stackSize);

	// A non-positive ID means that either no free slot exists or stack allocation failed.
	if (mId <= 0)
		return error_t::FAILED_THREAD_ADDING;
	else
		return error_t::ERROR_NONE;
}

/**
 * @details Removes the thread from the scheduler via thread::remove() when mId is
 *          non-zero, freeing its scheduler slot and stack memory, and resets mId to 0
 *          so the thread can be restarted later with runThread().
 * @see thread::remove(), Thread::runThread()
 */
void Thread::stopThread(void)
{
	// Only attempt removal if the thread is currently registered with the scheduler.
	if (mId)
	{
		thread::remove(mId);
		mId = 0; // Invalidate the stored ID to mark the thread as stopped.
	}
}

