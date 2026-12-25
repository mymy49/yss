/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_TIMER__H_
#define YSS_DRV_TIMER__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file Timer.h
 * @brief General-purpose hardware Timer base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Timer
 * @brief Abstract base driver class for general-purpose hardware timer peripherals.
 *
 * Inherits from `Drv` and defines the portable interface for configuring periodic or
 * one-pulse timer interrupts, dynamically updating timer frequency, reading raw counter
 * ticks, and dispatching hardware update interrupts to a user-registered ISR callback.
 *
 * ### Initialization Example
 * @code
 * void onTimerUpdate(void)
 * {
 *     // Execute fast ISR work only (no context-switching calls)
 * }
 *
 * timer2.enableClock();
 * timer2.initialize(1000);               // 1 kHz (1 ms update interval)
 * timer2.setIsrForUpdate(onTimerUpdate); // Register update ISR callback
 * timer2.enableInterrupt();
 * timer2.start();
 * @endcode
 *
 * @warning The callback registered with `setIsrForUpdate()` executes directly inside the
 *          hardware interrupt context. Calling any blocking or context-switching API
 *          (such as `thread::yield()` or `Mutex::lock()`) inside it is strictly forbidden.
 * @author Yoon-Ki Hong
 */
class Timer : public Drv
{
public:
	/**
	 * @brief Constructs a Timer base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	Timer(const Drv::setup_t drvSetup);

	/**
	 * @brief Initializes the timer prescaler and reload period for the target update frequency.
	 * @param[in] freq Desired timer update frequency in Hz.
	 * @return `error_t::ERROR_NONE` on success, or an error code if the frequency cannot be met.
	 * @note Actual frequency may deviate slightly depending on the timer clock source resolution.
	 */
	virtual error_t initialize(uint32_t freq) = 0;

	/**
	 * @brief Registers the ISR callback invoked on each timer update (overflow/match) interrupt.
	 * @param[in] isr Pointer to the ISR callback function (or `nullptr` to unregister).
	 * @warning Do not call context-switching APIs inside `isr`; refer to `yss.h` for ISR rules.
	 */
	void setIsrForUpdate(void (*isr)(void));

	/**
	 * @brief Configures One-Pulse Mode (stop after a single cycle) versus periodic mode.
	 * @param[in] en True for one-pulse mode, false for continuous periodic operation.
	 * @pre Call after `initialize()` so initialization does not overwrite this mode.
	 */
	virtual void setOnePulse(bool en) = 0;
	
	/**
	 * @brief Starts the hardware timer counter.
	 */
	virtual void start(void) = 0;
	
	/**
	 * @brief Stops the hardware timer counter.
	 */
	virtual void stop(void) = 0;
	
	/**
	 * @brief Dynamically updates the timer operating frequency.
	 * @param[in] freq New target update frequency in Hz.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note Some MCUs may briefly stop the timer internally while updating dividers.
	 */
	virtual error_t changeFrequency(uint32_t freq) = 0;

	/**
	 * @brief Reads the current raw count value from the hardware timer counter register.
	 * @return Current hardware counter register value.
	 */
	virtual uint32_t getCounterValue(void) = 0;

	/**
	 * @brief Internal update-interrupt dispatcher invoked from the hardware timer ISR vector.
	 * @warning System function — do not call directly from user application code.
	 */
	void isrUpdate(void);

protected :
	void (*mIsrUpdate)(void); ///< Pointer to the registered timer update ISR callback.
};

#endif

