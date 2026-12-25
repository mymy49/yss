/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/mcu.h>
#include <yss/debug.h>
#include <stdint.h>
#include <drv/peripherals.h>
#include <drv/Spi.h>
#include <yss/scheduler.h>
#include <yss/reg.h>

/**
 * @file drv_Spi.cpp
 * @details Implementation of the generic `Spi` base driver constructor.
 */

#if !defined(YSS_DRV_SPI_UNSUPPORTED)

/**
 * @details Forwards `drvSetup` to the `Drv` base class and initializes `mLastSpec` to
 *          `nullptr` so the first `setSpecification()` call always programs hardware registers.
 * @see Spi::setSpecification()
 * @bug `mMode` is not initialized by this constructor and remains indeterminate until set
 *      by a derived class's `initialize()` implementation.
 */
Spi::Spi(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
	// Initialize cache pointer for the last applied hardware specification.
	mLastSpec = nullptr;
}

#endif


