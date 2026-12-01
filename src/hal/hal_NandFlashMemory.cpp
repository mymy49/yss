#include <hal/NandFlashMemory.h>
#include <string.h>

/**
 * @file hal_NandFlashMemory.cpp
 * @brief Implementation of the abstract NandFlashMemory HAL base class.
 */

/**
 * @details Zero-initializes the cached NAND geometry members (`mBlockCount`, `mPageCount`, `mPageSize`)
 *          and sets `mPageBuffer` to `nullptr`.
 * @see NandFlashMemory::~NandFlashMemory()
 * @see NandFlashMemory::initializeNandFlashMemory()
 * @todo Also initialize `mSpareBuffer`, `mBadBlockMarker`, and `mSpareSize` in the constructor.
 * @bug None.
 */
NandFlashMemory::NandFlashMemory()
{
	// Initialize geometry counters and internal page cache pointer to safe defaults
	mBlockCount = 0;
	mPageCount = 0;
	mPageSize = 0;
	mPageBuffer = nullptr;
}

/**
 * @details Releases the dynamically allocated page cache buffer (`mPageBuffer`) if it is non-null.
 * @see NandFlashMemory::NandFlashMemory()
 * @see NandFlashMemory::initializeNandFlashMemory()
 * @todo Also release `mSpareBuffer` and `mBadBlockMarker` if allocated to prevent memory leaks on destruction.
 * @bug `mSpareBuffer` and `mBadBlockMarker` allocated in `initializeNandFlashMemory()` are not freed here.
 */
NandFlashMemory::~NandFlashMemory()
{
	// Free the internal page cache buffer if it was allocated
	if(mPageBuffer != nullptr)
		delete[] mPageBuffer;
}

/**
 * @details Executes the standard NAND flash bring-up sequence:
 *          1. Issues a device reset via `reset()`.
 *          2. Reads the hardware JEDEC ID via `readJedecId()` and compares it against `getJedecId()`.
 *          3. Queries and caches device geometry (`mPageSize`, `mSpareSize`, `mBlockCount`, `mPageCount`)
 *             and validates that `mPageSize <= 16 KB`.
 *          4. Dynamically allocates `mPageBuffer`, `mSpareBuffer`, and the `mBadBlockMarker` bitmap
 *             (1 bit per block) and clears them to zero.
 *          5. Scans byte 0 of the spare area on page 0 and page 1 of every block; any block whose
 *             spare byte 0 is not `0xFF` is marked as bad in `mBadBlockMarker`.
 * @see NandFlashMemory::isBadBlock()
 * @see NandFlashMemory::readPageDataToCache()
 * @todo Check the return value of `readPageSpare()` during the bad-block scan loop.
 * @bug `memset(mPageBuffer, 0, 2048)` uses a hardcoded 2048-byte size instead of `mPageSize`, which
 *      can partially clear buffers larger than 2048 bytes or overflow buffers smaller than 2048 bytes.
 */
error_t NandFlashMemory::initializeNandFlashMemory()
{
	error_t result;
	uint32_t jedecId;

	// Step 1: Reset the NAND flash device into a known idle state
	result = reset();
	if(result != error_t::ERROR_NONE)
		return result;
	
	// Step 2: Read the JEDEC ID from hardware and verify it matches the expected chip ID
	result = readJedecId(jedecId);
	if(result != error_t::ERROR_NONE)
		return result;

	if(jedecId != getJedecId())
		return error_t::JEDEC_ID_NOT_MATCHED;

	// Step 3: Cache device geometry provided by the concrete derived driver
	mPageSize = getPageSize();
	mSpareSize = getSpareSize();
	mBlockCount = getBlockCount();
	mPageCount = getPageCount();

	// Reject unsupported page sizes exceeding 16 KB
	if(mPageSize > 16 * 1024)
		return error_t::WRONG_PAGE_SIZE;

	// Step 4: Allocate internal main-page cache, spare-area buffer, and bad-block bitmap
	mPageBuffer = new uint8_t[mPageSize];
	if(mPageBuffer == nullptr)
		return error_t::MALLOC_FAILED;

	mSpareBuffer = new uint8_t[mSpareSize];
	if(mSpareBuffer == nullptr)
		return error_t::MALLOC_FAILED;

	mBadBlockMarker = new uint8_t[(mBlockCount + 7) / 8];
	if(mBadBlockMarker == nullptr)
		return error_t::MALLOC_FAILED;

	// Zero-initialize all allocated buffers before scanning bad blocks
	memset(mPageBuffer, 0, 2048);
	memset(mSpareBuffer, 0, mSpareSize);
	memset(mBadBlockMarker, 0, (mBlockCount + 7) / 8);

	// Step 5: Scan factory bad-block markers in spare byte 0 of page 0 and page 1 for every block
	for(uint32_t i = 0; i < mBlockCount; i++)
	{
		readPageSpare(i, 0, mSpareBuffer);
		if(mSpareBuffer[0] != 0xFF)
			mBadBlockMarker[i/8] |= 1 << (i % 8);

		readPageSpare(i, 1, mSpareBuffer);
		if(mSpareBuffer[0] != 0xFF)
			mBadBlockMarker[i/8] |= 1 << (i % 8);
	}

	return error_t::ERROR_NONE;
}

/**
 * @details Computes the total main-area storage capacity in bytes by multiplying `mPageSize`,
 *          `mPageCount`, and `mBlockCount`.
 * @see NandFlashMemory::getPageSize()
 * @see NandFlashMemory::getPageCount()
 * @see NandFlashMemory::getBlockCount()
 * @todo Consider returning `uint64_t` if NAND devices exceeding 4 GB capacity are supported in the future.
 * @bug None.
 */
uint32_t NandFlashMemory::getCapacity()
{
	// Return total usable main-area capacity in bytes (excluding spare/OOB regions)
	return mPageSize * mPageCount * mBlockCount;
}

/**
 * @details Checks whether `block` exceeds `mBlockCount` (treating out-of-range indices as bad) and
 *          otherwise tests bit `(block % 8)` of `mBadBlockMarker[block / 8]`.
 * @see NandFlashMemory::initializeNandFlashMemory()
 * @todo None.
 * @bug None.
 */
bool NandFlashMemory::isBadBlock(uint32_t block)
{
	// Treat out-of-range block indices as unusable (bad)
	if(block >= mBlockCount)
		return true;
	
	// Fast-path byte check before testing the specific block bit in the bad-block bitmap
	if(mBadBlockMarker[block / 8])
	{
		if(mBadBlockMarker[block / 8] & 1 << (block % 8))
			return true;
	}

	return false;
}

/**
 * @details Delegates to the derived class's `readPageData()` implementation, targeting the internal
 *          `mPageBuffer` cache.
 * @see NandFlashMemory::readPageData()
 * @see NandFlashMemory::getCachePageData()
 * @todo None.
 * @bug None.
 */
error_t NandFlashMemory::readPageDataToCache(uint32_t block, uint16_t page)
{
	// Load the requested page's main data into the internal page cache buffer
	return readPageData(block, page, mPageBuffer);
}

/**
 * @details Returns the direct pointer to `mPageBuffer` populated by the most recent
 *          `readPageDataToCache()` call.
 * @see NandFlashMemory::readPageDataToCache()
 * @todo None.
 * @bug None.
 */
uint8_t* NandFlashMemory::getCachePageData()
{
	// Return pointer to the internal page cache buffer
	return mPageBuffer;
}

