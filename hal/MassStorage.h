/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file MassStorage.h
 * @brief Hardware Abstraction Layer (HAL) interface for block-based mass storage devices.
 * @author Yoon-Ki Hong
 */

#ifndef	YSS_HAL_MASS_STORAGE__H_
#define	YSS_HAL_MASS_STORAGE__H_

#include <yss/scheduler.h>
#include <yss/error.h>
#include <yss/Mutex.h>

/**
 * @class MassStorage
 * @brief Abstract base class for block-oriented mass storage devices (SD cards, USB MSC, eMMC).
 * @author Yoon-Ki Hong
 * @note
 * Inherits from `Mutex` (from core `yss`) so callers such as `FileSystem` can serialize
 * multi-step sector transactions using `lock()` and `unlock()`. Derived drivers implement
 * geometry queries, single-block read/write, and media connection status checks.
 */
class MassStorage : public Mutex
{
public :
	/**
	 * @brief Return the size of a single storage block (sector) in bytes.
	 * @return Block size in bytes (typically 512 bytes for SD/MMC media).
	 * @author Yoon-Ki Hong
	 */
	virtual uint32_t getBlockSize(void) = 0;

	/**
	 * @brief Return the total number of addressable blocks on the storage medium.
	 * @return Total block count.
	 * @author Yoon-Ki Hong
	 */
	virtual uint32_t getNumOfBlock(void) = 0;

	/**
	 * @brief Write one block of data to the specified Logical Block Address (LBA).
	 * @param[in] block Target zero-based block index.
	 * @param[in] src Pointer to the source buffer (at least `getBlockSize()` bytes).
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @pre Callers should acquire the inherited `Mutex` via `lock()` before calling.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t write(uint32_t block, void *src) = 0;

	/**
	 * @brief Read one block of data from the specified Logical Block Address (LBA).
	 * @param[in] block Target zero-based block index.
	 * @param[out] des Pointer to the destination buffer (at least `getBlockSize()` bytes).
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @pre Callers should acquire the inherited `Mutex` via `lock()` before calling.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t read(uint32_t block, void *des) = 0;

	/**
	 * @brief Check whether the storage medium is currently connected and ready for I/O.
	 * @return `true` if the medium is present and initialized; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	virtual bool isConnected(void) = 0;
};

#endif

