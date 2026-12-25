/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Memory.h
 * @brief Hardware Abstraction Layer (HAL) interface for byte-addressable non-volatile memory devices.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_SAC_SERIAL_MEMORY__H_
#define YSS_SAC_SERIAL_MEMORY__H_

#include <stdint.h>
#include <yss/error.h>

/**
 * @class Memory
 * @brief Abstract base class for byte-addressable memory devices (e.g., EEPROM, FRAM, NOR Flash).
 * @author Yoon-Ki Hong
 * @note
 * Provides typed `write()` and `read()` convenience wrappers for standard scalar types
 * (8/16/32/64-bit signed/unsigned integers, `float`, `double`). Each wrapper performs
 * bounds checking against `getSize()` before delegating to the pure virtual `writeBytes()`
 * and `readBytes()` primitives implemented by concrete device drivers.
 */
class Memory
{
public:
	/**
	 * @brief Write an 8-bit unsigned integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, uint8_t src);

	/**
	 * @brief Write an 8-bit signed integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, int8_t src);

	/**
	 * @brief Write a 16-bit unsigned integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, uint16_t src);

	/**
	 * @brief Write a 16-bit signed integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, int16_t src);

	/**
	 * @brief Write a 32-bit unsigned integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, uint32_t src);

	/**
	 * @brief Write a 32-bit signed integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, int32_t src);

	/**
	 * @brief Write a 32-bit single-precision floating-point value to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, float src);

	/**
	 * @brief Write a 64-bit double-precision floating-point value to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, double src);

	/**
	 * @brief Write a 64-bit unsigned integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, uint64_t src);

	/**
	 * @brief Write a 64-bit signed integer to the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[in] src Data value to write.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t write(uint32_t addr, int64_t src);

	/**
	 * @brief Read an 8-bit unsigned integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, uint8_t &des);

	/**
	 * @brief Read an 8-bit signed integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, int8_t &des);

	/**
	 * @brief Read a 16-bit unsigned integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, uint16_t &des);

	/**
	 * @brief Read a 16-bit signed integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, int16_t &des);

	/**
	 * @brief Read a 32-bit unsigned integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, uint32_t &des);

	/**
	 * @brief Read a 32-bit signed integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, int32_t &des);

	/**
	 * @brief Read a 32-bit single-precision floating-point value from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, float &des);

	/**
	 * @brief Read a 64-bit double-precision floating-point value from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, double &des);

	/**
	 * @brief Read a 64-bit unsigned integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, uint64_t &des);

	/**
	 * @brief Read a 64-bit signed integer from the specified memory address.
	 * @param[in] addr Target byte address.
	 * @param[out] des Reference receiving the read value.
	 * @return `error_t::ERROR_NONE` on success, `error_t::OUT_OF_RANGE` if out of bounds, or a driver error code.
	 * @author Yoon-Ki Hong
	 */
	error_t read(uint32_t addr, int64_t &des);

	/**
	 * @brief Write a raw sequence of bytes starting at the specified address.
	 * @param[in] addr Starting byte address.
	 * @param[in] src Pointer to the source data buffer.
	 * @param[in] size Number of bytes to write.
	 * @return `error_t::ERROR_NONE` on success, otherwise a driver error code.
	 * @note Pure virtual primitive implemented by concrete hardware memory drivers.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t writeBytes(uint32_t addr, void *src, uint32_t size) = 0;

	/**
	 * @brief Read a raw sequence of bytes starting at the specified address.
	 * @param[in] addr Starting byte address.
	 * @param[out] des Pointer to the destination buffer receiving read data.
	 * @param[in] size Number of bytes to read.
	 * @return `error_t::ERROR_NONE` on success, otherwise a driver error code.
	 * @note Pure virtual primitive implemented by concrete hardware memory drivers.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t readBytes(uint32_t addr, void *des, uint32_t size) = 0;

protected:
	/**
	 * @brief Return the total addressable capacity of the memory device in bytes.
	 * @return Total memory size in bytes.
	 * @note Pure virtual primitive implemented by derived memory drivers.
	 * @author Yoon-Ki Hong
	 */
	virtual uint32_t getSize(void) = 0;

};

#endif