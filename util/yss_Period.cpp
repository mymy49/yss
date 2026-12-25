/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <util/Period.h>
#include <util/runtime.h>
#include <yss/scheduler.h>

/**
 * @details Sets `mPeriod` to 1,000,000 us (1 second) and initializes `mLastTime` to 0.
 */
Period::Period(void)
{
	mPeriod = 1000000;
	mLastTime = 0;
}

/**
 * @details Stores @p time as the microsecond period and initializes `mLastTime` to 0.
 */
Period::Period(uint32_t time)
{
	mPeriod = time;
	mLastTime = 0;
}

/**
 * @details Captures the current system time from `runtime::getUsec()` into `mLastTime`.
 */
void Period::reset(void)
{
	mLastTime = runtime::getUsec();
}

/**
 * @details Advances `mLastTime` by `mPeriod` and repeatedly calls `thread::yield()` until
 *          `runtime::getUsec()` exceeds `mLastTime`. Returns `(mLastTime - thisTime + mPeriod)`.
 * @see Period::reset(), runtime::getUsec()
 */
uint32_t Period::wait(void)
{
	uint64_t thisTime;

	// Advance target deadline by one period interval.
	mLastTime += mPeriod;
	do
	{
		// Yield CPU to other threads until the target microsecond deadline passes.
		thread::yield();
		thisTime = runtime::getUsec();
	} while (mLastTime >= thisTime);

	return (uint32_t)(mLastTime - thisTime + mPeriod);
}

/**
 * @details Updates `mPeriod` to @p time and calls `reset()` to re-anchor `mLastTime`.
 * @see Period::reset()
 */
void Period::setPeriod(uint32_t time)
{
	mPeriod = time;
	reset();
}

