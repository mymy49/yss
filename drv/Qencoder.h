/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Qencoder.h
 * @brief Quadrature Encoder (QENCODER) timer driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_QENCODER__H_
#define YSS_DRV_QENCODER__H_

#include <drv/peripherals.h> ///< Target-specific peripheral register definitions

#if defined(STM32F4) || defined(STM32F7)

typedef TIM_TypeDef		YSS_QENCODER_Peri; ///< Hardware peripheral register type for STM32F4/F7

#else

#define YSS_DRV_QENCODER_UNSUPPORTED               ///< Defined when the target MCU does not support this driver
typedef volatile uint32_t	YSS_QENCODER_Peri; ///< Dummy peripheral type for unsupported targets

#endif

#include "Drv.h" ///< Base driver class

/**
 * @class Qencoder
 * @brief Driver class for hardware timer Quadrature Encoder interfaces.
 *
 * Inherits from `Drv` and configures a hardware timer peripheral in x4 quadrature encoder
 * mode (counting both rising and falling edges on Channel A and Channel B) to track rotary
 * incremental encoder shaft position and direction automatically without software polling ISRs.
 *
 * ### Usage Example
 * @code
 * gpioA.setAsAltFunc(0, Gpio::PA0_TIM2_CH1_ETR); // Channel A
 * gpioA.setAsAltFunc(1, Gpio::PA1_TIM2_CH2);      // Channel B
 *
 * qencoder2.enableClock();
 * qencoder2.initialize();
 * qencoder2.start();
 *
 * int16_t delta = qencoder2.getCount();
 * qencoder2.resetCount();
 * @endcode
 *
 * @note Supported on STM32F4 and STM32F7; on other targets `YSS_DRV_QENCODER_UNSUPPORTED` is defined.
 * @note Wrap `getCount()` and `resetCount()` with `lock()`/`unlock()` if atomic read-and-reset
 *       is required across multiple threads.
 * @author Yoon-Ki Hong
 */
class Qencoder : public Drv
{
public:
	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for the Qencoder driver.
	 */
	struct setup_t
	{
		YSS_QENCODER_Peri *peri; ///< Pointer to the hardware timer peripheral register block.
	};

	/**
	 * @brief Constructs a Qencoder driver instance.
	 * @param[in] drvSetup Reference to the base `Drv` hardware setup configuration.
	 * @param[in] setup Reference to the Qencoder peripheral setup configuration.
	 */
	Qencoder(const Drv::setup_t &drvSetup, const setup_t &setup);

	/**
	 * @brief Configures the timer Channel 1 and Channel 2 inputs in x4 quadrature decoder mode.
	 * @pre Call `enableClock()` before `initialize()` and call `start()` afterward.
	 */
	void initialize(void);

	/**
	 * @brief Enables the hardware quadrature encoder counter.
	 */
	void start(void);

	/**
	 * @brief Disables the hardware quadrature encoder counter while preserving the current count.
	 */
	void stop(void);

	/**
	 * @brief Reads the current signed 16-bit encoder position counter.
	 * @return Signed 16-bit counter value (wraps at ±32767).
	 */
	int16_t getCount(void);

	/**
	 * @brief Resets the hardware encoder position counter register to zero.
	 */
	void resetCount(void);

protected:
	YSS_QENCODER_Peri *mPeri; ///< Pointer to the hardware timer peripheral register block.
};

#endif

