/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_DAC__H_
#define YSS_DRV_DAC__H_

#include <drv/mcu.h>

#if defined (STM32F4) || defined(STM32F7)

typedef DAC_TypeDef				YSS_DAC_Peri;

#else

#define YSS_DRV_DAC_UNSUPPORTED
typedef volatile uint32_t		YSS_DAC_Peri;

#endif

#include "Drv.h"

/**
 * @file Dac.h
 * @brief DAC (Digital-to-Analog Converter) driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Dac
 * @brief Driver class for dual-channel hardware DAC (Digital-to-Analog Converter) peripherals.
 *
 * Inherits from `Drv` and provides initialization, per-channel enable control, and
 * output level updates for 2-channel DAC peripherals (e.g., STM32F4/F7). Each channel
 * must be enabled individually after `initialize()` before setting output values.
 *
 * ### Initialization Flow
 * 1. Configure the GPIO pin for the target DAC channel as analog via `Gpio::setAsAnalog()`.
 * 2. Supply clock to the DAC peripheral via `enableClock()`.
 * 3. Call `initialize()` to configure basic DAC peripheral defaults.
 * 4. Enable the desired channel via `enableChannel1()` or `enableChannel2()`.
 *
 * ### Usage Example
 * @code
 * gpioA.setAsAnalog(4); // Configure GPIOA pin 4 as analog output for DAC channel 1
 *
 * dac1.enableClock();
 * dac1.initialize();
 * dac1.enableChannel1();
 *
 * dac1.setOutputChannel1(123); // Output analog voltage corresponding to 12-bit code 123
 * @endcode
 *
 * @note Calling `enableInterrupt()` has no functional effect on this DAC driver.
 * @author Yoon-Ki Hong
 */
class Dac : public Drv
{
public:
	/**
	 * @brief Initializes the DAC peripheral with baseline configuration.
	 * @note Individual channels remain disabled until `enableChannel1()` or `enableChannel2()` is called.
	 */
	void initialize(void);

	/**
	 * @brief Enables or disables DAC Channel 1 output.
	 * @param[in] en True to enable Channel 1, false to disable it (default: true).
	 */
	void enableChannel1(bool en = true);

	/**
	 * @brief Enables or disables DAC Channel 2 output.
	 * @param[in] en True to enable Channel 2, false to disable it (default: true).
	 */
	void enableChannel2(bool en = true);
	
	/**
	 * @brief Sets the digital code driving DAC Channel 1 analog output.
	 * @param[in] value Output DAC code (typically 12-bit right-aligned, 0 to 4095).
	 */
	void setOutputChannel1(uint16_t value);

	/**
	 * @brief Sets the digital code driving DAC Channel 2 analog output.
	 * @param[in] value Output DAC code (typically 12-bit right-aligned, 0 to 4095).
	 */
	void setOutputChannel2(uint16_t value);

	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for the DAC driver.
	 */
	struct setup_t
	{
		YSS_DAC_Peri *dev; ///< Pointer to the hardware DAC peripheral register block.
	};

	/**
	 * @brief Constructs a Dac driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup DAC-specific peripheral setup configuration.
	 */
	Dac(const Drv::setup_t drvSetup, const setup_t setup);

private:
	YSS_DAC_Peri *mDev; ///< Pointer to the hardware DAC peripheral register block.
};

#endif

