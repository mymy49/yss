/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <util/Timeout.h>
#include <util/runtime.h>
#include <yss/scheduler.h>

/**
 * @details Records `mTimeout = timeout` and computes `mEndTime = runtime::getMsec() + timeout`.
 */
Timeout::Timeout(uint32_t timeout)
{
	mEndTime = runtime::getMsec() + timeout;
	mTimeout = timeout;
}

/**
 * @details Initializes `mEndTime` to the current millisecond timestamp (`runtime::getMsec()`).
 * @bug Leaves `mTimeout` uninitialized; calling parameterless `reset()` before `reset(uint32_t)`
 *      adds an indeterminate duration.
 */
Timeout::Timeout(void)
{
	mEndTime = runtime::getMsec();
}

/**
 * @details Recomputes `mEndTime` as `runtime::getMsec() + mTimeout`.
 */
void Timeout::reset(void)
{
	mEndTime = runtime::getMsec() + mTimeout;
}

/**
 * @details Updates `mTimeout` and recomputes `mEndTime` as `runtime::getMsec() + timeout`.
 */
void Timeout::reset(uint32_t timeout)
{
	mEndTime = runtime::getMsec() + timeout;
	mTimeout = timeout;
}

/**
 * @details Compares `mEndTime` against the current `runtime::getMsec()` counter.
 * @see runtime::getMsec()
 */
bool Timeout::isTimeout(void)
{
	return mEndTime <= runtime::getMsec();
}
