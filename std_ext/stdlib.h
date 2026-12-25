/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_STDLIB__H_
#define YSS_STDLIB__H_

#include <stdlib.h>
#include <stdint.h>

/**
 * @file stdlib.h
 * @brief Extended standard library utilities for the YSS framework.
 * @author Yoon-Ki Hong
 * @note Defines helper functions extending the standard C library, such as hexadecimal
 *       ASCII string conversion.
 */

extern "C"
{
	/**
	 * @brief Converts a hexadecimal ASCII string to a 32-bit unsigned integer.
	 * @param[in] src Pointer to the null-terminated ASCII hexadecimal string to convert.
	 * @return The converted 32-bit unsigned integer, or 0 if conversion fails.
	 * @pre @p src must point to a valid null-terminated string of 1 to 8 hexadecimal digits.
	 * @note Returns 0 if the string is empty, exceeds 8 characters, or contains an invalid character.
	 * @author Yoon-Ki Hong
	 */
	uint32_t atox(const char *src);
}

#endif
