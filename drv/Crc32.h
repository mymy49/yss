/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_CRC32__H_
#define YSS_DRV_CRC32__H_

#include <drv/peripherals.h>

#if defined(GD32F1) || defined(STM32F4) || defined(STM32F7) || defined(STM32F1)
typedef CRC_TypeDef		YSS_CRC32_Dev;
#else
typedef void YSS_CRC32_Dev;
#define YSS_DRV_CRC32_UNSUPPORTED
#endif

#include "Drv.h"

/**
 * @file Crc32.h
 * @brief CRC-32 peripheral driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Crc32
 * @brief Driver class for fixed-polynomial hardware CRC-32 calculation peripherals.
 *
 * Inherits from `Drv` and wraps MCU hardware CRC-32 units (such as STM32/GD32 CRC
 * peripherals). Supports feeding data streams in either 32-bit Little-Endian or
 * Big-Endian word order and accumulating the resulting 32-bit CRC checksum across
 * one or more buffers.
 *
 * ### Usage Flow
 * 1. Supply clock to the CRC-32 peripheral using `enableClock()`.
 * 2. Call `resetCrc32Value()` to reset the accumulator to its hardware initial value.
 * 3. Feed input buffers using `calculateInLittleEndian()` or `calculateInBigEndian()`.
 * 4. Read the final accumulated checksum using `getCrc32Value()`.
 *
 * @author Yoon-Ki Hong
 */
class Crc32 : public Drv
{
public:
	/**
	 * @brief Resets the hardware CRC-32 accumulator to its initial state.
	 */
	void resetCrc32Value(void);
	
	/**
	 * @brief Feeds a data stream into the CRC-32 unit in 32-bit Little-Endian word order.
	 * @param[in] src Pointer to the input data buffer.
	 * @param[in] size Length of the input buffer in bytes.
	 */
	void calculateInLittleEndian(void *src, uint32_t size);

	/**
	 * @brief Feeds a data stream into the CRC-32 unit in 32-bit Big-Endian word order.
	 * @param[in] src Pointer to the input data buffer.
	 * @param[in] size Length of the input buffer in bytes.
	 */
	void calculateInBigEndian(void *src, uint32_t size);
	
	/**
	 * @brief Retrieves the current accumulated CRC-32 checksum value.
	 * @return Current 32-bit CRC result from the hardware data register.
	 */
	uint32_t getCrc32Value(void);
	
	/**
	 * @brief Constructs a Crc32 driver instance.
	 * @param[in] peri Pointer to the hardware CRC peripheral register block.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	Crc32(YSS_CRC32_Dev *peri, const Drv::setup_t drvSetup);

private:
	YSS_CRC32_Dev *mPeri; ///< Pointer to the hardware CRC peripheral register block.
};

#endif