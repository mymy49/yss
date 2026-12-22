/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Timer.h>

#pragma GCC optimize("O1")

/**
 * @file drv_Timer.cpp
 * @details Implementation of common `Timer` base driver methods: construction,
 *          update ISR callback registration, and ISR dispatch.
 */

/**
 * @details Forwards `drvSetup` to the `Drv` base class and initializes `mIsrUpdate`
 *          to `nullptr` so unhandled update interrupts are ignored safely.
 * @see Timer::setIsrForUpdate()
 */
Timer::Timer(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
	// Initialize update interrupt handler callback to null.
	mIsrUpdate = nullptr;
}

/**
 * @details Stores the user-supplied callback pointer `isr` into `mIsrUpdate`.
 * @see Timer::isrUpdate()
 */
void Timer::setIsrForUpdate(void (*isr)(void))
{
	// Register user-defined callback for timer update interrupts.
	mIsrUpdate = isr;
}

/**
 * @details Invokes `mIsrUpdate()` if a non-null callback has been registered.
 * @see Timer::setIsrForUpdate()
 */
void Timer::isrUpdate(void)
{
	// Trigger the registered update callback if present.
	if (mIsrUpdate)
		mIsrUpdate();
}


