/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/I2c.h>
#include <util/Timeout.h>
#include <yss/scheduler.h>

#pragma GCC optimize("O1")

/**
 * @file drv_I2c.cpp
 * @details Implementation of the generic `I2c` base driver constructor.
 */

/**
 * @details Forwards `drvSetup` directly to the `Drv` base class constructor.
 * @see Drv::Drv(const setup_t &)
 */
I2c::I2c(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
}


