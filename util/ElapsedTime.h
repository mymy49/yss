/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_UTIL_ELAPSED_TIME__H_
#define YSS_UTIL_ELAPSED_TIME__H_

#include <drv/mcu.h>
#include <yss/Mutex.h>

/**
 * @file ElapsedTime.h
 * @brief Thread-safe elapsed time measurement utility class.
 * @author Yoon-Ki Hong
 */

/**
 * @class ElapsedTime
 * @brief Measures elapsed wall-clock time relative to construction or the last `reset()`.
 * @author Yoon-Ki Hong
 * @note
 * Captures the system microsecond counter (`runtime::getUsec()`) on construction and on each
 * `reset()`. All query and reset operations are serialized via an internal `Mutex`.
 */
class ElapsedTime
{
public:
	/**
	 * @brief Construct an ElapsedTime instance and record the current microsecond timestamp.
	 * @author Yoon-Ki Hong
	 */
	ElapsedTime(void);

	/**
	 * @brief Reset the reference start timestamp to the current system time.
	 * @note Thread-safe (protected by internal `mMutex`).
	 * @author Yoon-Ki Hong
	 */
	void reset(void);

	/**
	 * @brief Return the elapsed time since construction or the last `reset()` in microseconds.
	 * @return Elapsed duration in microseconds (truncated to 32 bits).
	 * @note Thread-safe (protected by internal `mMutex`).
	 * @author Yoon-Ki Hong
	 */
	uint32_t getUsec(void);

	/**
	 * @brief Return the elapsed time since construction or the last `reset()` in milliseconds.
	 * @return Elapsed duration in milliseconds.
	 * @note Thread-safe (protected by internal `mMutex`).
	 * @author Yoon-Ki Hong
	 */
	uint32_t getMsec(void);

	/**
	 * @brief Return the elapsed time since construction or the last `reset()` in seconds.
	 * @return Elapsed duration in seconds.
	 * @note Thread-safe (protected by internal `mMutex`).
	 * @author Yoon-Ki Hong
	 */
	uint32_t getSec(void);

private:
	Mutex mMutex;        ///< Mutex protecting concurrent access to `mStartTime`.
	uint64_t mStartTime; ///< Reference start timestamp in microseconds.
};

#endif