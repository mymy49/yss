/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Crc.h>

/**
 * @file drv_Crc.cpp
 * @details Implementation of the generic `Crc` base driver constructor.
 */

/**
 * @details Forwards the base peripheral setup configuration `drvSetup` directly to `Drv`.
 * @see Drv::Drv(const setup_t &)
 */
Crc::Crc(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
}


