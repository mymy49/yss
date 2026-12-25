/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_FILE_SYSTEM__H_
#define YSS_FILE_SYSTEM__H_

/**
 * @file FileSystem.h
 * @brief Abstract file system base class for mass storage access.
 * @author Yoon-Ki Hong
 */

#include <hal/MassStorage.h>
#include <yss/error.h>
#include <stdint.h>

/**
 * @class FileSystem
 * @brief Abstract base class for block-device file system implementations (e.g., FAT32).
 * @author Yoon-Ki Hong
 * @note
 * Manages the shared 512-byte sector buffer (`mSectorBuffer`), the bound `MassStorage`
 * interface (`mStorage`), and Master Boot Record (MBR) partition discovery (`checkMbr()`),
 * along with UTF-16/UTF-8 filename helpers. Concrete subclasses implement the pure virtual
 * directory navigation, entry management, and file I/O interface.
 */
class FileSystem
{
protected :

	uint8_t *mSectorBuffer;         ///< Dynamically allocated 512-byte sector transfer buffer.
	MassStorage *mStorage;          ///< Pointer to the underlying block storage device.
	uint32_t mNumOfSector, mFirstSector; ///< Total sector count and starting LBA of the active partition.
	uint8_t mPartitionType;         ///< MBR partition type code of the mounted partition.
	bool mAbleFlag;                 ///< True when the file system has been mounted and is usable.
	
	/**
	 * @brief Construct a FileSystem instance bound to the given mass storage device.
	 * @param[in] storage Reference to the MassStorage block device used by the file system.
	 * @author Yoon-Ki Hong
	 */
	FileSystem(MassStorage &storage);

	/**
	 * @brief Destroy the FileSystem instance and free its internal sector buffer.
	 * @author Yoon-Ki Hong
	 */
	~FileSystem(void);

	/**
	 * @brief Read and validate the Master Boot Record (MBR) and primary partition table.
	 * @return `error_t::ERROR_NONE` if a valid MBR and partition entry were found, or an error code.
	 * @post On success, populates `mPartitionType`, `mFirstSector`, and `mNumOfSector`.
	 * @author Yoon-Ki Hong
	 */
	error_t checkMbr(void);
	
	/**
	 * @brief Convert a single little-endian UTF-16 code unit into its packed UTF-8 representation.
	 * @param[in] utf16 Pointer to a 2-byte little-endian UTF-16 code unit.
	 * @return Packed 1-, 2-, or 3-byte UTF-8 sequence stored in the lower bytes, or `0` if @p utf16 is `nullptr`.
	 * @author Yoon-Ki Hong
	 */
	int32_t  translateUtf16ToUtf8(void *utf16);

	/**
	 * @brief Count the number of Unicode characters in a null-terminated UTF-8 string.
	 * @param[in] utf8 Pointer to the null-terminated UTF-8 string.
	 * @return Number of UTF-8 characters (code points), or `0` if @p utf8 is `nullptr`.
	 * @author Yoon-Ki Hong
	 */
	int32_t  countUtf8Char(void *utf8);

public :
	/**
	 * @brief Initialize and mount the file system on the attached mass storage device.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t initialize(void) = 0;

	/**
	 * @brief Return the number of subdirectories in the current directory.
	 * @return Directory count, or a negative error indicator.
	 * @author Yoon-Ki Hong
	 */
	virtual int32_t getDirectoryCount(void) = 0;

	/**
	 * @brief Return the number of files in the current directory.
	 * @return File count, or a negative error indicator.
	 * @author Yoon-Ki Hong
	 */
	virtual int32_t getFileCount(void) = 0;

	/**
	 * @brief Move the active directory cursor to the root directory.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t moveToRootDirectory(void) = 0;

	/**
	 * @brief Reset the entry cursor to the beginning of the current directory.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t moveToStart(void) = 0;

	/**
	 * @brief Navigate directly to a specific starting cluster number.
	 * @param[in] cluster Target cluster number.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t moveToCluster(uint32_t cluster) = 0;

	/**
	 * @brief Advance the directory cursor to the next file entry.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t moveToNextFile(void) = 0;

	/**
	 * @brief Copy the UTF-8 name of the current file or directory entry into a buffer.
	 * @param[out] des Destination buffer receiving the null-terminated name.
	 * @param[in] size Maximum capacity of @p des in bytes.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t getName(void* des, uint32_t size) = 0;

	/**
	 * @brief Advance the directory cursor to the next subdirectory entry.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t moveToNextDirectory(void) = 0;

	/**
	 * @brief Check whether the currently selected entry is a directory.
	 * @return `true` if the current entry is a directory; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	virtual bool isDirectory(void) = 0;

	/**
	 * @brief Check whether the currently selected entry is a regular file.
	 * @return `true` if the current entry is a file; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	virtual bool isFile(void) = 0;

	/**
	 * @brief Check whether another cluster follows the current cluster in the chain.
	 * @return `true` if a next cluster exists; `false` at end-of-chain.
	 * @author Yoon-Ki Hong
	 */
	virtual bool isHaveNextCluster(void) = 0;

	/**
	 * @brief Compare the current entry's name against a null-terminated UTF-8 string.
	 * @param[in] utfName UTF-8 name to compare with.
	 * @return `true` if the names match; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	virtual bool compareName(const char *utfName) = 0;

	/**
	 * @brief Descend into the currently selected subdirectory.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t enterDirectory(void) = 0;

	/**
	 * @brief Return from the current directory to its parent directory.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t returnDirectory(void) = 0;

	/**
	 * @brief Create a new subdirectory in the current directory.
	 * @param[in] name Null-terminated UTF-8 name of the directory to create.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t makeDirectory(const char*name) = 0;

	/**
	 * @brief Create a new empty file in the current directory.
	 * @param[in] name Null-terminated UTF-8 name of the file to create.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t makeFile(const char *name) = 0;

	/**
	 * @brief Open the currently selected file for sector read/write operations.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t open(void) = 0;

	/**
	 * @brief Read one sector from the currently open file into @p des.
	 * @param[out] des Destination buffer (at least one sector in size).
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t read(void *des) = 0;

	/**
	 * @brief Write one sector from @p src into the currently open file.
	 * @param[in] src Source buffer containing one sector of data to write.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t write(void *src) = 0;

	/**
	 * @brief Return the size of the currently selected or open file in bytes.
	 * @return File size in bytes.
	 * @author Yoon-Ki Hong
	 */
	virtual uint32_t getFileSize(void) = 0;

	/**
	 * @brief Advance the file or directory cursor to the next sector.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t moveToNextSector(void) = 0;

	/**
	 * @brief Close the currently open file and commit its final byte size.
	 * @param[in] fileSize Final size of the file in bytes.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t close(uint32_t fileSize) = 0;

	/**
	 * @brief Close the currently open file without modifying its recorded size.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t close(void) = 0;

	/**
	 * @brief Return the starting cluster number of the current directory.
	 * @return Current directory cluster number.
	 * @author Yoon-Ki Hong
	 */
	virtual uint32_t getCurrentDirectoryCluster(void) = 0;

	/**
	 * @brief Rewind the open file cursor back to the first sector of the file.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t moveToFileStart(void) = 0;

	/**
	 * @brief Return a pointer to the internal 512-byte sector buffer.
	 * @return Pointer to `mSectorBuffer`, or `nullptr` if allocation failed.
	 * @author Yoon-Ki Hong
	 */
	void* getSectorBuffer(void);
};

#endif
