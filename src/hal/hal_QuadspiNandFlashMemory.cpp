/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <hal/QuadspiNandFlashMemory.h>

/**
 * @file hal_QuadspiNandFlashMemory.cpp
 * @brief Implementation of the QuadspiNandFlashMemory HAL base class.
 */

/**
 * @details Initializes the bound QSPI peripheral pointer (`mDev`) to `nullptr`.
 * @see QuadspiNandFlashMemory::initialize()
 * @see QuadspiNandFlashMemory::~QuadspiNandFlashMemory()
 * @todo None.
 * @bug None.
 */
QuadspiNandFlashMemory::QuadspiNandFlashMemory()
{
	// No QSPI peripheral is bound until initialize() is called
	mDev = nullptr;
}

/**
 * @details Destroys the `QuadspiNandFlashMemory` instance. Resource cleanup for internal NAND buffers
 *          is handled automatically by the base class destructor `~NandFlashMemory()`.
 * @see QuadspiNandFlashMemory::QuadspiNandFlashMemory()
 * @see NandFlashMemory::~NandFlashMemory()
 * @todo None.
 * @bug None.
 */
QuadspiNandFlashMemory::~QuadspiNandFlashMemory()
{

}

/**
 * @details Stores the address of the provided `Quadspi` peripheral (`config.dev`) into `mDev` and
 *          copies the chip-select GPIO descriptor (`config.cs`) into `mCsPin`, then invokes
 *          `NandFlashMemory::initializeNandFlashMemory()` to reset the chip, verify its JEDEC ID,
 *          allocate buffers, and build the bad-block table.
 * @see NandFlashMemory::initializeNandFlashMemory()
 * @todo None.
 * @bug None.
 */
error_t QuadspiNandFlashMemory::initialize(config_t &config)
{
	// Bind the QSPI peripheral driver and chip-select GPIO pin
	mDev = &config.dev;
	mCsPin = config.cs;

	// Run the common NAND flash initialization and bad-block scan sequence
	return initializeNandFlashMemory();
}




