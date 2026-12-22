/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Gpio.h
 * @brief GPIO (General Purpose Input/Output) driver selector and `pin_t` definition header file.
 *
 * Includes the target-specific GPIO driver class definition based on the active MCU macro
 * (STM32, GD32, Nuvoton M480/M4xx/M25x/MA35H0, MAX32665, or nRF52840) and defines the
 * portable `pin_t` port+pin pair structure used by higher-level drivers (e.g., SPI chip
 * select or SDMMC card-detect pins).
 *
 * ### Usage Example (Output Configuration)
 * @code
 * gpioA.setAsOutput(0, Gpio::PUSH_PULL, Gpio::SLEWRATE_NORMAL);
 * gpioA.setOutput(0, true);  // Drive PA0 high
 * gpioA.setOutput(0, false); // Drive PA0 low
 * @endcode
 *
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_GPIO__H_
#define YSS_DRV_GPIO__H_

#include <stdint.h>
#include "Drv.h"
#include <yss/error.h>

class Gpio;

/**
 * @struct pin_t
 * @brief Structure representing a specific GPIO pin mapping.
 */
typedef struct
{
	Gpio *port; ///< Pointer to the GPIO port instance.
	uint8_t pin; ///< GPIO pin number index.
}pin_t;

// GPIO class definition selection depending on target MCU
#if defined(STM32F7) || defined(STM32F1) || defined(STM32F4) || defined(STM32F0) || defined(GD32F1) || defined(STM32G4)
#include <drv/class_gpio_stm32.h>
#elif defined(__M480_FAMILY) || defined(__M4xx_FAMILY) || defined(__M25x_FAMILY) || defined(__MA35H0_FAMILY)
#include <drv/NuvotonGpio.h>
#elif defined(__MAX32665_FAMILY)
#include <drv/Max32665Gpio.h>
#elif defined(NRF52840_XXAA)
#include <drv/nRF52_Gpio.h>
#else

/**
 * @class Gpio
 * @brief Fallback stub GPIO driver class compiled when no supported MCU target is defined.
 *
 * Inherits from `Drv` and provides minimal no-op stubs so generic headers referencing
 * `Gpio` can parse on unsupported targets.
 *
 * @author Yoon-Ki Hong
 */
class Gpio : public Drv
{
public:
	/**
	 * @brief Sets the output logic state of the specified pin.
	 * @param[in] pin Pin number (0 ~ 15).
	 * @param[in] data Output logic level (true for High, false for Low).
	 */
	void setOutput(uint8_t pin, bool data) {}

	/**
	 * @brief Reads the input logic state of the specified pin.
	 * @param[in] pin Pin number (0 ~ 15).
	 * @return True if pin state is High, false if Low (always false in stub).
	 */
	bool getInputData(uint8_t pin) { return false; }
	
	/**
	 * @brief Constructs a fallback Gpio stub instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup Target-specific GPIO setup configuration.
	 */
	Gpio(const Drv::setup_t drvSetup, const setup_t setup) {}

	/**
	 * @brief Fallback GPIO interrupt service routine stub.
	 */
	void isr(void) {}

private:
};

#endif

#endif

