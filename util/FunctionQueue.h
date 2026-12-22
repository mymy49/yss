/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_FQ__H_
#define YSS_FQ__H_

#include <yss/scheduler.h>
#include <yss/error.h>

/**
 * @file FunctionQueue.h
 * @brief Sequential asynchronous function execution queue class.
 * @author Yoon-Ki Hong
 */

/**
 * @class FunctionQueue
 * @brief Thread-safe FIFO queue that executes registered function callbacks sequentially on a worker thread.
 * @author Yoon-Ki Hong
 * @note
 * Inherits from `Mutex` (`<yss/Mutex.h>`) for optional external locking while maintaining an
 * internal mutex for queue head/tail synchronization. Callbacks are enqueued via `add()` and
 * executed in order once `start()` spawns the worker thread. If any callback returns a status
 * other than `error_t::ERROR_NONE`, remaining queued tasks are cleared and the optional error
 * callback registered via `setCallbackErrorHandler()` is invoked.
 */
class FunctionQueue : public Mutex
{
  public:
	/**
	 * @brief Construct a FunctionQueue with the given queue depth and worker stack size.
	 * @param[in] depth Maximum number of function entries the circular queue can hold.
	 * @param[in] stackSize Stack size in bytes allocated for the worker thread (default: 2048).
	 * @author Yoon-Ki Hong
	 */
	FunctionQueue(uint16_t depth, int32_t  stackSize = 2048);
	
	/**
	 * @brief Destroy the FunctionQueue and release its dynamically allocated callback arrays.
	 * @pre Call `stop()` before destroying the object if the worker thread is running.
	 * @author Yoon-Ki Hong
	 */
	~FunctionQueue(void);
	
	/**
	 * @brief Enqueue a task callback with an optional user data pointer.
	 * @param[in] func Callback function receiving `(FunctionQueue*, void*)` and returning `error_t`.
	 * @param[in] var Optional opaque context pointer passed to @p func (default: `nullptr`).
	 * @warning Does not check for queue full overflow; ensure pending items stay below `depth`.
	 * @author Yoon-Ki Hong
	 */
	void add(error_t (*func)(FunctionQueue *, void *), void *var = 0);
	
	/**
	 * @brief Enqueue a task callback that takes only the `FunctionQueue*` parameter.
	 * @param[in] func Callback function receiving `(FunctionQueue*)` and returning `error_t`.
	 * @warning Does not check for queue full overflow; ensure pending items stay below `depth`.
	 * @author Yoon-Ki Hong
	 */
	void add(error_t (*func)(FunctionQueue *));
	
	/**
	 * @brief Start the internal worker thread to execute queued callbacks.
	 * @return `error_t::ERROR_NONE` on success, or `error_t::FAILED_THREAD_ADDING` on failure.
	 * @note Registered functions do not execute until `start()` has been called.
	 * @author Yoon-Ki Hong
	 */
	error_t start(void);
	
	/**
	 * @brief Immediately stop the worker thread and discard all pending queued callbacks.
	 * @post `mThreadId` is cleared to 0 and queue head/tail indices are reset to 0.
	 * @author Yoon-Ki Hong
	 */
	void stop(void);

	/**
	 * @brief Discard all pending queued callbacks while allowing an in-flight callback to finish.
	 * @author Yoon-Ki Hong
	 */
	void clear(void);

	/**
	 * @brief Check whether all queued callbacks have completed execution.
	 * @return `true` if the queue is idle; `false` if pending or active work remains.
	 * @author Yoon-Ki Hong
	 */
	bool isComplete(void);

	/**
	 * @brief Register an error handler invoked whenever a queued callback returns a non-zero `error_t`.
	 * @param[in] callback Error callback receiving `(FunctionQueue*, error_t)`, or `nullptr` to disable.
	 * @author Yoon-Ki Hong
	 */
	void setCallbackErrorHandler(void (*callback)(FunctionQueue *fq, error_t errorCode));

	/**
	 * @brief Dequeue and execute the next pending callback (internal worker entry helper).
	 * @return `error_t` returned by the executed callback (or last stored error if queue is empty).
	 * @note Internal system method invoked by the worker thread; do not call from application code.
	 * @author Yoon-Ki Hong
	 */
	error_t task(void);

	/**
	 * @brief Invoke the registered error callback with the given error code (internal helper).
	 * @param[in] errorCode Non-zero error code returned by a failed task callback.
	 * @note Internal system method invoked by the worker thread; do not call from application code.
	 * @author Yoon-Ki Hong
	 */
	void callErrorHandler(error_t errorCode);

private :
	error_t (**mTaskFunc)(FunctionQueue *task, void *var);              ///< Circular array of queued callback pointers.
	void **mVariable;                                                   ///< Circular array of per-callback user argument pointers.
	int32_t mThreadId;                                                  ///< Scheduler thread ID of the worker thread (0 if stopped).
	int32_t mStackSize;                                                 ///< Stack size in bytes for the worker thread.
	error_t mError;                                                     ///< Most recent error code returned by a task callback.
	uint16_t mTaskMaxSize, mTaskHead, mTaskTail;                        ///< Queue capacity, write index, and read index.
	bool mBusyFlag, mProcessingFlag;                                    ///< Busy state and active-callback execution flags.
	Mutex mMutex;                                                       ///< Internal mutex guarding queue indices and flags.
	void (*mCallbackErrorHandler)(FunctionQueue *fq, error_t errorCode);///< Optional error handler callback pointer.
};

#endif