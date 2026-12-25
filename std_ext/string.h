// MIT License

// Copyright (c) 2024 Yoon-Ki Hong

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef YSS_STRING__H_
#define YSS_STRING__H_

#include <string.h>
#include <stdint.h>

/**
 * @file string.h
 * @brief Extended memory copy and fill functions for the YSS framework.
 * @author Yoon-Ki Hong
 * @note Provides assembly-optimized memory fill routines (`memsethw`, `memsetw`) and
 *       DMA-backed memory transfer utilities (`memcpyd`, `memsetd`, `memsethwd`, `memsetwd`)
 *       that yield the calling thread while transfers complete.
 */

extern "C"
{
	/**
	 * @brief Fills a block of memory with a 16-bit halfword value.
	 * @param[out] __s Pointer to the destination memory block.
	 * @param[in] __c The 16-bit value to fill with (only the lower 16 bits are used).
	 * @param[in] __n The size of the memory block to fill, in bytes.
	 * @return Pointer to the destination memory block (advanced to the end of the written region in assembly implementations).
	 * @pre @p __s should be at least 2-byte aligned and @p __n must be a multiple of 2.
	 * @note Implemented in ARM Thumb assembly for high-throughput halfword memory fills.
	 * @author Yoon-Ki Hong
	 */
	void *memsethw(void *__s, int32_t  __c, uint32_t __n);

	/**
	 * @brief Fills a block of memory with a 32-bit word value.
	 * @param[out] __s Pointer to the destination memory block.
	 * @param[in] __c The 32-bit value to fill with.
	 * @param[in] __n The size of the memory block to fill, in bytes.
	 * @return Pointer to the destination memory block (advanced to the end of the written region in assembly implementations).
	 * @pre @p __s must be 4-byte aligned and @p __n must be a multiple of 4.
	 * @note Implemented in ARM Thumb assembly for high-throughput word memory fills.
	 * @author Yoon-Ki Hong
	 */
	void *memsetw(void *__s, int32_t  __c, uint32_t __n);
}

/**
 * @brief Copies a block of memory using the system DMA controller.
 * @param[out] des Pointer to the destination memory block.
 * @param[in] src Pointer to the source memory block.
 * @param[in] size The size of the memory block to copy, in bytes.
 * @note Yields the calling thread (`thread::yield()`) until the DMA transfer completes.
 * @warning Ensure source and destination buffers do not overlap and remain valid for the duration of the DMA transfer.
 * @author Yoon-Ki Hong
 */
void memcpyd(void* des, void* src, uint32_t size);

/**
 * @brief Fills a block of memory with an 8-bit byte value using the system DMA controller.
 * @param[out] des Pointer to the destination memory block.
 * @param[in] data The 8-bit value to fill the memory with.
 * @param[in] count The number of bytes to fill.
 * @note Yields the calling thread (`thread::yield()`) until the DMA transfer completes.
 * @author Yoon-Ki Hong
 */
void memsetd(void* des, uint8_t data, uint32_t count);

/**
 * @brief Fills a block of memory with a 16-bit halfword value using the system DMA controller.
 * @param[out] des Pointer to the destination memory block.
 * @param[in] data The 16-bit value to fill the memory with.
 * @param[in] count The number of 16-bit halfword elements to fill.
 * @pre @p des should be 2-byte aligned.
 * @note Yields the calling thread (`thread::yield()`) until the DMA transfer completes.
 * @author Yoon-Ki Hong
 */
void memsethwd(void* des, uint16_t data, uint32_t count);

/**
 * @brief Fills a block of memory with a 32-bit word value using the system DMA controller.
 * @param[out] des Pointer to the destination memory block.
 * @param[in] data The 32-bit value to fill the memory with.
 * @param[in] count The number of 32-bit word elements to fill.
 * @pre @p des should be 4-byte aligned.
 * @note Yields the calling thread (`thread::yield()`) until the DMA transfer completes.
 * @author Yoon-Ki Hong
 */
void memsetwd(void* des, uint32_t data, uint32_t count);

#endif
