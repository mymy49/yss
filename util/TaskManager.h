/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_UTIL_DIPLAY_PAGE_MANAGER__H_
#define YSS_UTIL_DIPLAY_PAGE_MANAGER__H_

#include <stdint.h>
#include <yss/Mutex.h>
#include <yss/Trigger.h>

/**
 * @file TaskManager.h
 * @brief Multi-worker task group manager supporting atomic transitions between task sets.
 * @author Yoon-Ki Hong
 */

/**
 * @class TaskManager
 * @brief Manages registered groups of 1 to 3 worker threads and transitions cleanly between them.
 * @author Yoon-Ki Hong
 * @note
 * Privately inherits from `Mutex` (`<yss/Mutex.h>`) and `Trigger` (`<yss/Trigger.h>`).
 * Calling `play()` schedules an asynchronous transition on the internal trigger task so that
 * even a worker thread currently managed by `TaskManager` can safely request a switch: the
 * trigger invokes the optional resetter callback, stops all previously active worker threads,
 * and launches the worker threads registered for the requested task ID.
 */
class TaskManager : private Mutex, private Trigger
{
public:
	/**
	 * @brief Construct a TaskManager capable of storing up to @p maxCount task groups.
	 * @param[in] maxCount Maximum number of task groups that can be registered via `add()`.
	 * @note Allocates the internal worker descriptor table and activates the internal transition trigger.
	 * @author Yoon-Ki Hong
	 */
	TaskManager(int16_t maxCount);

	/**
	 * @brief Destroy the TaskManager and release its worker descriptor table.
	 * @author Yoon-Ki Hong
	 */
	~TaskManager();

	/**
	 * @brief Register a task group consisting of 1 worker thread.
	 * @param[in] worker Entry function for worker 1.
	 * @param[in] workerStackSize Stack size in bytes for worker 1 (default: 512).
	 * @return Zero-based task ID on success, or `-1` if the table is full.
	 * @author Yoon-Ki Hong
	 */
	int16_t add(void (*worker)(void*), uint32_t workerStackSize = 512);

	/**
	 * @brief Register a task group consisting of 2 concurrent worker threads.
	 * @param[in] worker1 Entry function for worker 1.
	 * @param[in] worker2 Entry function for worker 2.
	 * @param[in] worker1StackSize Stack size in bytes for worker 1 (default: 512).
	 * @param[in] worker2StackSize Stack size in bytes for worker 2 (default: 512).
	 * @return Zero-based task ID on success, or `-1` if the table is full.
	 * @author Yoon-Ki Hong
	 */
	int16_t add(void (*worker1)(void*), void (*worker2)(void*), uint32_t worker1StackSize = 512, uint32_t worker2StackSize = 512);

	/**
	 * @brief Register a task group consisting of 3 concurrent worker threads.
	 * @param[in] worker1 Entry function for worker 1.
	 * @param[in] worker2 Entry function for worker 2.
	 * @param[in] worker3 Entry function for worker 3.
	 * @param[in] worker1StackSize Stack size in bytes for worker 1 (default: 512).
	 * @param[in] worker2StackSize Stack size in bytes for worker 2 (default: 512).
	 * @param[in] worker3StackSize Stack size in bytes for worker 3 (default: 512).
	 * @return Zero-based task ID on success, or `-1` if the table is full.
	 * @author Yoon-Ki Hong
	 */
	int16_t add(void (*worker1)(void*), void (*worker2)(void*), void (*worker3)(void*), uint32_t worker1StackSize = 512, uint32_t worker2StackSize = 512, uint32_t worker3StackSize = 512);

	/**
	 * @brief Request a transition to the registered task group identified by @p id.
	 * @param[in] id Registered task group ID returned by `add()`.
	 * @param[in] var1 Optional argument passed to worker 1 (default: `nullptr`).
	 * @param[in] var2 Optional argument passed to worker 2 (default: `nullptr`).
	 * @param[in] var3 Optional argument passed to worker 3 (default: `nullptr`).
	 * @pre @p id must be in the range `[0, registered count)`.
	 * @note Executes asynchronously inside the internal `Trigger` context so active workers can safely call `play()`.
	 * @author Yoon-Ki Hong
	 */
	void play(int16_t id, void *var1 = 0, void *var2 = 0, void *var3 = 0);

	/**
	 * @brief Register an optional callback invoked before tearing down and switching worker threads.
	 * @param[in] resetter Pointer to the resetter callback function, or `nullptr` to disable.
	 * @author Yoon-Ki Hong
	 */
	void setResetter(void (*resetter)());

private:
	int16_t mMaxCount, mCount, mUpdateIndex;     ///< Table capacity, registered count, and pending task ID.
	uint32_t mStackSize;                         ///< Reserved stack size field.
	threadId_t mWorker1Id, mWorker2Id, mWorker3Id; ///< Active scheduler thread IDs for up to 3 workers.
	void *mVar1, *mVar2, *mVar3;                 ///< Arguments forwarded to workers on the next transition.
	void (*mResetter)();                         ///< Optional pre-transition cleanup callback.

	/**
	 * @struct worker_t
	 * @brief Descriptor storing entry functions and stack sizes for a registered task group.
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t count;             ///< Number of workers in this task group (1..3).
		void (*worker1)(void*);    ///< Entry point for worker 1.
		uint32_t worker1StackSize; ///< Stack size in bytes for worker 1.
		void (*worker2)(void*);    ///< Entry point for worker 2.
		uint32_t worker2StackSize; ///< Stack size in bytes for worker 2.
		void (*worker3)(void*);    ///< Entry point for worker 3.
		uint32_t worker3StackSize; ///< Stack size in bytes for worker 3.
	}worker_t;

	worker_t *mWorker; ///< Dynamically allocated array of registered task group descriptors.

	/**
	 * @brief Internal `Trigger` override that tears down active workers and spawns the target task group.
	 * @author Yoon-Ki Hong
	 */
	void trigger(void) override;
};

#endif


