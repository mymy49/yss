/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Exti.h
 * @brief External Interrupt (EXTI) driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_EXTI__H_
#define YSS_DRV_EXTI__H_

#include <drv/mcu.h>

#if defined(GD32F1) || defined(GD32F4) || defined(STM32F4) || defined(STM32F7) || defined(STM32F0) || defined(STM32F1)

#define EXTI_COUNT		16

#elif defined(NRF52840_XXAA)

#define EXTI_COUNT		8

#else

#define YSS_DRV_EXTI_UNSUPPORTED
#define EXTI_COUNT		0

#endif

#include "Drv.h"
#include "Gpio.h"
#include <yss/error.h>
#include <yss/scheduler.h>

/**
 * @class Exti
 * @brief External Interrupt (EXTI) controller driver class.
 *
 * Inherits from `Drv` and maps GPIO input pins to hardware EXTI lines, configuring
 * rising/falling edge triggers, dynamic line enable/disable control, and dispatching
 * either direct ISR callback functions or yss OS scheduler triggers (`triggerId_t`).
 *
 * ### Usage Example
 * @code
 * void onExtiPin5Interrupt(void)
 * {
 *     // Handle falling edge interrupt on PA5 (ISR context)
 * }
 *
 * gpioA.setAsInput(5);
 * exti.add(gpioA, 5, Exti::FALLING, onExtiPin5Interrupt);
 * exti.enable(5, true);
 * @endcode
 *
 * @warning Standard callback functions registered with `add(..., void (*func)(void))`
 *          execute in ISR context and must not call blocking or context-switching APIs.
 *          Use the `triggerId_t` overload when thread-level handling is required.
 * @author Yoon-Ki Hong
 */
class Exti : public Drv
{
public:
	/**
	 * @enum mode_t
	 * @brief Edge trigger mode bitmask options for EXTI lines.
	 */
	typedef enum
	{
		RISING = 0x1,  ///< Trigger on rising edge
		FALLING = 0x2  ///< Trigger on falling edge
	}mode_t;

	/**
	 * @brief Symbolic GPIO port indices used when mapping pins to EXTI lines.
	 */
	enum
	{
		PORTA = 0, ///< GPIO Port A
		PORTB,     ///< GPIO Port B
		PORTC,     ///< GPIO Port C
		PORTD,     ///< GPIO Port D
		PORTE,     ///< GPIO Port E
		PORTF,     ///< GPIO Port F
		PORTG,     ///< GPIO Port G
		PORTH,     ///< GPIO Port H
		PORTI,     ///< GPIO Port I
		PORTJ,     ///< GPIO Port J
		PORTK,     ///< GPIO Port K
	};

	/**
	 * @brief Constructs a new Exti driver instance.
	 * @param[in] clockFunc Callback to enable or disable the peripheral clock.
	 * @param[in] nvicFunc Callback to enable or disable the NVIC interrupt.
	 */
	Exti(void (*clockFunc)(bool en), void (*nvicFunc)(bool en));

	/**
	 * @brief Maps a GPIO pin to an EXTI line and registers an ISR callback function.
	 * @param[in] gpio Reference to the source GPIO port object.
	 * @param[in] pin GPIO pin number (0–15).
	 * @param[in] mode Trigger edge mode (`RISING`, `FALLING`, or bitwise combination).
	 * @param[in] func Pointer to the ISR callback function invoked on interrupt.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note The EXTI line is not enabled automatically by `add()`; call `enable()` to activate it.
	 */
	error_t add(Gpio &gpio, uint8_t pin, mode_t mode, void (*func)(void));

	/**
	 * @brief Maps a GPIO pin to an EXTI line and binds it to a scheduler trigger ID.
	 * @param[in] gpio Reference to the source GPIO port object.
	 * @param[in] pin GPIO pin number (0–15).
	 * @param[in] mode Trigger edge mode (`RISING`, `FALLING`, or bitwise combination).
	 * @param[in] trigger Scheduler trigger ID to activate when the edge occurs.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note The EXTI line is not enabled automatically by `add()`; call `enable()` to activate it.
	 */
	error_t add(Gpio &gpio, uint8_t pin, mode_t mode, triggerId_t trigger);
	
	/**
	 * @brief Dynamically enables or disables an external interrupt line.
	 * @param[in] pin Pin number corresponding to the EXTI line.
	 * @param[in] enable True to enable the interrupt line, false to mask it (default: true).
	 */
	void enable(uint8_t pin, bool enable = true);

	/**
	 * @brief Interrupt service routine entry handler for a specific EXTI line.
	 * @param[in] num EXTI line number to service.
	 * @warning System function — called from the hardware EXTI interrupt vector only.
	 */
	void isr(int32_t  num);
private:
	void (*mIsr[EXTI_COUNT])(void); ///< Registered ISR callback pointers per EXTI line.

	bool mTriggerFlag[EXTI_COUNT]; ///< Flags indicating whether each EXTI line dispatches a scheduler trigger.

	int32_t  mTriggerNum[EXTI_COUNT]; ///< Registered scheduler trigger IDs per EXTI line.
};

#endif

