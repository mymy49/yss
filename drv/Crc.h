/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_CRC__H_
#define YSS_DRV_CRC__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file Crc.h
 * @brief CRC (Cyclic Redundancy Check) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Crc
 * @brief Abstract base driver class for hardware CRC (Cyclic Redundancy Check) peripherals.
 *
 * Inherits from `Drv` (including `Mutex` locking) and defines a portable interface for
 * hardware-accelerated CRC checksum computation across configurable polynomials
 * (CCITT, CRC-8, CRC-16, CRC-32), write data widths (8/16/32-bit), initial seeds, and
 * input/output bit-reversal modes.
 *
 * @note Acquire exclusive hardware access with `lock()` / `unlock()` when multiple
 *       threads share the same CRC accelerator instance.
 * @author Yoon-Ki Hong
 */
class Crc : public Drv
{
public :
	/**
	 * @enum mode_t
	 * @brief Supported hardware CRC polynomial modes.
	 */
	typedef enum
	{
		CRC_MODE_CCITT, ///< CCITT 16-bit mode (polynomial 0x1021)
		CRC_MODE_CRC8,  ///< 8-bit CRC mode
		CRC_MODE_CRC16, ///< 16-bit CRC mode
		CRC_MODE_CRC32  ///< 32-bit CRC mode (standard Ethernet polynomial 0x04C11DB7)
	}mode_t;

	/**
	 * @enum datalen_t
	 * @brief Input data write width per CRC core write transaction.
	 */
	typedef enum
	{
		CRC_DAT_LEN_8BIT = 0, ///< 8-bit data write width
		CRC_DAT_LEN_16BIT,    ///< 16-bit data write width
		CRC_DAT_LEN_32BIT     ///< 32-bit data write width
	}datalen_t;

	/**
	 * @struct config_t
	 * @brief Configuration structure for the CRC peripheral.
	 */
	struct config_t
	{
		mode_t mode;                    ///< CRC calculation mode / polynomial selection.
		datalen_t datalen;              ///< Data write width for feeding bytes/words into the CRC core.
		uint32_t seed;                  ///< Initial seed value loaded when resetting the checksum.
		bool writeBitOrderReverse;      ///< True to reverse bit order of incoming data written to the core.
		bool checksumBitOrderReverse;   ///< True to reverse bit order of the final calculated checksum.
	};

	/**
	 * @brief Configures the polynomial mode, data width, seed, and bit-reversal options.
	 * @param[in] config Configuration parameters for the CRC peripheral.
	 * @return `error_t::ERROR_NONE` on success, or an error code if unsupported.
	 */
	virtual error_t configure(config_t config) = 0;

	/**
	 * @brief Calculates the CRC checksum over a contiguous memory buffer.
	 * @param[in] src Pointer to the input data buffer.
	 * @param[in] size Number of bytes to process.
	 * @return Calculated CRC checksum value.
	 * @pre `configure()` must have been called prior to computing checksums.
	 */
	virtual uint32_t calculate(void *src, uint32_t size) = 0;

	/**
	 * @brief Resets the hardware CRC accumulator back to the configured seed value.
	 */
	virtual void resetChecksum(void) = 0;

	/**
	 * @brief Constructs a Crc base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	Crc(const Drv::setup_t drvSetup);

protected :
};

#endif

