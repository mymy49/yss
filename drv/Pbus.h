/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Pbus.h
 * @brief Parallel Bus (PBUS / FMC) driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_PBUS__H_
#define YSS_DRV_PBUS__H_

#include <drv/peripherals.h> ///< Target-specific peripheral register definitions

#if defined(STM32F7)

#else

#define YSS_DRV_PBUS_UNSUPPORTED ///< Defined when the target MCU does not support the parallel bus controller

#endif

#include "Drv.h" ///< Base driver class (clock, NVIC, reset management)
#include "Dma.h" ///< DMA driver class (included for potential DMA-backed transfers)
#include <yss/error.h> ///< yss error code definitions

/**
 * @class Pbus
 * @brief Driver class for the synchronous Parallel Bus (PBUS / STM32F7 FMC) interface.
 *
 * Inherits from `Drv` and configures the STM32F7 Flexible Memory Controller (FMC)
 * synchronous NOR/PSRAM bank for memory-mapped access to external parallel devices.
 * Once `initialize()` and `setSpecification()` succeed, the external device address
 * space is accessible directly through standard memory pointers.
 *
 * ### Initialization Example
 * @code
 * Pbus::specification_t spec = {
 *     2, // dataLatency   : 2 × HCLK additional data latency
 *     2, // clockDiv      : FMC clock = HCLK / 2
 *     0, // busTurnaround : 0 × HCLK bus turnaround cycles
 *     4, // data          : 4 × HCLK data phase duration
 *     1, // addrHold      : 1 × HCLK address hold time
 *     0  // addrSetup     : 0 × HCLK address setup time
 * };
 *
 * pbus.enableClock();
 * pbus.initialize();
 * pbus.setSpecification(spec);
 * @endcode
 *
 * @note Supported on STM32F7 targets; on other targets `YSS_DRV_PBUS_UNSUPPORTED` is defined.
 * @author Yoon-Ki Hong
 */
class Pbus : public Drv
{
public:
	/**
	 * @struct specification_t
	 * @brief Bus timing specification parameters in HCLK cycles for the FMC interface.
	 * @note Actual nanosecond timing depends on the active HCLK frequency; derive values from
	 *       the connected external device datasheet and the STM32F7 FMC reference manual.
	 */
	typedef struct
	{
		uint8_t dataLatency;    ///< Additional data latency in HCLK cycles added to read access time.
		uint8_t clockDiv;       ///< FMC clock divider (`FMC_CLK = HCLK / clockDiv`).
		uint8_t busTurnaround;  ///< Bus turnaround delay in HCLK cycles between consecutive read/write accesses.
		uint8_t data;           ///< Data phase duration in HCLK cycles.
		uint8_t addrHold;       ///< Address hold duration in HCLK cycles after strobe assertion.
		uint8_t addrSetup;      ///< Address setup duration in HCLK cycles prior to strobe assertion.
	}specification_t;

	/**
	 * @brief Initializes the PBUS (FMC) bank with default configuration.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @pre Call `enableClock()` before `initialize()`.
	 */
	error_t initialize(void);

	/**
	 * @brief Applies the parallel bus timing specification to the FMC timing registers.
	 * @param[in] spec Reference to the bus timing and latency specification structure.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @warning Do not call while external bus transfers are actively in progress.
	 * @pre Call `initialize()` before `setSpecification()`.
	 */
	error_t setSpecification(const specification_t &spec);

	// The following are internal functions and do not need to be called by the user application.
	/**
	 * @brief Constructs a Pbus driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	Pbus(const Drv::setup_t drvSetup);

private:
};

#endif

