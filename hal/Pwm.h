/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Pwm.h
 * @brief Hardware Abstraction Layer (HAL) interface for Pulse Width Modulation (PWM) channels.
 * @author Yoon-Ki Hong
 */

#ifndef	YSS_HAL_PWM__H_
#define	YSS_HAL_PWM__H_

#include <yss/Mutex.h>
#include <yss/error.h>

/**
 * @class Pwm
 * @brief Abstract HAL base class defining frequency, start/stop, and duty-cycle control for a PWM channel.
 * @author Yoon-Ki Hong
 * @note
 * Concrete timer/PWM peripheral drivers implement these pure virtual methods to expose a
 * uniform interface across MCUs. Channel marker subclasses (`PwmCh0`..`PwmCh3`) distinguish
 * individual channels on multi-channel timer peripherals.
 */
class Pwm
{
public :
	/**
	 * @brief Change the PWM output carrier frequency.
	 * @param[in] freq Desired PWM frequency in Hz.
	 * @return `error_t::ERROR_NONE` on success, or an error code if @p freq cannot be generated.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t changeFrequency(uint32_t freq) = 0;
	
	/**
	 * @brief Start PWM waveform generation on the channel.
	 * @author Yoon-Ki Hong
	 */
	virtual void start(void) = 0;

	/**
	 * @brief Stop PWM waveform generation on the channel.
	 * @author Yoon-Ki Hong
	 */
	virtual void stop(void) = 0;

	/**
	 * @brief Return the current auto-reload (TOP/period) counter value.
	 * @return Maximum counter period value corresponding to 100% duty cycle.
	 * @author Yoon-Ki Hong
	 */
	virtual uint32_t getTopValue(void) = 0;

	/**
	 * @brief Set the PWM output duty cycle as a normalized floating-point ratio.
	 * @param[in] ratio Duty ratio in the range `[0.0f, 1.0f]`.
	 * @author Yoon-Ki Hong
	 */
	virtual void setDutyRatio(float ratio) = 0;

	/**
	 * @brief Set the raw compare register value directly.
	 * @param[in] counter Raw compare count (`0` to `getTopValue()`).
	 * @author Yoon-Ki Hong
	 */
	virtual void setCompareValue(uint32_t  counter) = 0;
};

/**
 * @class PwmCh0
 * @brief Channel-0 specialization tag inheriting from `Pwm`.
 * @author Yoon-Ki Hong
 */
class PwmCh0 : public Pwm
{

};

/**
 * @class PwmCh1
 * @brief Channel-1 specialization tag inheriting from `Pwm`.
 * @author Yoon-Ki Hong
 */
class PwmCh1 : public Pwm
{

};

/**
 * @class PwmCh2
 * @brief Channel-2 specialization tag inheriting from `Pwm`.
 * @author Yoon-Ki Hong
 */
class PwmCh2 : public Pwm
{

};

/**
 * @class PwmCh3
 * @brief Channel-3 specialization tag inheriting from `Pwm`.
 * @author Yoon-Ki Hong
 */
class PwmCh3 : public Pwm
{

};

#endif

