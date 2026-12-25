/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_PWM__H_
#define YSS_DRV_PWM__H_

#include <drv/peripherals.h>

#if defined(GD32F1) || defined(STM32F1) || defined(STM32F7) || defined(STM32F4) || defined(STM32G4)

typedef TIM_TypeDef			YSS_PWM_Peri;

#elif defined(W7500)

typedef PWM_TypeDef			YSS_PWM_Peri;

#elif defined(__M480_FAMILY) || defined(__M4xx_FAMILY)

typedef TIMER_T				YSS_PWM_Peri;

#else

#define YSS_DRV_PWM_UNSUPPORTED

#endif

#ifndef YSS_DRV_PWM_UNSUPPORTED

#include "Drv.h"
#include <yss/error.h>

/**
 * @file Pwm.h
 * @brief Pulse Width Modulation (PWM) timer driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Pwm
 * @brief Abstract base driver class for timer-based PWM (Pulse Width Modulation) peripherals.
 *
 * Inherits from `Drv` and manages PWM timer frequency, prescaler/TOP configuration,
 * continuous vs. one-pulse output modes, and start/stop control. Channel-specific subclasses
 * (`PwmCh1`–`PwmCh4`) implement per-channel output initialization, TOP querying, and duty
 * cycle updates via normalized float ratios (`setDutyRatio()`) or raw compare counts
 * (`setCompareValue()`).
 *
 * ### Initialization & Duty Control Example
 * @code
 * gpioA.setAsAltFunc(0, Gpio::PA0_TIM2_CH1);
 *
 * pwmCh1.enableClock();
 * pwmCh1.initialize(20000);     // Configure 20 kHz PWM frequency
 * pwmCh1.setDutyRatio(0.5f);    // Set 50% duty cycle
 * pwmCh1.start();               // Start timer counter
 * @endcode
 *
 * @note Supported on STM32, GD32F1, Wiznet W7500, and Nuvoton M480/M4xx targets;
 *       on other targets `YSS_DRV_PWM_UNSUPPORTED` is defined.
 * @author Yoon-Ki Hong
 */
class Pwm : public Drv
{
public:
	/**
	 * @brief Initializes the PWM timer period from a target output frequency.
	 * @param[in] freq Target PWM output frequency in Hz.
	 * @param[in] risingAtMatch Output polarity (false: active High while counter < compare; true: rising at match).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note Actual output frequency depends on timer source clock resolution.
	 */
	error_t initialize(uint32_t freq, bool risingAtMatch = false);
	
	/**
	 * @brief Initializes the PWM timer directly from raw prescaler (PSC) and TOP values.
	 * @param[in] psc Hardware timer prescaler value.
	 * @param[in] top Hardware timer period (TOP / ARR) value.
	 * @param[in] risingAtMatch Output polarity configuration (default: false).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note Target range limits:
	 *       - STM32: `psc` (0..65535), `top` (timer counter bit-width limit).
	 *       - Wiznet W7500x: `psc` (0..63), `top` (`0x00000000`..`0xFFFFFFFF`).
	 *       - Nuvoton M4xx: `psc` (0..255), `top` (`0x000000`..`0xFFFFFF`).
	 */
	error_t initialize(uint32_t psc, uint32_t top, bool risingAtMatch = false);
	
	/**
	 * @brief Updates the PWM output frequency dynamically.
	 * @param[in] freq New target PWM frequency in Hz.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note On some MCUs the timer may be briefly halted internally during reconfiguration.
	 */
	error_t changeFrequency(uint32_t freq);
	
	/**
	 * @brief Configures One-Pulse Mode (single cycle output) versus continuous mode.
	 * @param[in] en True for One-Pulse Mode, false for continuous mode (default behavior).
	 * @pre Must be called after `initialize()`, otherwise `initialize()` may overwrite this setting.
	 */
	void setOnePulse(bool en);
	
	/**
	 * @brief Starts the PWM timer counter.
	 */
	void start(void);
	
	/**
	 * @brief Stops the PWM timer counter.
	 */
	void stop(void);
	
	/**
	 * @brief Gets the current counter maximum (TOP / ARR) value for the PWM period.
	 * @return Counter TOP value corresponding to 100% duty cycle.
	 */
	virtual uint32_t getTopValue(void) = 0;
	
	/**
	 * @brief Sets the PWM duty cycle as a normalized floating-point ratio.
	 * @param[in] ratio Duty cycle ratio from `0.0f` (0%) to `1.0f` (100%).
	 */
	virtual void setDutyRatio(float ratio) = 0;
	
	/**
	 * @brief Sets the raw hardware compare register value directly to control duty cycle.
	 * @param[in] counter Compare register tick count (typically `0` to `getTopValue()`).
	 * @note Call `getTopValue()` first to determine the valid upper bound for `counter`.
	 */
	virtual void setCompareValue(int32_t  counter) = 0 ;

	// The following are internal functions and do not need to be called by the user application.

	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for timer-based PWM drivers.
	 */
	struct setup_t
	{
		YSS_PWM_Peri *dev; ///< Pointer to the hardware timer/PWM peripheral register block.
#if defined(STM32F1) || defined(STM32F4) || defined(STM32F7) || defined(STM32G4) || defined(STM32F0)
		uint8_t bit;       ///< STM32 timer counter bit width (e.g., 16 or 32).
#endif
#if defined(W7500)
		uint8_t index;     ///< W7500 PWM channel index.
#endif
	};

	/**
	 * @brief Legacy constructor accepting a peripheral pointer directly.
	 * @param[in] peri Pointer to the hardware timer peripheral register block.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @deprecated Prefer `Pwm(const Drv::setup_t, const setup_t)`.
	 */
	Pwm(YSS_PWM_Peri *peri, const Drv::setup_t drvSetup);

	/**
	 * @brief Constructs a Pwm base driver instance from setup structures.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup PWM-specific hardware setup configuration.
	 */
	Pwm(const Drv::setup_t drvSetup, const setup_t setup);

  protected:
	YSS_PWM_Peri *mDev; ///< Pointer to the hardware timer peripheral register block.

#if defined(W7500)
	uint8_t mIndex;       ///< W7500-specific PWM channel index.
	bool mRisingAtMatch;  ///< W7500-specific output polarity flag.
#endif

	/**
	 * @brief Configures channel-specific hardware output-compare registers.
	 * @param[in] risingAtMatch Output polarity flag forwarded from `initialize()`.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	virtual error_t initializeChannel(bool risingAtMatch = false) = 0;
};

/**
 * @class PwmCh1
 * @brief PWM Channel 1 driver class.
 *
 * Concrete `Pwm` subclass controlling Compare/Capture Channel 1 output of a shared timer
 * peripheral, allowing independent duty cycle control via `setDutyRatio()` or `setCompareValue()`.
 *
 * @author Yoon-Ki Hong
 */
class PwmCh1 : public Pwm
{
  public:
	/**
	 * @brief Configures Channel 1 output-compare mode and polarity.
	 * @param[in] risingAtMatch Output polarity flag (default: false).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initializeChannel(bool risingAtMatch = false);

	/**
	 * @brief Gets the timer TOP value for Channel 1.
	 * @return Counter TOP value.
	 */
	virtual uint32_t getTopValue(void);

	/**
	 * @brief Sets the Channel 1 duty cycle as a normalized ratio (`0.0f` to `1.0f`).
	 * @param[in] ratio Target duty ratio.
	 */
	virtual void setDutyRatio(float ratio);

	/**
	 * @brief Sets the Channel 1 compare register value directly.
	 * @param[in] counter Target compare tick count.
	 */
	virtual void setCompareValue(int32_t  counter);

	/**
	 * @brief Legacy constructor for PwmCh1 using a peripheral pointer.
	 * @param[in] peri Pointer to the hardware timer peripheral.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	PwmCh1(YSS_PWM_Peri *peri, const Drv::setup_t drvSetup);

	/**
	 * @brief Constructs a PwmCh1 instance using setup structures.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup PWM-specific hardware setup configuration.
	 */
	PwmCh1(const Drv::setup_t drvSetup, const setup_t setup);
};

/**
 * @class PwmCh2
 * @brief PWM Channel 2 driver class.
 *
 * Concrete `Pwm` subclass controlling Compare/Capture Channel 2 output of a shared timer
 * peripheral, allowing independent duty cycle control via `setDutyRatio()` or `setCompareValue()`.
 *
 * @author Yoon-Ki Hong
 */
class PwmCh2 : public Pwm
{
  public:
	/**
	 * @brief Configures Channel 2 output-compare mode and polarity.
	 * @param[in] risingAtMatch Output polarity flag (default: false).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initializeChannel(bool risingAtMatch = false);

	/**
	 * @brief Gets the timer TOP value for Channel 2.
	 * @return Counter TOP value.
	 */
	virtual uint32_t getTopValue(void);

	/**
	 * @brief Sets the Channel 2 duty cycle as a normalized ratio (`0.0f` to `1.0f`).
	 * @param[in] ratio Target duty ratio.
	 */
	virtual void setDutyRatio(float ratio);

	/**
	 * @brief Sets the Channel 2 compare register value directly.
	 * @param[in] counter Target compare tick count.
	 */
	virtual void setCompareValue(int32_t  counter);

	/**
	 * @brief Legacy constructor for PwmCh2 using a peripheral pointer.
	 * @param[in] peri Pointer to the hardware timer peripheral.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	PwmCh2(YSS_PWM_Peri *peri, const Drv::setup_t drvSetup);

	/**
	 * @brief Constructs a PwmCh2 instance using setup structures.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup PWM-specific hardware setup configuration.
	 */
	PwmCh2(const Drv::setup_t drvSetup, const setup_t setup);
};

/**
 * @class PwmCh3
 * @brief PWM Channel 3 driver class.
 *
 * Concrete `Pwm` subclass controlling Compare/Capture Channel 3 output of a shared timer
 * peripheral, allowing independent duty cycle control via `setDutyRatio()` or `setCompareValue()`.
 *
 * @author Yoon-Ki Hong
 */
class PwmCh3 : public Pwm
{
  public:
	/**
	 * @brief Configures Channel 3 output-compare mode and polarity.
	 * @param[in] risingAtMatch Output polarity flag (default: false).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initializeChannel(bool risingAtMatch = false);

	/**
	 * @brief Gets the timer TOP value for Channel 3.
	 * @return Counter TOP value.
	 */
	virtual uint32_t getTopValue(void);

	/**
	 * @brief Sets the Channel 3 duty cycle as a normalized ratio (`0.0f` to `1.0f`).
	 * @param[in] ratio Target duty ratio.
	 */
	virtual void setDutyRatio(float ratio);

	/**
	 * @brief Sets the Channel 3 compare register value directly.
	 * @param[in] counter Target compare tick count.
	 */
	virtual void setCompareValue(int32_t  counter);

	/**
	 * @brief Legacy constructor for PwmCh3 using a peripheral pointer.
	 * @param[in] peri Pointer to the hardware timer peripheral.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	PwmCh3(YSS_PWM_Peri *peri, const Drv::setup_t drvSetup);

	/**
	 * @brief Constructs a PwmCh3 instance using setup structures.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup PWM-specific hardware setup configuration.
	 */
	PwmCh3(const Drv::setup_t drvSetup, const setup_t setup);
};

/**
 * @class PwmCh4
 * @brief PWM Channel 4 driver class.
 *
 * Concrete `Pwm` subclass controlling Compare/Capture Channel 4 output of a shared timer
 * peripheral, allowing independent duty cycle control via `setDutyRatio()` or `setCompareValue()`.
 *
 * @author Yoon-Ki Hong
 */
class PwmCh4 : public Pwm
{
  public:
	/**
	 * @brief Configures Channel 4 output-compare mode and polarity.
	 * @param[in] risingAtMatch Output polarity flag (default: false).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initializeChannel(bool risingAtMatch = false);

	/**
	 * @brief Gets the timer TOP value for Channel 4.
	 * @return Counter TOP value.
	 */
	virtual uint32_t getTopValue(void);

	/**
	 * @brief Sets the Channel 4 duty cycle as a normalized ratio (`0.0f` to `1.0f`).
	 * @param[in] ratio Target duty ratio.
	 */
	virtual void setDutyRatio(float ratio);

	/**
	 * @brief Sets the Channel 4 compare register value directly.
	 * @param[in] counter Target compare tick count.
	 */
	virtual void setCompareValue(int32_t  counter);

	/**
	 * @brief Legacy constructor for PwmCh4 using a peripheral pointer.
	 * @param[in] peri Pointer to the hardware timer peripheral.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	PwmCh4(YSS_PWM_Peri *peri, const Drv::setup_t drvSetup);

	/**
	 * @brief Constructs a PwmCh4 instance using setup structures.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup PWM-specific hardware setup configuration.
	 */
	PwmCh4(const Drv::setup_t drvSetup, const setup_t setup);
};

#endif

#endif

