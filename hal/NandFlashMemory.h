/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_HAL_NAND_FLASH__H_
#define YSS_HAL_NAND_FLASH__H_

#include <yss/error.h>

/**
 * @file NandFlashMemory.h
 * @brief Abstract Hardware Abstraction Layer (HAL) base class for NAND flash memory devices.
 * @author Yoon-Ki Hong
 */

/**
 * @class NandFlashMemory
 * @brief Abstract HAL base class providing common NAND flash management, caching, and bad-block tracking.
 * @author Yoon-Ki Hong
 * @note
 * `NandFlashMemory` defines the device-independent interface and shared housekeeping logic for
 * NAND flash memory devices in the YSS OS HAL layer. During initialization (`initializeNandFlashMemory()`),
 * it resets the flash device, verifies the JEDEC ID against the derived driver's expected ID, allocates
 * internal page, spare, and bad-block bitmap buffers, and scans page 0 and page 1 spare areas of every
 * block to build a bad-block table.
 *
 * Concrete bus-specific base classes (such as `QuadspiNandFlashMemory`) and chip-specific drivers
 * (such as `W25N` and `W25N04KWZEIR`) inherit from this class and implement the pure virtual hardware
 * geometry and I/O primitives.
 *
 * @code
 * // Example: Using a concrete NandFlashMemory derivative (W25N04KWZEIR) in bootloader/App/src/bsp.cpp
 * W25N04KWZEIR nand;
 *
 * gpioD.setAsOutput(0);
 * W25N04KWZEIR::config_t nandConfig = {
 *     qspi0,
 *     {&gpioD, 0}
 * };
 *
 * error_t result = nand.initialize(nandConfig);
 * if (result == error_t::ERROR_NONE)
 * {
 *     uint32_t capacity = nand.getCapacity();
 *     if (!nand.isBadBlock(0))
 *     {
 *         nand.readPageDataToCache(0, 0);
 *         uint8_t *pageData = nand.getCachePageData();
 *         // Consume pageData[0 .. nand.getPageSize() - 1]
 *     }
 * }
 * @endcode
 */
class NandFlashMemory
{
public:
	/**
	 * @brief Constructs a NandFlashMemory object with uninitialized geometry and null buffer pointers.
	 *
	 * @param None.
	 * @return None (Constructor).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning The object cannot be used for read or bad-block queries until `initializeNandFlashMemory()` succeeds.
	 * @note Sets `mBlockCount`, `mPageCount`, `mPageSize` to 0 and `mPageBuffer` to `nullptr`.
	 * @pre None.
	 * @post Internal geometry fields are zeroed and `mPageBuffer` is `nullptr`.
	 * @deprecated None.
	 */
	NandFlashMemory();

	/**
	 * @brief Destroys the NandFlashMemory object and releases allocated page buffer memory.
	 *
	 * @param None.
	 * @return None (Destructor).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Ensure no ongoing NAND flash operations or references to `getCachePageData()` remain active.
	 * @note Releases `mPageBuffer` if it was allocated.
	 * @pre No threads are actively accessing this `NandFlashMemory` instance.
	 * @post Dynamically allocated page buffer memory is freed.
	 * @deprecated None.
	 */
	~NandFlashMemory();

	/**
	 * @brief Returns the total usable data capacity of the NAND flash memory in bytes.
	 *
	 * @param None.
	 * @return uint32_t Total capacity calculated as `mPageSize * mPageCount * mBlockCount`.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Returns 0 if called before `initializeNandFlashMemory()` has completed.
	 * @note Excludes spare (OOB) bytes; only main page data bytes are counted.
	 * @pre `initializeNandFlashMemory()` has completed successfully.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	uint32_t getCapacity();

	/**
	 * @brief Checks whether the specified erase block is marked as a bad block.
	 *
	 * @param[in] block Zero-based block index to inspect.
	 * @return bool Returns `true` if `block` is out of range (`block >= mBlockCount`) or flagged as bad in the bad-block bitmap; `false` otherwise.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Calling this before `initializeNandFlashMemory()` when `mBadBlockMarker` is uninitialized results in undefined behavior if `block < mBlockCount`.
	 * @note Bad-block status is scanned once during `initializeNandFlashMemory()` from byte 0 of page 0 and page 1 spare areas.
	 * @pre `initializeNandFlashMemory()` has completed successfully.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	bool isBadBlock(uint32_t block);

	/**
	 * @brief Reads a page from NAND flash into the internal page cache buffer (`mPageBuffer`).
	 *
	 * @param[in] block Zero-based target block index.
	 * @param[in] page Zero-based page index within the target block.
	 * @return error_t Returns `ERROR_NONE` on success, or an error code propagated from `readPageData()`.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Overwrites the previous contents of `mPageBuffer`.
	 * @note Retrieve the cached data pointer via `getCachePageData()` after this call succeeds.
	 * @pre `initializeNandFlashMemory()` has succeeded and `mPageBuffer` is allocated.
	 * @post `mPageBuffer` contains the main data bytes read from `(block, page)`.
	 * @deprecated None.
	 */
	error_t readPageDataToCache(uint32_t block, uint16_t page);

	/**
	 * @brief Returns a pointer to the internal page cache buffer.
	 *
	 * @param None.
	 * @return uint8_t* Pointer to `mPageBuffer` (size `mPageSize` bytes), or `nullptr` if not initialized.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Do not access beyond `getPageSize()` bytes or after the `NandFlashMemory` instance is destroyed.
	 * @note Typically called immediately after `readPageDataToCache()`.
	 * @pre `initializeNandFlashMemory()` has completed successfully.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	uint8_t* getCachePageData();

	/**
	 * @brief Reads the JEDEC manufacturer and device ID directly from the NAND flash hardware.
	 *
	 * @param[out] des Reference to a 32-bit variable where the read JEDEC ID will be stored.
	 * @return error_t Returns `ERROR_NONE` on success, or a bus/device error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Must be implemented by a derived device driver class.
	 * @note Invoked by `initializeNandFlashMemory()` to verify hardware identity against `getJedecId()`.
	 * @pre Underlying hardware bus (e.g., QSPI) must be initialized and accessible.
	 * @post `des` holds the JEDEC ID reported by the connected flash chip on success.
	 * @deprecated None.
	 */
	virtual error_t readJedecId(uint32_t &des) = 0;

	/**
	 * @brief Returns the expected JEDEC ID constant for the specific NAND flash chip model.
	 *
	 * @param None.
	 * @return uint32_t Expected JEDEC ID value used for verification during initialization.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Must be implemented by a concrete chip-specific derived class (e.g., `W25N04KWZEIR`).
	 * @note Compared against the value returned by `readJedecId()`.
	 * @pre None.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	virtual uint32_t getJedecId() = 0;

	/**
	 * @brief Issues a hardware or software reset command to the NAND flash device.
	 *
	 * @param None.
	 * @return error_t Returns `ERROR_NONE` on success, or an error code on failure/timeout.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Any ongoing flash program/erase operation may be aborted by a reset.
	 * @note Called at the start of `initializeNandFlashMemory()` to bring the chip into a known state.
	 * @pre Underlying hardware bus must be initialized.
	 * @post The NAND flash device is reset and ready to accept commands.
	 * @deprecated None.
	 */
	virtual error_t reset(void) = 0;

	/**
	 * @brief Returns the number of pages contained in each erase block.
	 *
	 * @param None.
	 * @return uint32_t Number of pages per block.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Must be implemented by a concrete chip-specific derived class.
	 * @note Cached into `mPageCount` during `initializeNandFlashMemory()`.
	 * @pre None.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	virtual uint32_t getPageCount() = 0;

	/**
	 * @brief Returns the total number of erase blocks in the NAND flash device.
	 *
	 * @param None.
	 * @return uint32_t Total number of blocks.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Must be implemented by a concrete chip-specific derived class.
	 * @note Cached into `mBlockCount` and used to size the `mBadBlockMarker` bitmap.
	 * @pre None.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	virtual uint32_t getBlockCount() = 0;

	/**
	 * @brief Returns the main data area size of a single page in bytes.
	 *
	 * @param None.
	 * @return uint32_t Main page size in bytes (must not exceed 16 KB).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning `initializeNandFlashMemory()` rejects page sizes greater than 16 KB with `error_t::WRONG_PAGE_SIZE`.
	 * @note Cached into `mPageSize` and used to allocate `mPageBuffer`.
	 * @pre None.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	virtual uint32_t getPageSize() = 0;

	/**
	 * @brief Returns the spare (out-of-band / OOB) area size of a single page in bytes.
	 *
	 * @param None.
	 * @return uint32_t Spare area size per page in bytes.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Must be implemented by a concrete chip-specific derived class.
	 * @note Cached into `mSpareSize` and used to allocate `mSpareBuffer`.
	 * @pre None.
	 * @post The internal state of the object remains unchanged.
	 * @deprecated None.
	 */
	virtual uint32_t getSpareSize() = 0;

	/**
	 * @brief Reads the main data area of a specific page into a caller-provided buffer.
	 *
	 * @param[in] block Zero-based target block index.
	 * @param[in] page Zero-based page index within the target block.
	 * @param[out] des Destination buffer of at least `getPageSize()` bytes to receive the page data.
	 * @return error_t Returns `ERROR_NONE` on success, or an error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning `des` must be large enough to hold an entire page (`getPageSize()` bytes).
	 * @note Must be implemented by a derived device driver class.
	 * @pre The NAND flash device is initialized and `des` is a valid writable buffer.
	 * @post `des` contains the main data bytes read from `(block, page)`.
	 * @deprecated None.
	 */
	virtual error_t readPageData(uint32_t block, uint16_t page, uint8_t *des) = 0;

	/**
	 * @brief Reads the spare (OOB) area of a specific page into a caller-provided buffer.
	 *
	 * @param[in] block Zero-based target block index.
	 * @param[in] page Zero-based page index within the target block.
	 * @param[out] des Destination buffer of at least `getSpareSize()` bytes to receive the spare data.
	 * @return error_t Returns `ERROR_NONE` on success, or an error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning `des` must be large enough to hold the page spare area (`getSpareSize()` bytes).
	 * @note Used during `initializeNandFlashMemory()` to inspect factory bad-block markers in spare byte 0.
	 * @pre The NAND flash device is reset/accessible and `des` is a valid writable buffer.
	 * @post `des` contains the spare area bytes read from `(block, page)`.
	 * @deprecated None.
	 */
	virtual error_t readPageSpare(uint32_t block, uint16_t page, uint8_t *des) = 0;

protected :
	uint8_t *mPageBuffer;       ///< Dynamically allocated internal cache buffer for one main page (`mPageSize` bytes).
	uint8_t *mSpareBuffer;      ///< Dynamically allocated temporary buffer for one page spare area (`mSpareSize` bytes).
	uint8_t *mBadBlockMarker;   ///< Dynamically allocated bitmask array storing bad-block flags (1 bit per block).
	uint32_t mBlockCount;       ///< Cached total number of erase blocks in the device.
	uint16_t mPageSize;         ///< Cached main page size in bytes.
	uint16_t mSpareSize;        ///< Cached spare (OOB) area size per page in bytes.
	uint16_t mPageCount;        ///< Cached number of pages per erase block.

	/**
	 * @brief Performs common NAND flash initialization: reset, JEDEC ID check, buffer allocation, and bad-block scan.
	 *
	 * @param None.
	 * @return error_t Returns `ERROR_NONE` on success, `JEDEC_ID_NOT_MATCHED`, `WRONG_PAGE_SIZE`, `MALLOC_FAILED`, or a lower-level bus error.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Calling this function more than once without freeing existing buffers will leak `mPageBuffer`, `mSpareBuffer`, and `mBadBlockMarker`.
	 * @note Intended to be called by derived bus-interface classes (such as `QuadspiNandFlashMemory::initialize()`) after binding bus resources.
	 * @pre Derived class hardware bus and chip-select resources must already be configured.
	 * @post Device geometry is cached, internal buffers are allocated, and `mBadBlockMarker` is populated for all blocks.
	 * @deprecated None.
	 */
	error_t initializeNandFlashMemory();

private :
};

#endif
