/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/CanFd.h>

/**
 * @file drv_Canfd.cpp
 * @details Implementation of the generic `CanFd` base driver constructor and the
 *          ISO 11898-1 CAN FD DLC-to-byte-length lookup table.
 */

/**
 * @details Maps 4-bit CAN FD DLC values (`0..15`) to their corresponding payload byte lengths
 *          (`0..8, 12, 16, 20, 24, 32, 48, 64`).
 * @see dlc_t
 */
const uint8_t CanFd::mDlcTable[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64};

/**
 * @details Forwards `drvSetup` directly to the `Can` base class constructor.
 * @see Can::Can(const Drv::setup_t)
 */
CanFd::CanFd(const Drv::setup_t drvSetup) : Can(drvSetup)
{
}


