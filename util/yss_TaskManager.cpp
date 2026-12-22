// Implementation of TaskManager multi-worker task switching utility.

#include <util/TaskManager.h>
#include <yss/hmalloc.h>

/**
 * @details Allocates the `worker_t` descriptor array of length @p maxCount, resets worker
 *          thread IDs and counters, and activates the inherited `Trigger` with a 1024-byte stack.
 */
TaskManager::TaskManager(int16_t maxCount)
{
	mWorker = new worker_t[maxCount];
	mWorker1Id = mWorker2Id = mWorker3Id = 0;
	mMaxCount = maxCount;
	mCount = 0;
	mUpdateIndex = 0;
	mResetter = nullptr;

	// Activate the internal trigger task responsible for safe worker thread transitions.
	activateTrigger(1024);
}

/**
 * @details Frees the dynamically allocated `mWorker` descriptor array.
 * @bug Active worker threads (`mWorker1Id`..`mWorker3Id`) and the internal `Trigger` are not
 *      stopped/deactivated before freeing `mWorker`.
 */
TaskManager::~TaskManager()
{
	delete[] mWorker;
}

/**
 * @details Locks the manager mutex and registers a 1-worker task group if `mCount < mMaxCount`.
 * @see TaskManager::play()
 */
int16_t TaskManager::add(void (*worker)(void*), uint32_t workerStackSize)
{
	int16_t id;
	lock();

	if(mCount < mMaxCount)
	{
		id = mCount++;
		mWorker[id].count = 1;
		mWorker[id].worker1 = worker;
		mWorker[id].worker1StackSize = workerStackSize;
		unlock();
		return id;
	}
	else
	{
		unlock();
		return -1;
	}
}

/**
 * @details Locks the manager mutex and registers a 2-worker task group if `mCount < mMaxCount`.
 * @see TaskManager::play()
 */
int16_t TaskManager::add(void (*worker1)(void*), void (*worker2)(void*), uint32_t worker1StackSize, uint32_t worker2StackSize)
{
	int16_t id;
	lock();

	if(mCount < mMaxCount)
	{
		id = mCount++;
		mWorker[id].count = 2;
		mWorker[id].worker1 = worker1;
		mWorker[id].worker1StackSize = worker1StackSize;
		mWorker[id].worker2 = worker2;
		mWorker[id].worker2StackSize = worker2StackSize;
		unlock();
		return id;
	}
	else
	{
		unlock();
		return -1;
	}
}

/**
 * @details Locks the manager mutex and registers a 3-worker task group if `mCount < mMaxCount`.
 * @see TaskManager::play()
 */
int16_t TaskManager::add(void (*worker1)(void*), void (*worker2)(void*), void (*worker3)(void*), uint32_t worker1StackSize, uint32_t worker2StackSize, uint32_t worker3StackSize)
{
	int16_t id;
	lock();

	if(mCount < mMaxCount)
	{
		id = mCount++;
		mWorker[id].count = 3;
		mWorker[id].worker1 = worker1;
		mWorker[id].worker1StackSize = worker1StackSize;
		mWorker[id].worker2 = worker2;
		mWorker[id].worker2StackSize = worker2StackSize;
		mWorker[id].worker3 = worker3;
		mWorker[id].worker3StackSize = worker3StackSize;
		unlock();
		return id;
	}
	else
	{
		unlock();
		return -1;
	}
}

/**
 * @details Latches the target task group ID and per-worker arguments under `Mutex::lock()`,
 *          then fires the internal trigger via `runTrigger()` to perform the switch asynchronously.
 * @bug Does not bounds-check @p id against `[0, mCount)` before triggering.
 * @see TaskManager::trigger()
 */
void TaskManager::play(int16_t id, void *var1, void *var2, void *var3)
{
	lock();
	mUpdateIndex = id;
	mVar1 = var1;
	mVar2 = var2;
	mVar3 = var3;
	runTrigger();
	unlock();
}

/**
 * @details Stores the pre-transition resetter callback pointer in `mResetter`.
 */
void TaskManager::setResetter(void (*resetter)())
{
	mResetter = resetter;
}

/**
 * @details Executes inside the `Trigger` context whenever `play()` fires:
 *          1. Acquires the manager mutex and calls `mResetter()` if registered.
 *          2. Removes each previously running worker thread (`mWorker1Id`..`mWorker3Id`) via
 *             `thread::remove()` and spawns the corresponding worker(s) configured for `mUpdateIndex`.
 * @see TaskManager::play(), thread::remove(), thread::add()
 */
void TaskManager::trigger(void)
{
	lock();
	// Invoke optional user cleanup callback prior to replacing active worker threads.
	if(mResetter != nullptr)
		mResetter();

	// Replace worker 1 thread.
	if(mWorker1Id > 0)
	{
		thread::remove(mWorker1Id);
		mWorker1Id = 0;
	}
	if(mWorker[mUpdateIndex].count > 0)
		mWorker1Id = thread::add(mWorker[mUpdateIndex].worker1, mVar1, mWorker[mUpdateIndex].worker1StackSize);

	// Replace worker 2 thread.
	if(mWorker2Id > 0)
	{
		thread::remove(mWorker2Id);
		mWorker2Id = 0;
	}
	if(mWorker[mUpdateIndex].count > 1)
		mWorker2Id = thread::add(mWorker[mUpdateIndex].worker2, mVar2, mWorker[mUpdateIndex].worker2StackSize);

	// Replace worker 3 thread.
	if(mWorker3Id > 0)
	{
		thread::remove(mWorker3Id);
		mWorker3Id = 0;
	}
	if(mWorker[mUpdateIndex].count > 2)
		mWorker3Id = thread::add(mWorker[mUpdateIndex].worker3, mVar3, mWorker[mUpdateIndex].worker3StackSize);
	unlock();
}
