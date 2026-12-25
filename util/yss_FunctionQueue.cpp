/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <config.h>
#include <util/FunctionQueue.h>
#include <yss/hmalloc.h>

/**
 * @details Allocates the callback pointer array (`mTaskFunc`) and argument pointer array
 *          (`mVariable`) from the system heap under `lockHmalloc()`/`unlockHmalloc()`, and
 *          initializes queue indices, flags, stack size, and error callback to defaults.
 * @bug `mVariable` allocates `4 * depth` bytes instead of `sizeof(void*) * depth`, which is
 *      insufficient on 64-bit targets (e.g., Cortex-A35).
 * @see FunctionQueue::~FunctionQueue()
 */
FunctionQueue::FunctionQueue(uint16_t depth, int32_t  stackSize)
{
	mTaskMaxSize = depth;
	// Allocate callback and argument arrays inside a single heap critical section.
	lockHmalloc();
	mTaskFunc = (error_t (**)(FunctionQueue *, void*))hmalloc(sizeof(error_t (**)(FunctionQueue *, void*)) * depth);
	mVariable = (void **)hmalloc(4 * depth);
	unlockHmalloc();
	mThreadId = 0;
	mTaskHead = mTaskTail = 0;
	mBusyFlag = false;
	mProcessingFlag = false;
	mStackSize = stackSize;
	mCallbackErrorHandler = 0;
}

/**
 * @details Frees `mTaskFunc` and `mVariable` back to the system heap inside a heap lock.
 * @bug Does not call `stop()` to terminate an active worker thread before releasing `mTaskFunc`
 *      and `mVariable`.
 * @see FunctionQueue::FunctionQueue(), FunctionQueue::stop()
 */
FunctionQueue::~FunctionQueue(void)
{
	lockHmalloc();
	hfree(mTaskFunc);
	hfree(mVariable);
	unlockHmalloc();
}

/**
 * @details Stores @p func and @p var at `mTaskHead` under `mMutex`, advances `mTaskHead` with
 *          circular wrap-around at `mTaskMaxSize`, and sets `mBusyFlag` to true.
 * @see FunctionQueue::task(), FunctionQueue::start()
 */
void FunctionQueue::add(error_t (*func)(FunctionQueue *, void *), void *var)
{
	mMutex.lock();
	mTaskFunc[mTaskHead] = (error_t (*)(FunctionQueue *, void * ))func;
	mVariable[mTaskHead] = var;
	mTaskHead++;
	// Wrap write index back to 0 at end of ring buffer.
	if (mTaskHead >= mTaskMaxSize)
		mTaskHead = 0;
	mBusyFlag = true;
	mMutex.unlock();
}

/**
 * @details Casts the single-argument callback @p func to the two-argument signature, stores it
 *          at `mTaskHead` with a null user pointer under `mMutex`, advances `mTaskHead` with
 *          wrap-around, and sets `mBusyFlag` to true.
 * @see FunctionQueue::add(error_t (*)(FunctionQueue *, void *), void *)
 */
void FunctionQueue::add(error_t (*func)(FunctionQueue *))
{
	mMutex.lock();
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
	mTaskFunc[mTaskHead] = (error_t (*)(FunctionQueue *, void *))func;
#pragma GCC diagnostic pop
	mVariable[mTaskHead] = 0;
	mTaskHead++;
	// Wrap write index back to 0 at end of ring buffer.
	if (mTaskHead >= mTaskMaxSize)
		mTaskHead = 0;
	mBusyFlag = true;
	mMutex.unlock();
}

/**
 * @details Reads `!mBusyFlag` while holding `mMutex` to report whether the queue is idle.
 */
bool FunctionQueue::isComplete(void)
{
	bool rt;
	mMutex.lock();
	rt = !mBusyFlag;
	mMutex.unlock();
	return rt;
}

/**
 * @details If `mTaskTail != mTaskHead`, snapshots the tail index, sets `mProcessingFlag`,
 *          releases `mMutex` while invoking `mTaskFunc[tail](this, mVariable[tail])`, and then
 *          re-acquires `mMutex` to clear `mProcessingFlag` and advance `mTaskTail` (wrapping at
 *          `mTaskMaxSize`). When the queue is empty, clears `mBusyFlag`.
 * @see thread_run(), FunctionQueue::clear()
 */
error_t FunctionQueue::task(void)
{
	uint32_t tail;

	if (mTaskTail != mTaskHead)
	{
		// Snapshot current tail index and mark callback execution as in progress.
		mMutex.lock();
		tail = mTaskTail;
		mProcessingFlag = true;
		mMutex.unlock();

		// Execute the queued callback without holding mMutex so it can enqueue new items.
		mError = mTaskFunc[tail](this, mVariable[tail]);

		// Advance tail index after callback completion.
		mMutex.lock();
		mProcessingFlag = false;
		mTaskTail++;
		if (mTaskTail >= mTaskMaxSize)
			mTaskTail = 0;
		mMutex.unlock();
	}
	else
	{
		// Queue is drained; mark idle.
		mMutex.lock();
		mBusyFlag = false;
		mMutex.unlock();
	}

	return mError;
}

/**
 * @details Dedicated worker thread loop spawned by `FunctionQueue::start()`. Continuously
 *          yields while the queue is idle or invokes `task->task()` to execute the next callback.
 *          If a callback returns a non-zero error code, clears remaining pending entries and
 *          invokes `task->callErrorHandler(result)`.
 * @see FunctionQueue::start(), FunctionQueue::task(), FunctionQueue::callErrorHandler()
 */
void thread_run(FunctionQueue *task)
{
	error_t result = error_t::ERROR_NONE;

	while (1)
	{
		if (task->isComplete())
		{
			// Yield while no callbacks are queued.
			thread::yield();
		}
		else
		{
			// Dequeue and run the next callback.
			result = task->task();
		}

		// On error, purge pending callbacks and notify the registered error handler.
		if (result != error_t::ERROR_NONE)
		{
			task->clear();
			task->callErrorHandler(result);
			result = error_t::ERROR_NONE;
		}
	}
}

/**
 * @details Resets `mError` to `ERROR_NONE` and registers `thread_run` with the scheduler via
 *          `thread::add()` if `mThreadId == 0`, returning `FAILED_THREAD_ADDING` if creation fails.
 * @see FunctionQueue::stop(), thread_run()
 */
error_t FunctionQueue::start(void)
{
	error_t result = error_t::ERROR_NONE;

	mMutex.lock();
	mError = error_t::ERROR_NONE;
	// Create the worker thread only if it is not already running.
	if (mThreadId == 0)
		mThreadId = thread::add((void (*)(void *))thread_run, this, mStackSize);
	if(mThreadId < 0)
		result = error_t::FAILED_THREAD_ADDING;
	mMutex.unlock();

	return result;
}

/**
 * @details Removes the worker thread via `thread::remove()` if running, clears `mThreadId`,
 *          and resets both `mTaskTail` and `mTaskHead` to 0 under `mMutex`.
 * @see FunctionQueue::start(), FunctionQueue::clear()
 */
void FunctionQueue::stop(void)
{
	mMutex.lock();
	if (mThreadId)
	{
		thread::remove(mThreadId);
		mThreadId = 0;
	}
	
	// Discard all queued tasks.
	mTaskTail = mTaskHead = 0;

	mMutex.unlock();
}

/**
 * @details Clears pending callbacks under `mMutex`. If a callback is currently executing
 *          (`mProcessingFlag == true`), sets `mTaskTail = 0` and `mTaskHead = 1` so that when
 *          the in-flight `task()` finishes and increments `mTaskTail` to 1, the queue becomes
 *          empty; otherwise resets both indices to 0 immediately.
 * @see FunctionQueue::task(), FunctionQueue::stop()
 */
void FunctionQueue::clear(void)
{
	mMutex.lock();

	if(mProcessingFlag)
	{
		// Leave a 1-slot gap so task()'s post-callback tail increment lands on mTaskHead.
		mTaskTail = 0;
		mTaskHead = 1;
	}
	else
		mTaskTail = mTaskHead = 0;

	mMutex.unlock();
}

/**
 * @details Stores the error callback pointer in `mCallbackErrorHandler`.
 */
void FunctionQueue::setCallbackErrorHandler(void (*callback)(FunctionQueue *fq, error_t errorCode))
{
	mCallbackErrorHandler = callback;
}

/**
 * @details Invokes `mCallbackErrorHandler(this, errorCode)` if a handler has been registered.
 * @see FunctionQueue::setCallbackErrorHandler()
 */
void FunctionQueue::callErrorHandler(error_t errorCode)
{
	if(mCallbackErrorHandler)
		mCallbackErrorHandler(this, errorCode);
}

