/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Clock.h
 * @brief Clock controller driver selector header file.
 *
 * Includes the target-specific clock controller driver class definition based on the
 * active MCU macro. The Clock driver configures the MCU clock tree (oscillator sources,
 * PLL multipliers/dividers, bus prescalers, peripheral clock gates) and reports active
 * system and bus frequencies.
 *
 * ### Supported Targets
 * - Nuvoton M480 / M4xx / M25x / MA35H0 series → `drv/NuvotonClock.h`
 *
 * ### Typical Usage
 * @code
 * // Example: Nuvoton M480 - enable PLL and switch system clock to 192 MHz
 * clock.enablePll(192000000);
 * clock.setSysClock(NuvotonClock::CLK_SRC_PLL);
 * @endcode
 *
 * @note Initialize the clock tree once during system startup before enabling peripheral drivers.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_CLOCK__H_
#define YSS_DRV_CLOCK__H_

#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY) || defined(__M25x_FAMILY) || defined(__MA35H0_FAMILY)
#include <drv/NuvotonClock.h>
#endif

#endif

