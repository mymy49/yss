/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Nvic.h
 * @brief Interrupt controller (NVIC / GIC) wrapper driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_NVIC__H_
#define YSS_DRV_NVIC__H_

#include <drv/peripherals.h>	///< Target-specific peripheral register definitions (`IRQn_Type`, etc.)
#include "Drv.h"				///< Base driver class providing clock/interrupt management infrastructure

/**
 * @class Nvic
 * @brief Thin driver wrapper around the core interrupt controller (ARM Cortex-M NVIC / Cortex-A GIC).
 *
 * Inherits from `Drv` and exposes a uniform interface to enable or disable individual
 * hardware IRQ lines by `IRQn_Type` without directly manipulating CMSIS NVIC or GIC
 * registers. Normally instantiated as a single global system instance (`nvic`) used
 * internally by peripheral drivers via their `Drv::enableInterrupt()` callbacks.
 *
 * ### Direct IRQ Control Example
 * @code
 * // Enable IRQ line 35 at the interrupt controller
 * nvic.enableInterrupt((IRQn_Type)35, true);
 *
 * // Disable IRQ line 35
 * nvic.enableInterrupt((IRQn_Type)35, false);
 * @endcode
 *
 * @note End users typically call `enableInterrupt()` on the specific peripheral driver
 *       rather than invoking `nvic.enableInterrupt()` directly.
 * @author Yoon-Ki Hong
 */
class Nvic : public Drv
{
  public:
	/**
	 * @brief Constructs the Nvic driver wrapper without modifying hardware registers.
	 */
	Nvic(void);

	/**
	 * @brief Enables or disables a specific hardware IRQ line in the interrupt controller.
	 * @param[in] position Target IRQ number (`IRQn_Type` defined by the device header).
	 * @param[in] en True to enable the interrupt line, false to disable it (default: true).
	 */
	void enableInterrupt(IRQn_Type position, bool en = true);
};

#endif

