/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Sdram.h
 * @brief SDRAM (Synchronous Dynamic Random-Access Memory) controller driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_SDRAM__H_
#define YSS_DRV_SDRAM__H_

#include <drv/peripherals.h> ///< Target-specific peripheral register definitions

#if defined(STM32F446xx) || defined(STM32F429xx) || defined(STM32F767xx) || defined(STM32F746xx)

typedef FMC_Bank5_6_TypeDef	YSS_SDRAM_Peri; ///< FMC Bank 5/6 peripheral type for SDRAM on STM32F4/F7

#else

#define YSS_DRV_SDRAM_UNSUPPORTED ///< Defined when the target MCU does not support the SDRAM controller

#endif

#ifndef YSS_DRV_SDRAM_UNSUPPORTED

#include "Drv.h"    ///< Base driver class (clock, NVIC, reset management)
#include <stdint.h> ///< Standard fixed-width integer types

/**
 * @class Sdram
 * @brief Driver class for the STM32 FMC external SDRAM memory controller (Bank 5/6).
 *
 * Inherits from `Drv` and configures the Flexible Memory Controller (FMC) Bank 5/6
 * geometry, timing registers, SDRAM initialization command sequence (precharge all,
 * auto-refresh, load mode register), and auto-refresh counter. After `initialize()`
 * succeeds, external SDRAM is transparently memory-mapped for direct CPU and DMA access.
 *
 * ### Initialization Example
 * @code
 * Sdram::specification_t spec = {
 *     8, 12, 16, 4, 3, 100000000,
 *     2, 70, 42, 63, 2, 18, 18, 0, 0,
 *     64, 4096, false, false, 0x0231
 * };
 *
 * sdram.enableClock();
 * sdram.initialize(1, spec, SystemCoreClock);
 * @endcode
 *
 * @warning Incorrect timing or geometry parameters may cause silent data corruption or
 *          bus faults. Supported on STM32F446/F429/F767/F746; on other targets
 *          `YSS_DRV_SDRAM_UNSUPPORTED` is defined.
 * @author Yoon-Ki Hong
 */
class Sdram : public Drv
{
  public:
	/**
	 * @struct specification_t
	 * @brief SDRAM chip timing and memory array geometry specification.
	 * @note Express timing parameters in nanoseconds unless noted as cycles or milliseconds.
	 */
	struct specification_t
	{
		uint8_t  columnAddress;   ///< Number of column address bits (e.g., 8, 9, 10, or 11).
		uint8_t  rowAddress;      ///< Number of row address bits (e.g., 11, 12, or 13).
		uint8_t  dbusWidth;       ///< Data bus width in bits (8, 16, or 32).
		uint8_t  internalBank;    ///< Number of internal SDRAM banks (2 or 4).
		uint8_t  casLatency;      ///< CAS (Column Address Strobe) latency in clock cycles (1, 2, or 3).
		uint32_t maxFrequency;    ///< Maximum operating clock frequency of the SDRAM chip in Hz.
		uint32_t tMrd;            ///< Load Mode Register to Active delay in clock cycles.
		uint32_t tXsr;            ///< Exit Self-Refresh to Active command delay in nanoseconds.
		uint32_t tRas;            ///< Active to Precharge minimum time in nanoseconds.
		uint32_t tRc;             ///< Row Cycle time (Active-to-Active or Refresh-to-Active) in nanoseconds.
		uint32_t tWr;             ///< Write Recovery time in clock cycles.
		uint32_t tRp;             ///< Precharge to Active command delay in nanoseconds.
		uint32_t tRcd;            ///< Active to Read/Write command delay in nanoseconds.
		uint32_t tOh;             ///< Output hold time in nanoseconds.
		uint32_t tAc;             ///< Data access time from clock edge in nanoseconds.
		uint32_t tRefresh;        ///< SDRAM full-array refresh period in milliseconds.
		uint16_t numOfRow;        ///< Total number of rows in the SDRAM array (used for refresh rate).
		bool     writeProtection; ///< True to enable hardware write protection on the SDRAM bank.
		bool     burstRead;       ///< True to enable FMC burst read mode.
		uint16_t mode;            ///< Device-specific SDRAM Mode Register value loaded at startup.
	};

	/**
	 * @brief Constructs an Sdram driver instance.
	 * @param[in] drvConfig Base `Drv` hardware setup configuration.
	 */
	Sdram(const Drv::setup_t drvConfig);

	/**
	 * @brief Initializes the FMC SDRAM controller and executes the SDRAM power-up sequence.
	 * @param[in] bank Target FMC SDRAM bank number (1 or 2).
	 * @param[in] spec Reference to the SDRAM timing and geometry specification.
	 * @param[in] freq Actual FMC clock frequency in Hz used to compute register cycles.
	 * @return True on successful initialization, false on failure.
	 * @pre Call `enableClock()` and configure SDRAM GPIO pins before calling `initialize()`.
	 */
	bool initialize(uint8_t bank, const specification_t &spec, uint32_t freq);

  private:
	specification_t *mSpec; ///< Pointer to the last applied SDRAM specification.
	YSS_SDRAM_Peri  *mDev;  ///< Pointer to the FMC Bank 5/6 peripheral register block.
	uint32_t (*mGetClockFrequencyFunc)(void); ///< Callback to retrieve the current FMC clock frequency.
};

#endif

#endif

