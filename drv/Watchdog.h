/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_WATCHDOG__H_
#define YSS_DRV_WATCHDOG__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file Watchdog.h
 * @brief Watchdog Timer (WDT) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Watchdog
 * @brief Abstract base driver class for hardware Watchdog Timer (WDT) peripherals.
 *
 * Inherits from `Drv` and defines the portable interface for reloading (feeding) a
 * hardware watchdog counter and checking whether the watchdog is currently active.
 * Target-specific derived classes (e.g., `NuvotonWdt`) provide `initialize()` with
 * MCU-specific timeout intervals and hardware kick sequences.
 *
 * ### Usage Example
 * @code
 * wdt.enableClock();
 * wdt.initialize(NuvotonWdt::INTERVAL_1p638_Sec); // 1.638 s timeout
 *
 * while (true)
 * {
 *     wdt.update(); // Reload watchdog counter before timeout expires
 *     // ... application work ...
 * }
 * @endcode
 *
 * @warning Failure to invoke `update()` within the configured timeout interval forces a
 *          hardware system reset.
 * @author Yoon-Ki Hong
 */
class Watchdog : public Drv
{
public:
	/**
	 * @brief Reloads (feeds) the hardware watchdog counter to prevent a system reset.
	 * @pre Must be called periodically at an interval shorter than the configured timeout.
	 */
	virtual void update() = 0;

	/**
	 * @brief Checks whether the hardware watchdog timer is currently enabled and running.
	 * @return True if the watchdog is active, false otherwise.
	 */
	virtual bool isWorking() = 0;

	/**
	 * @brief Constructs a Watchdog base driver instance.
	 * @param[in] drvConfig Base `Drv` hardware setup configuration.
	 */
	Watchdog(const Drv::setup_t drvConfig);

private:
};

#endif
