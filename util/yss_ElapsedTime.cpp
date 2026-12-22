/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <util/ElapsedTime.h>
#include <util/runtime.h>
#include <yss/scheduler.h>

/**
 * @details Captures the initial microsecond timestamp from `runtime::getUsec()` into `mStartTime`.
 */
ElapsedTime::ElapsedTime(void)
{
	mStartTime = runtime::getUsec();
}

/**
 * @details Updates `mStartTime` to the current `runtime::getUsec()` while holding `mMutex`.
 * @see runtime::getUsec()
 */
void ElapsedTime::reset(void)
{
	mMutex.lock();
	mStartTime = runtime::getUsec();
	mMutex.unlock();
}

/**
 * @details Computes `runtime::getUsec() - mStartTime` under `mMutex` and returns the
 *          difference cast to `uint32_t`.
 * @see ElapsedTime::reset()
 */
uint32_t ElapsedTime::getUsec(void)
{
	uint32_t time;
	mMutex.lock();
	time = runtime::getUsec() - mStartTime;
	mMutex.unlock();
	return time;
}

/**
 * @details Computes elapsed microseconds under `mMutex` and divides by 1,000 to return milliseconds.
 * @see ElapsedTime::getUsec()
 */
uint32_t ElapsedTime::getMsec(void)
{
	uint32_t time;
	mMutex.lock();
	time = (runtime::getUsec() - mStartTime) / 1000;
	mMutex.unlock();
	return time;
}

/**
 * @details Computes elapsed microseconds under `mMutex` and divides by 1,000,000 to return seconds.
 * @see ElapsedTime::getUsec()
 */
uint32_t ElapsedTime::getSec(void)
{
	uint32_t time;
	mMutex.lock();
	time = (runtime::getUsec() - mStartTime) / 1000000;
	mMutex.unlock();
	return time;
}