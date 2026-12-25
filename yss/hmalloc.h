/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_H_MALLOC__H_
#define YSS_H_MALLOC__H_

#include <stdint.h>

/**
 * @file hmalloc.h
 * @brief Heap memory allocation helpers and synchronization primitives for the YSS heap manager.
 * @author Yoon-Ki Hong
 */

/**
 * @brief Allocate a block of memory from the system heap.
 * @param[in] size Number of bytes to allocate.
 * @return Pointer to the allocated memory block, or `nullptr` if allocation fails.
 * @pre Callers must hold the heap lock via `lockHmalloc()` before calling `hmalloc()` when
 *      concurrent heap access is possible.
 * @note Does not acquire the heap lock internally so multiple heap calls can be batched in
 *       a single critical section.
 * @author Yoon-Ki Hong
 */
void* hmalloc(uint32_t size);

/**
 * @brief Free a block of memory previously allocated by `hmalloc()`.
 * @param[in] addr Non-null pointer to the memory block to release.
 * @pre Callers must hold the heap lock via `lockHmalloc()` before calling `hfree()` when
 *      concurrent heap access is possible, and @p addr must be non-null.
 * @note Does not acquire the heap lock internally.
 * @author Yoon-Ki Hong
 */
void hfree(void* addr);

/**
 * @brief Acquire the heap allocator ticket lock to serialize concurrent heap access.
 * @warning Do not call from an ISR because waiting invokes `thread::yield()`.
 * @author Yoon-Ki Hong
 */
void lockHmalloc(void);

/**
 * @brief Release the heap allocator ticket lock previously acquired via `lockHmalloc()`.
 * @pre The calling thread must currently hold the heap lock.
 * @author Yoon-Ki Hong
 */
void unlockHmalloc(void);

/**
 * @brief Return the estimated remaining free heap capacity in bytes.
 * @return Remaining available heap bytes tracked against `__HEAP_SIZE__`.
 * @author Yoon-Ki Hong
 */
uint32_t getHeapRemainingCapacity(void);

#endif

