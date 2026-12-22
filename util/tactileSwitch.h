/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file tactileSwitch.h
 * @brief Debounced tactile switch / push-button handler registration APIs.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_KEY__H_
#define YSS_KEY__H_

#include <drv/mcu.h>
#include <stdint.h>

#if !defined(ERROR_MCU_NOT_ABLE)

/**
 * @namespace tactileSwitch
 * @brief Thread-backed tactile switch debouncing, callback, flag, repeat, and counter utilities.
 * @author Yoon-Ki Hong
 * @note
 * Up to `NUM_OF_YSS_KEY` switch handlers can be registered simultaneously. Each registered
 * handler spawns a dedicated polling thread that monitors the caller-supplied @p trigger
 * predicate, enforces debounce dead-time, and invokes the configured action.
 */
namespace tactileSwitch
{
	/**
	 * @brief Stop and unregister all active tactile switch handlers.
	 * @post All internal switch worker threads are removed and handler count is reset to 0.
	 * @author Yoon-Ki Hong
	 */
	void clear(void);

	/**
	 * @brief Register a push callback triggered once per debounced button press.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[in] handler Callback function invoked once after the press persists for @p deadTime ms.
	 * @param[in] deadTime Debounce duration in milliseconds (default: 50 ms).
	 * @return `true` if registration succeeded; `false` if slot capacity is exceeded or arguments/thread creation failed.
	 * @author Yoon-Ki Hong
	 */
	bool addPushHandler(bool (*trigger)(void), void (*handler)(void), int32_t  deadTime = 50);

	/**
	 * @brief Register a push handler that sets a boolean flag to `true` on each debounced press.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[out] flag Reference to the boolean flag set to `true` when a press is detected.
	 * @param[in] deadTime Debounce duration in milliseconds (default: 50 ms).
	 * @return `true` if registration succeeded; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool addPushHandler(bool (*trigger)(void), bool &flag, int32_t  deadTime = 50);

	/**
	 * @brief Register a release handler that sets a boolean flag to `true` when a debounced press is released.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[out] flag Reference to the boolean flag set to `true` upon button release.
	 * @return `true` if registration succeeded; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool addReleaseHandler(bool (*trigger)(void), bool &flag);

	/**
	 * @brief Register a push callback that repeats periodically while the switch remains held down.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[in] handler Callback function invoked repeatedly while held.
	 * @param[in] repeatDelay Interval between repeated invocations in milliseconds (default: 50 ms).
	 * @return `true` if registration succeeded; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool addHandlerWithRepeat(bool (*trigger)(void), void (*handler)(void), uint32_t repeatDelay = 50);

	/**
	 * @brief Register a press handler that increments an integer variable within `[min, max]`.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[in,out] num Reference to the counter variable to increment.
	 * @param[in] min Minimum wrap-around value when @p cycle is `true`.
	 * @param[in] max Maximum value (clamped or wrapped to @p min when @p cycle is `true`).
	 * @param[in] cycle If `true`, wraps from @p max back to @p min; otherwise clamps at @p max.
	 * @return `true` if registration succeeded; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool addCountUpHandler(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle = false);

	/**
	 * @brief Register an auto-repeating count-up handler for an integer variable within `[min, max]`.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[in,out] num Reference to the counter variable to increment.
	 * @param[in] min Minimum wrap-around value when @p cycle is `true`.
	 * @param[in] max Maximum value.
	 * @param[in] cycle If `true`, wraps from @p max back to @p min; otherwise clamps at @p max.
	 * @param[in] accpetDelay Hold duration in milliseconds before auto-repeat begins (default: 1000 ms).
	 * @param[in] repeatDelay Interval between auto-repeat increments in milliseconds (default: 50 ms).
	 * @return `true` if registration succeeded; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool addCountUpHandlerWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle = false, uint32_t accpetDelay = 1000, uint32_t repeatDelay = 50);

	/**
	 * @brief Register a press handler that decrements an integer variable within `[min, max]`.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[in,out] num Reference to the counter variable to decrement.
	 * @param[in] min Minimum value (clamped or wrapped to @p max when @p cycle is `true`).
	 * @param[in] max Maximum wrap-around value when @p cycle is `true`.
	 * @param[in] cycle If `true`, wraps from @p min back to @p max; otherwise clamps at @p min.
	 * @return `true` if registration succeeded; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool addCountDownHandler(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle = false);

	/**
	 * @brief Register an auto-repeating count-down handler for an integer variable within `[min, max]`.
	 * @param[in] trigger Polling function returning `true` while the switch is pressed.
	 * @param[in,out] num Reference to the counter variable to decrement.
	 * @param[in] min Minimum value.
	 * @param[in] max Maximum wrap-around value when @p cycle is `true`.
	 * @param[in] cycle If `true`, wraps from @p min back to @p max; otherwise clamps at @p min.
	 * @param[in] acceptDelay Hold duration in milliseconds before auto-repeat begins (default: 1000 ms).
	 * @param[in] repeatDelay Interval between auto-repeat decrements in milliseconds (default: 50 ms).
	 * @return `true` if registration succeeded; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool addCountDownHandlerWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle = false, uint32_t acceptDelay = 1000, uint32_t repeatDelay = 50);
}

#endif

#endif

