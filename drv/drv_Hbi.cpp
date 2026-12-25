/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Hbi.h>

#pragma GCC optimize("O1")

/**
 * @file drv_Hbi.cpp
 * @details Implementation of common `Hbi` (HyperBus Interface) base driver methods.
 */

/**
 * @details Returns the cached external memory capacity `mCapacity` previously stored by
 *          the target-specific `initialize()` implementation.
 * @see Hbi::initialize()
 * @bug `Hbi` has no constructor initializing `mCapacity`; calling `getCapacity()` prior
 *      to `initialize()` returns an indeterminate value for non-static instances.
 */
uint32_t Hbi::getCapacity(void)
{
	// Return the configured HBI storage capacity in bytes.
	return mCapacity;
}


