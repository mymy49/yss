/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Watchdog.h>
#include <util/Timeout.h>
#include <yss/scheduler.h>

/**
 * @file drv_Watchdog.cpp
 * @details Implementation of the generic `Watchdog` base driver constructor.
 */

/**
 * @details Forwards `drvSetup` directly to the `Drv` base class constructor so derived
 *          watchdog drivers (e.g., `NuvotonWdt`) inherit standard clock, interrupt, and
 *          reset control hooks.
 * @see Drv::Drv(const setup_t &)
 */
Watchdog::Watchdog(const Drv::setup_t drvSetup) : Drv(drvSetup)
{

}
