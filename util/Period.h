/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_UTIL_PERIOD__H_
#define YSS_UTIL_PERIOD__H_

#include <drv/peripherals.h>
#include <stdint.h>

/**
 * @file Period.h
 * @brief Fixed-interval periodic thread pacing helper class.
 * @author Yoon-Ki Hong
 */

/**
 * @class Period
 * @brief Synchronizes a thread loop to a drift-free periodic timeline in microseconds.
 * @author Yoon-Ki Hong
 * @note
 * Advances an internal target timestamp (`mLastTime`) by `mPeriod` on every `wait()` call
 * and yields the thread until `runtime::getUsec()` passes that target, avoiding cumulative
 * jitter drift across iterations.
 */
class Period
{
	uint64_t mLastTime; ///< Target timestamp of the previous/current period boundary in microseconds.
	uint32_t mPeriod;   ///< Configured period interval in microseconds.

  public:
	/**
	 * @brief Construct a Period timer with a custom interval in microseconds.
	 * @param[in] time Periodic interval duration in microseconds.
	 * @note Call `reset()` before the first `wait()` to anchor the timeline to the current time.
	 * @author Yoon-Ki Hong
	 */
	Period(uint32_t time);

	/**
	 * @brief Construct a Period timer with the default 1,000,000 us (1 second) interval.
	 * @note Call `reset()` before the first `wait()` to anchor the timeline to the current time.
	 * @author Yoon-Ki Hong
	 */
	Period(void);

	/**
	 * @brief Anchor the period reference timestamp (`mLastTime`) to the current system microsecond clock.
	 * @author Yoon-Ki Hong
	 */
	void reset(void);

	/**
	 * @brief Yield the calling thread until the next periodic boundary is reached.
	 * @return Remaining/adjusted microsecond delta relative to the period boundary.
	 * @pre `reset()` should be called once before entering the periodic `wait()` loop.
	 * @warning Do not call from an ISR because waiting invokes `thread::yield()`.
	 * @author Yoon-Ki Hong
	 */
	uint32_t wait(void);

	/**
	 * @brief Change the periodic interval duration and reset the reference timestamp.
	 * @param[in] time New periodic interval duration in microseconds.
	 * @note Automatically calls `reset()` after updating the interval.
	 * @author Yoon-Ki Hong
	 */
	void setPeriod(uint32_t time);
};

#endif

