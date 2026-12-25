/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Nvic.h>

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC) || defined(YSS__CORE_CA35_H_GENERIC)

/**
 * @file drv_Nvic.cpp
 * @details Implementation of the `Nvic` interrupt controller wrapper for Cortex-M
 *          (NVIC) and Cortex-A35 (GIC) targets.
 */

/**
 * @details Constructs the base `Drv` object with null clock and interrupt callbacks
 *          because the interrupt controller itself does not require peripheral gating.
 * @see Drv::Drv(void (*)(bool), void (*)(bool), void (*)(void))
 */
Nvic::Nvic(void) : Drv(0, 0)
{
}

/**
 * @details Dispatches to the core-specific `__enableInterrupt(position)` or
 *          `__disableInterrupt(position)` macro defined in `mcu.h` (mapping to
 *          `NVIC_EnableIRQ`/`NVIC_DisableIRQ` on Cortex-M or `GIC_EnableIRQ`/`GIC_DisableIRQ`
 *          on Cortex-A35).
 * @see mcu.h
 */
void Nvic::enableInterrupt(IRQn_Type position, bool en)
{
	// Enable or disable the target IRQ line in the core interrupt controller.
	if(en)
		__enableInterrupt(position);
	else
		__disableInterrupt(position);
}

#endif

