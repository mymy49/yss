/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_UTIL_TIMEOUT__H_
#define YSS_UTIL_TIMEOUT__H_

#include <drv/mcu.h>
#include <stdint.h>

/**
 * @file Timeout.h
 * @brief Non-blocking millisecond timeout deadline tracker.
 * @author Yoon-Ki Hong
 */

/**
 * @class Timeout
 * @brief Tracks a millisecond deadline against `runtime::getMsec()` for non-blocking polling loops.
 * @author Yoon-Ki Hong
 * @note
 * Computes an expiration timestamp (`mEndTime`) on construction or `reset()`. Callers poll
 * `isTimeout()` inside waiting loops or state machines to detect when the time budget has expired.
 */
class Timeout
{
#if !(defined(__CORE_CM0PLUS_H_GENERIC) || defined(__CORE_CM0_H_GENERIC))
	uint64_t mEndTime; ///< Expiration deadline timestamp in milliseconds (64-bit).
#else
	uint32_t mEndTime; ///< Expiration deadline timestamp in milliseconds (32-bit on Cortex-M0/M0+).
#endif
	uint32_t mTimeout; ///< Configured timeout duration in milliseconds used by parameterless `reset()`.
  public:
	/**
	 * @brief Default-construct a Timeout with its deadline set to the current time (immediately expired).
	 * @note Call `reset(uint32_t)` to arm a duration before calling parameterless `reset()`.
	 * @author Yoon-Ki Hong
	 */
	Timeout(void);

	/**
	 * @brief Construct a Timeout armed to expire after @p timeout milliseconds.
	 * @param[in] timeout Timeout duration in milliseconds.
	 * @author Yoon-Ki Hong
	 */
	Timeout(uint32_t timeout);

	/**
	 * @brief Re-arm the deadline to `runtime::getMsec() + mTimeout` using the previously configured duration.
	 * @pre A timeout duration must have been configured via `Timeout(uint32_t)` or `reset(uint32_t)`.
	 * @author Yoon-Ki Hong
	 */
	void reset(void);

	/**
	 * @brief Re-arm the deadline with a new timeout duration in milliseconds.
	 * @param[in] timeout New timeout duration in milliseconds.
	 * @author Yoon-Ki Hong
	 */
	void reset(uint32_t timeout);

	/**
	 * @brief Check whether the configured deadline has been reached or passed.
	 * @return `true` if `runtime::getMsec() >= mEndTime`; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool isTimeout(void);

};

#endif