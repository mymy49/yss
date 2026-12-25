/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_I2C__H_
#define YSS_DRV_I2C__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file I2c.h
 * @brief I2C (Inter-Integrated Circuit) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class I2c
 * @brief Abstract base driver class for I2C (Inter-Integrated Circuit) master peripherals.
 *
 * Inherits from `Drv` (including `Mutex` locking) and defines the portable interface for
 * configuring bus speed and performing synchronous-API, interrupt-driven master transmit,
 * receive, and STOP condition generation. On supported platforms (e.g., Nuvoton), transactions
 * yield the calling thread (`thread::yield()`) while waiting for hardware interrupt events.
 *
 * ### Initialization Flow
 * 1. Configure SCL and SDA GPIO pins as alternate functions via `Gpio::setAsAltFunc()`.
 * 2. Supply clock to the I2C peripheral via `enableClock()`.
 * 3. Initialize the bus speed configuration via `initialize()`.
 * 4. Enable the peripheral interrupt via `enableInterrupt()`.
 *
 * ### Usage Example
 * @code
 * gpioB.setAsAltFunc(6, Gpio::PB6_I2C1_SCL);
 * gpioB.setAsAltFunc(7, Gpio::PB7_I2C1_SDA);
 *
 * i2c1.enableClock();
 * I2c::mainConfig_t i2cConfig = { I2c::SPEED_FAST }; // 400 kHz Fast Mode
 * i2c1.initialize(i2cConfig);
 * i2c1.enableInterrupt();
 *
 * // Register write followed by read
 * uint8_t regAddr = 0x10;
 * uint8_t rxData[2];
 * i2c1.lock();
 * if (i2c1.send(0xA0, &regAddr, 1) == error_t::ERROR_NONE)
 * {
 *     i2c1.receive(0xA0, rxData, 2);
 * }
 * i2c1.stop();
 * i2c1.unlock();
 * @endcode
 *
 * @note Always acquire the bus mutex with `lock()` before calling `send()` / `receive()` / `stop()`
 *       and release it with `unlock()` afterward when sharing an I2C bus across threads.
 * @author Yoon-Ki Hong
 */
class I2c : public Drv
{
public:
	/**
	 * @enum speed_t
	 * @brief Standard I2C bus clock speed modes.
	 */
    typedef enum
	{
		SPEED_STANDARD = 0, ///< Standard Mode (up to 100 kHz)
		SPEED_FAST,         ///< Fast Mode (up to 400 kHz)
		SPEED_FAST_PLUS     ///< Fast Mode Plus (up to 1 MHz)
	}speed_t;

	/**
	 * @struct mainConfig_t
	 * @brief Master-mode configuration parameters for I2C peripheral initialization.
	 */
	typedef struct
	{
		speed_t speed;			///< Target I2C bus speed mode.
	}mainConfig_t;

	/**
	 * @brief Initializes the I2C peripheral in master mode with the specified configuration.
	 * @param[in] config Master-mode configuration parameters.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	virtual error_t initialize(mainConfig_t config) = 0;

	/**
	 * @brief Transmits a block of bytes to a target I2C slave device.
	 * @param[in] addr Target I2C slave address (left-aligned 8-bit write address or target convention).
	 * @param[in] src Pointer to the source buffer to transmit.
	 * @param[in] size Number of bytes to transmit.
	 * @param[in] timeout Operation timeout limit in milliseconds (default: 500 ms).
	 * @return `error_t::ERROR_NONE` on success, or an error code (e.g., timeout or NACK).
	 * @pre Acquire bus ownership via `lock()` before calling in multi-threaded applications.
	 */
	virtual error_t send(uint8_t addr, void *src, uint32_t size, uint32_t timeout = 500) = 0;

	/**
	 * @brief Receives a block of bytes from a target I2C slave device.
	 * @param[in] addr Target I2C slave address.
	 * @param[out] des Pointer to the destination buffer for received bytes.
	 * @param[in] size Number of bytes to receive.
	 * @param[in] timeout Operation timeout limit in milliseconds (default: 500 ms).
	 * @return `error_t::ERROR_NONE` on success, or an error code (e.g., timeout or NACK).
	 * @pre Acquire bus ownership via `lock()` before calling in multi-threaded applications.
	 */
	virtual error_t receive(uint8_t addr, void *des, uint32_t size, uint32_t timeout = 500) = 0;

	/**
	 * @brief Generates an I2C STOP condition on the bus to terminate the current transaction.
	 */
	virtual void stop(void) = 0;

	// The following are internal functions and do not need to be called by the user application.

	/**
	 * @brief Constructs an I2c base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	I2c(const Drv::setup_t drvSetup);
};

#endif

