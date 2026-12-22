/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_L_MALLOC__H_
#define YSS_L_MALLOC__H_

#include <stdint.h>

/**
 * @file lmalloc.h
 * @brief Dynamic memory allocation functions for the external SDRAM local heap (L-heap).
 * @author Yoon-Ki Hong
 */

/**
 * @brief Free a memory block previously allocated from the external SDRAM L-heap via `lmalloc()`.
 * @param[in] addr Pointer to the memory block to release.
 * @note Synchronization via an internal ticket lock is handled automatically.
 * @warning Do not call from an ISR because lock contention invokes `thread::yield()`.
 * @author Yoon-Ki Hong
 */
void lfree(void* addr);

/**
 * @brief Allocate a contiguous block of memory from the external SDRAM L-heap.
 * @param[in] size Number of bytes to allocate.
 * @return Pointer to the allocated memory block, or `nullptr` if allocation fails.
 * @note Synchronization via an internal ticket lock is handled automatically.
 * @warning Do not call from an ISR because lock contention invokes `thread::yield()`.
 * @author Yoon-Ki Hong
 */
void* lmalloc(uint32_t size);

#endif


