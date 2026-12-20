/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file yss_FileSystem.cpp
 * @brief Implementation of the abstract `FileSystem` base class utilities.
 * @author Yoon-Ki Hong
 * @date 2026-12-20
 */

#include <yss/FileSystem.h>
#include <yss/error.h>

/**
 * @details Initializes partition metadata members to zero, binds the target `MassStorage`
 *          device pointer, and allocates a 512-byte heap sector buffer.
 * @see FileSystem::~FileSystem, FileSystem::checkMbr
 * @todo none
 * @bug none
 */
FileSystem::FileSystem(MassStorage &storage)
{
	mFirstSector = 0;
	mNumOfSector = 0;
	mPartitionType = 0;
	mAbleFlag = false;
	mStorage = &storage;
	mSectorBuffer = new uint8_t[512];
}

/**
 * @details Releases the 512-byte sector buffer allocated in the constructor.
 * @see FileSystem::FileSystem
 * @todo none
 * @bug none
 */
FileSystem::~FileSystem(void)
{
	delete[] mSectorBuffer;
}

/**
 * @details Reads sector 0 (Master Boot Record) from the attached `MassStorage` device,
 *          verifies the boot signature (`0x55`, `0xAA` at offset `0x1FE`), and scans the
 *          4 partition table entries starting at offset `0x1BE` to extract the first active
 *          partition's type, starting LBA (`mFirstSector`), and sector count (`mNumOfSector`)
 *          using alignment-safe little-endian byte assembly.
 * @see MassStorage::read, FileSystem::getSectorBuffer
 * @todo none
 * @bug none
 */
error_t FileSystem::checkMbr(void)
{
	uint8_t *buf;
	error_t result;
	
	// Ensure the 512-byte sector buffer allocation succeeded
	if(mSectorBuffer == nullptr)
		return error_t::MALLOC_FAILED;
	
	// Read MBR sector (LBA 0) while holding the storage mutex
	mStorage->lock();
	result = mStorage->read(0, mSectorBuffer);
	mStorage->unlock();
	
	if(result != error_t::ERROR_NONE)
		return result;

	// Verify standard MBR boot signature (0x55, 0xAA at offsets 510..511)
	if(mSectorBuffer[0x1FE] != 0x55 || mSectorBuffer[0x1FF] != 0xAA)
		return error_t::SIGNATURE;

	// Inspect the 4 primary partition entries (16 bytes each starting at offset 0x1BE)
	for(int32_t  i=0;i<4;i++)
	{
		buf = &mSectorBuffer[0x1BE + 0x10 * i];
		if(buf[4])
		{
			// Extract partition type, starting LBA, and total sector count (little-endian, unaligned-safe)
			mPartitionType = buf[4];
			mFirstSector = buf[8]
			             | ((uint32_t)buf[9] << 8)
			             | ((uint32_t)buf[10] << 16)
			             | ((uint32_t)buf[11] << 24);

			mNumOfSector = buf[12]
			             | ((uint32_t)buf[13] << 8)
			             | ((uint32_t)buf[14] << 16)
			             | ((uint32_t)buf[15] << 24);
			return error_t::ERROR_NONE;
		}
	}

	return error_t::NO_BOOT_SECTOR;
}

/**
 * @details Decodes a single 16-bit little-endian UTF-16 code unit from `utf16` without
 *          unaligned half-word reads and packs its 1-byte, 2-byte, or 3-byte UTF-8
 *          representation into the returned integer.
 * @see FileSystem::countUtf8Char
 * @todo none
 * @bug none
 */
int32_t  FileSystem::translateUtf16ToUtf8(void *utf16)
{
	if(utf16 == nullptr)
		return 0;

	// Read 16-bit little-endian UTF-16 safely without unaligned access
	const uint8_t *p = (const uint8_t*)utf16;
	uint32_t ch = p[0] | ((uint32_t)p[1] << 8);
	uint32_t utf8;

	if(ch <= 0x7F)
	{
		// 1-byte UTF-8: 0xxxxxxx
		utf8 = ch;
	}
	else if(ch <= 0x7FF)
	{
		// 2-byte UTF-8: 110xxxxx 10xxxxxx
		utf8 = 0xC080 | ((ch << 2) & 0x1F00) | (ch & 0x003F);
	}
	else
	{
		// 3-byte UTF-8: 1110xxxx 10xxxxxx 10xxxxxx
		utf8 = 0xE08080 | ((ch << 4) & 0x0F0000)
		     | ((ch << 2) & 0x003F00) | (ch & 0x00003F);
	}

	return (int32_t)utf8;
}

/**
 * @details Iterates through a null-terminated UTF-8 byte string and counts Unicode
 *          code points by incrementing only on non-continuation bytes (`(b & 0xC0) != 0x80`).
 * @see FileSystem::translateUtf16ToUtf8
 * @todo none
 * @bug none
 */
int32_t  FileSystem::countUtf8Char(void *utf8)
{
	if(utf8 == nullptr)
		return 0;

	const uint8_t *src = (const uint8_t*)utf8;
	int32_t count = 0;

	while(*src)
	{
		// Count only leading bytes (skip UTF-8 continuation bytes 10xxxxxx)
		if((*src & 0xC0) != 0x80)
			count++;

		src++;
	}

	return count;
}

/**
 * @details Returns the internal 512-byte sector buffer pointer for derived file system classes.
 * @see FileSystem::FileSystem, FileSystem::checkMbr
 * @todo none
 * @bug none
 */
void* FileSystem::getSectorBuffer(void)
{
	return mSectorBuffer;
}
