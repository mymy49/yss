/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Hbi.h
 * @brief HyperBus Interface (HBI) base driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_HBI__H_
#define YSS_DRV_HBI__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @class Hbi
 * @brief Abstract base driver class for HyperBus Interface (HBI) external memory controllers.
 *
 * Defines the portable configuration and initialization interface for MCU HyperBus / Host Bus
 * Interface peripherals connected to external HyperRAM or HyperFlash memory devices.
 * Derived target-specific classes translate timing parameters in `config_t` (chip-select
 * setup/hold/high times, access latency, burst group size, and maximum clock frequency)
 * into hardware controller registers based on the supplied AHB clock frequency.
 *
 * @author Yoon-Ki Hong
 */
class Hbi
{
public:
	/**
	 * @enum bustGroupSize_t
	 * @brief Burst transfer group size options for HBI transactions.
	 */
	typedef enum
	{
		BURST_GROUP_SIZE_16BYTES = 0, ///< 16-byte burst transfer group
		BURST_GROUP_SIZE_32BYTES,     ///< 32-byte burst transfer group
		BURST_GROUP_SIZE_64BYTES,     ///< 64-byte burst transfer group
		BURST_GROUP_SIZE_128BYTES     ///< 128-byte burst transfer group
	}bustGroupSize_t;

	/**
	 * @struct config_t
	 * @brief Timing and capacity configuration parameters for HBI initialization.
	 */
    typedef struct
	{
		float tCSS_min_ns;       ///< Minimum chip-select setup time in nanoseconds.
		float tACC_min_ns;       ///< Minimum initial access latency time in nanoseconds.
		float tCSH_min_ns;       ///< Minimum chip-select hold time in nanoseconds.
		float tCSHI_min_ns;      ///< Minimum chip-select high (deselect) time in nanoseconds.
		float tCSM_max_us;       ///< Maximum chip-select active pulse width in microseconds.
		bustGroupSize_t bgs;     ///< Burst group size selection.
		uint32_t capcacity;      ///< Total capacity of the attached external memory in bytes.
		uint32_t maxFrequency;   ///< Maximum supported HBI clock frequency in Hz.
	}config_t;

	/**
	 * @brief Initializes the HBI peripheral with the specified external memory configuration.
	 * @param[in] config Timing, burst, capacity, and frequency settings for the attached device.
	 * @param[in] ahbclkFreq Current AHB bus clock frequency in Hz used to compute timing cycles.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	virtual error_t initialize(config_t config, uint32_t ahbclkFreq) = 0;

	/**
	 * @brief Gets the configured total memory capacity of the attached HBI device.
	 * @return Configured memory capacity in bytes.
	 * @pre `initialize()` must have been called to populate `mCapacity`.
	 */
	uint32_t getCapacity(void);

	// The following are internal functions/variables and do not need to be called by the user application.
protected:
	uint32_t mCapacity; ///< Cached total capacity of the attached external memory in bytes.

};

#endif

