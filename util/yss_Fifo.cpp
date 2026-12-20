/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <config.h>
#include <util/Fifo.h>
#include <std_ext/string.h>
#include <yss/scheduler.h>
#include <drv/Drv.h>

/**
 * @details Initializes the FIFO indices (`mHead` and `mTail`) to 1 and sets the internal buffer size
 *          `mSize` to `size + 64` on ARM Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`) to provide a 64-byte
 *          D-Cache line guard gap, or `size + 1` on other targets to distinguish between full and empty
 *          states. Memory is then dynamically allocated from the configured heap (`lmalloc` for L-heap,
 *          `cmalloc` for C-heap, or standard `new uint8_t[]`).
 * @see Fifo::~Fifo()
 * @todo None.
 * @bug None.
 */
Fifo::Fifo(uint32_t size)
{
	// Initialize data pointer to null and set read/write indices to 1 (empty state: mHead == mTail)
	mData = 0;
	mHead = 1;
	mTail = 1;

	// Reserve guard bytes to prevent full vs. empty ambiguity (and D-Cache line overlap on Cortex-A35)
#if defined(YSS__CORE_CA35_H_GENERIC)
	mSize = size + 64;
#else
	mSize = size + 1;
#endif

	// Free existing buffer if any, then allocate memory from the configured heap
	if (mData)
#if (YSS_L_HEAP_USE == true)
		lfree(mData);
	mData = (uint8_t *)lmalloc(mSize);
#elif (YSS_C_HEAP_USE == true)
		cfree(mData);
	mData = (uint8_t *)cmalloc(mSize);
#else
		delete mData;
	mData = new uint8_t[mSize];
#endif
}

/**
 * @details Releases the dynamically allocated circular buffer memory (`mData`) back to the appropriate
 *          heap (`lfree`, `cfree`, `hfree`, or `delete[]`) depending on the compile-time heap configuration.
 * @see Fifo::Fifo(uint32_t size)
 * @todo None.
 * @bug None.
 */
Fifo::~Fifo(void)
{
	// Deallocate the internal buffer using the matching heap deallocator
#if (YSS_L_HEAP_USE == true)
	if (mData)
		lfree(mData);
#elif (YSS_C_HEAP_USE == true)
	if (mData)
		cfree(mData);
#elif (YSS_H_HEAP_USE == true)
	if (mData)
		hfree(mData);
#else
	delete[] mData;
#endif
}

/**
 * @details Copies up to `size` bytes from the source buffer `src` into the circular buffer starting at `mHead`.
 *          In each iteration, it queries `getFreeBufferSize()` to check the available space and returns early
 *          if the buffer becomes full (`freeSize == 0`). Otherwise, it copies the data chunk using `memcpy`,
 *          advances `mHead` and the source pointer, and wraps `mHead` back to 0 when `mHead` reaches `mSize`.
 *          On ARM Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`), invokes `Drv::cleanDCache()` after each chunk
 *          and executes `__DSB()` at the end so DMA consumers observe the pushed data in main memory.
 * @see Fifo::push(uint8_t src)
 * @see Fifo::getFreeBufferSize()
 * @see Drv::cleanDCache()
 * @todo Consider returning the actual number of bytes written when an early return occurs due to `freeSize == 0`.
 * @bug 1) When `mTail > 0` and `mTail <= mHead`, `getFreeBufferSize()` returns the total free capacity across the wrap-around
 *      boundary rather than the linear space up to `mSize`, which can cause `memcpy(&mData[mHead], ...)` to write past `mData[mSize - 1]`.
 *      2) On Cortex-A35, `Drv::cleanDCache(&mData[mHead], freeSize)` is called after `mHead` has already been advanced,
 *      cleaning the region after the newly written bytes rather than the written region itself.
 */
void Fifo::push(void *src, uint32_t size)
{
	uint32_t freeSize;
	int8_t *cSrc = (int8_t*)src;

	// Loop until all requested bytes have been copied or the buffer becomes full
	while(size)
	{
		// Query the currently available free space in the FIFO buffer
		freeSize = getFreeBufferSize();

		// Exit early if there is no free space left in the buffer
		if(freeSize == 0)
			return;

		// Clamp the chunk size to the remaining number of bytes to push
		if(freeSize > size)
			freeSize = size;

		// Copy the chunk and advance the head index and source pointer
		if(freeSize)
		{
			memcpy(&mData[mHead], cSrc, freeSize);
			mHead += freeSize;
			cSrc += freeSize;

			// Wrap mHead around to the beginning of the buffer if it reaches the end
			if(mHead >= mSize)
				mHead = 0;

			// Decrement the remaining byte count
			size -= freeSize;

#if defined(YSS__CORE_CA35_H_GENERIC)
			// Clean D-Cache lines for DMA coherency on Cortex-A35
			Drv::cleanDCache(&mData[mHead], freeSize);
#endif
		}
	}

#if defined(YSS__CORE_CA35_H_GENERIC)
	// Ensure cache maintenance operations complete before returning
	__DSB();
#endif
}

/**
 * @details Writes a single byte `src` into the circular buffer at the current `mHead` index and increments `mHead`.
 *          If `mHead` reaches `mSize`, it wraps around to 0.
 * @see Fifo::push(void *src, uint32_t size)
 * @see Fifo::pop()
 * @todo None.
 * @bug None.
 */
void Fifo::push(uint8_t src)
{
	// Store the byte at the current head position and advance the head index
	mData[mHead++] = src;

	// Wrap around to the start of the buffer if the end of the array is reached
	if (mHead >= mSize)
		mHead = 0;
}

/**
 * @details Reads and removes a single byte from the current `mTail` position if the buffer is not empty
 *          (`mTail != mHead`). Increments `mTail` and wraps it around to 0 when it reaches `mSize`.
 *          Returns 0 if the buffer is empty.
 * @see Fifo::push(uint8_t src)
 * @see Fifo::getStoredBufferSize()
 * @todo None.
 * @bug None.
 */
uint8_t Fifo::pop(void)
{
	// Check if there is unread data in the FIFO buffer
	if(mTail != mHead)
	{
		// Read the oldest byte at mTail and increment the tail index
		uint8_t ch = mData[mTail++];

		// Wrap around to index 0 if mTail reaches the end of the buffer array
		if (mTail >= mSize)
			mTail = 0;

		return ch;
	}
	else
		// Return 0 when the FIFO buffer is empty
		return 0;
}

/**
 * @details Computes the total number of unread bytes currently stored in the circular buffer.
 *          When `mTail <= mHead`, the stored data is contiguous and equals `mHead - mTail`.
 *          When `mTail > mHead`, the stored data wraps around the end of the buffer and equals
 *          `mSize - (mTail - mHead)`.
 * @see Fifo::getStoredLinearBufferSize()
 * @see Fifo::getFreeBufferSize()
 * @todo None.
 * @bug None.
 */
uint32_t Fifo::getStoredBufferSize(void)
{
	// If head has not wrapped behind tail, return the direct difference
	if (mTail <= mHead)
		return mHead - mTail;
	else
		// If head has wrapped around, sum the tail-to-end and start-to-head regions
		return mSize - (mTail - mHead);
}

/**
 * @details Computes the number of contiguous bytes that can be read linearly starting from `&mData[mTail]`
 *          without crossing the end of the internal array (`mSize`). If the stored data wraps around,
 *          only the segment from `mTail` to `mSize` is counted.
 * @see Fifo::getStoredBuffer()
 * @see Fifo::releaseStoredBuffer(uint32_t size)
 * @todo None.
 * @bug None.
 */
uint32_t Fifo::getStoredLinearBufferSize(void)
{
	// If data does not wrap around, all stored bytes are linearly contiguous
	if(mTail <= mHead)	
		return mHead - mTail;
	else 
		// If data wraps around, return only the contiguous bytes from mTail to the end of the array
		return mSize - mTail;
}

/**
 * @details Returns the memory address of the oldest unread byte (`&mData[mTail]`) so the caller can
 *          read up to `getStoredLinearBufferSize()` contiguous bytes directly without copying to an
 *          intermediate buffer.
 * @see Fifo::getStoredLinearBufferSize()
 * @see Fifo::releaseStoredBuffer(uint32_t size)
 * @todo None.
 * @bug None.
 */
uint8_t* Fifo::getStoredBuffer()
{
	// Return the pointer to the current tail element in the circular buffer
	return &mData[mTail];
}

/**
 * @details Advances `mTail` by up to `size` bytes within the current linear stored segment after the caller
 *          has finished reading data from `getStoredBuffer()`. Clamps `size` to the maximum contiguous
 *          bytes available in the current linear segment (`mHead - mTail` when `mTail < mHead`, or
 *          `mSize - mTail` when `mTail > mHead`), and wraps `mTail` to 0 if it reaches `mSize`.
 * @see Fifo::getStoredBuffer()
 * @see Fifo::getStoredLinearBufferSize()
 * @todo None.
 * @bug None.
 */
void Fifo::releaseStoredBuffer(uint32_t size)
{
	uint32_t buf;

	// When stored data is contiguous between mTail and mHead
	if(mTail < mHead)
	{
		buf = mHead - mTail;
		// Clamp release size to the available stored bytes
		if(size > buf)
			size = buf;
	}
	// When stored data wraps around the end of the internal buffer
	else if(mTail > mHead)
	{
		buf = mSize - mTail;
		// Clamp release size to the linear segment up to the end of the buffer
		if(size > buf)
			size = buf;
	}
	else
		// Buffer is empty; nothing to release
		size = 0;

	// Advance the tail index by the released byte count
	mTail += size;

	// Wrap tail index around to 0 if it reaches the end of the internal array
	if(mTail >= mSize)
		mTail = 0;
}

/**
 * @details Computes the number of free bytes available for writing into the circular buffer.
 *          Subtracts 64 bytes on ARM Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`) to preserve a full
 *          cache-line guard gap, or 1 byte on other targets to prevent `mHead` from becoming
 *          equal to `mTail` when the buffer is full.
 * @see Fifo::getStoredBufferSize()
 * @see Fifo::getFreeLinearBufferSize()
 * @see Fifo::push(void *src, uint32_t size)
 * @todo None.
 * @bug None.
 */
uint32_t Fifo::getFreeBufferSize(void)
{
	// If head is at or ahead of tail, available space is (usable capacity - stored bytes)
	if (mTail <= mHead)
#if defined(YSS__CORE_CA35_H_GENERIC)
		return (mSize - 64) - (mHead - mTail);
#else
		return (mSize - 1) - (mHead - mTail);
#endif

	else
		// If head wrapped behind tail, available space is the gap between head and tail minus the guard region
#if defined(YSS__CORE_CA35_H_GENERIC)
		return (mTail - mHead) - 64;
#else
		return (mTail - mHead) - 1;
#endif
}

/**
 * @details Computes the number of contiguous free bytes writable linearly starting from `&mData[mHead]`
 *          without wrapping past `mSize`. When `mTail <= mHead`, the linear region extends to `mSize`
 *          (minus 1 guard byte if `mTail == 0`). When `mTail > mHead`, the linear region is the gap
 *          between `mHead` and `mTail` minus the guard region (64 bytes on Cortex-A35, 1 byte otherwise).
 *          Negative results are clamped to 0.
 * @see Fifo::getFreeBufferSize()
 * @see Fifo::getStoredLinearBufferSize()
 * @todo On Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`), consider enforcing the 64-byte guard gap when `mTail <= mHead` and `mTail < 64`.
 * @bug None.
 */
uint32_t Fifo::getFreeLinearBufferSize()
{
	int32_t size;

	// If head is at or ahead of tail, compute linear space up to the end of the internal array
	if (mTail <= mHead)
	{
		size = mSize - mHead;

		// Reserve 1 guard byte when tail is at index 0 so wrapping head does not collide with tail
		if(mTail == 0)
			size -= 1;
		
		// Clamp negative values to zero
		if(size < 0)
			size = 0;

		return size;
	}
	else
	{
		// If head wrapped behind tail, available linear space is the gap between head and tail minus the guard region
#if defined(YSS__CORE_CA35_H_GENERIC)
		size = mTail - mHead - 64;
#else
		size = mTail - mHead - 1;
#endif
		// Clamp negative values to zero when the gap is smaller than the guard region
		if(size < 0)
			size = 0;		
		return size;
	}
}


/**
 * @details Resets both `mTail` and `mHead` indices to 0, effectively discarding all stored data
 *          and restoring the FIFO buffer to its initial empty state.
 * @see Fifo::getStoredBufferSize()
 * @todo None.
 * @bug None.
 */
void Fifo::clear(void)
{
	// Reset both tail and head indices to empty the buffer
	mTail = mHead = 0;
}