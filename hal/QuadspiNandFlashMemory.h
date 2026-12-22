/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_HAL_QUADSPI_NAND_FLASH__H_
#define YSS_HAL_QUADSPI_NAND_FLASH__H_

#include "NandFlashMemory.h"
#include <drv/Quadspi.h>
#include <drv/Gpio.h>

/**
 * @file QuadspiNandFlashMemory.h
 * @brief HAL base class for Quad-SPI (QSPI) connected NAND flash memory devices.
 * @author Yoon-Ki Hong
 */

/**
 * @class QuadspiNandFlashMemory
 * @brief HAL intermediate base class binding a `Quadspi` peripheral and GPIO chip-select pin to `NandFlashMemory`.
 * @author Yoon-Ki Hong
 * @note
 * Inherits from `NandFlashMemory` (defined in `<hal/NandFlashMemory.h>`) and adds QSPI bus
 * association (`mDev`) and software-controlled chip-select pin (`mCsPin`) management.
 * Chip-family drivers such as `W25N` inherit from `QuadspiNandFlashMemory` to implement QSPI command
 * sequences using `mDev` and `mCsPin`, while applications configure and initialize the device via
 * `QuadspiNandFlashMemory::initialize()`.
 *
 * @code
 * // Example from bootloader/App/src/bsp.cpp using W25N04KWZEIR (derived from QuadspiNandFlashMemory)
 * W25N04KWZEIR nand;
 *
 * // Configure chip-select GPIO pin as output
 * gpioD.setAsOutput(0);
 *
 * // Bind QSPI0 peripheral and PD0 chip-select pin
 * W25N04KWZEIR::config_t nandConfig = {
 *     qspi0,
 *     {&gpioD, 0}
 * };
 *
 * error_t result = nand.initialize(nandConfig);
 * @endcode
 */
class QuadspiNandFlashMemory : public NandFlashMemory
{
public:
	/**
	 * @struct config_t
	 * @brief Initialization configuration structure for a QSPI-connected NAND flash device.
	 * @author Yoon-Ki Hong
	 */
	struct config_t
	{
		Quadspi &dev;   ///< Reference to the initialized `Quadspi` peripheral driver instance.
		pin_t cs;       ///< GPIO port and pin descriptor used as the active-low chip-select (CS) signal.
	};

	/**
	 * @brief Constructs a QuadspiNandFlashMemory object with a null QSPI device pointer.
	 *
	 * @param None.
	 * @return None (Constructor).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Must be initialized via `initialize()` before any QSPI flash transactions are attempted.
	 * @note Initializes `mDev` to `nullptr`.
	 * @pre None.
	 * @post `mDev` is set to `nullptr`.
	 * @deprecated None.
	 */
	QuadspiNandFlashMemory();

	/**
	 * @brief Destroys the QuadspiNandFlashMemory object.
	 *
	 * @param None.
	 * @return None (Destructor).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning None.
	 * @note Does not deinitialize the external `Quadspi` peripheral referenced by `mDev`.
	 * @pre No QSPI flash operations are in progress on this instance.
	 * @post Base class `~NandFlashMemory()` cleans up allocated buffers.
	 * @deprecated None.
	 */
	~QuadspiNandFlashMemory();

	/**
	 * @brief Binds the QSPI peripheral and chip-select pin, then initializes the underlying NAND flash memory.
	 *
	 * @param[in] config Configuration structure containing the `Quadspi` driver reference and CS `pin_t`.
	 * @return error_t Returns `ERROR_NONE` on success, or an error code returned by `initializeNandFlashMemory()`.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning The `Quadspi` instance referenced by `config.dev` must outlive this `QuadspiNandFlashMemory` object.
	 * @note Delegates device reset, JEDEC ID verification, buffer allocation, and bad-block scanning to `NandFlashMemory::initializeNandFlashMemory()`.
	 * @pre `config.dev` must be initialized (`enableClock()`, `initialize()`, `enableInterrupt()`) and `config.cs` must be configured as a GPIO output.
	 * @post `mDev` and `mCsPin` are stored and the NAND flash device is initialized and ready for page reads.
	 * @deprecated None.
	 */
	error_t initialize(config_t &config);

protected :
	Quadspi *mDev;  ///< Pointer to the bound `Quadspi` peripheral driver instance.
	pin_t mCsPin;   ///< GPIO port and pin descriptor for software-controlled chip select (CS).

private :
};

#endif
