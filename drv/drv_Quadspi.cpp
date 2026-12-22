/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Quadspi.h>

#pragma GCC optimize("O1")

/**
 * @file drv_Quadspi.cpp
 * @details Implementation of the generic `Quadspi` base driver constructor.
 */

/**
 * @details Passes `drvSetup` to the base `Drv` constructor and initializes cached specification/format
 *          pointers (`mLastSpec`, `mLastForm`) to `nullptr` and transfer direction flags (`mRxFlag`,
 *          `mTxFlag`) to `false`.
 * @see Quadspi::setSpecification()
 * @see Quadspi::transfer()
 * @todo None.
 * @bug `mCapacity` is not initialized in this constructor and remains indeterminate until set by
 *      a derived class's `setSpecification()` implementation.
 */
Quadspi::Quadspi(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
	// Initialize cache pointers for device specification and transaction data format.
	mLastSpec = nullptr;
	mLastForm = nullptr;

	// Clear active RX/TX direction flags until a data format is applied.
	mRxFlag = false;
	mTxFlag = false;
}


