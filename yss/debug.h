/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DEBUG__H_
#define YSS_DEBUG__H_

#include <stdint.h>

/**
 * @file debug.h
 * @brief Debug logging and formatted console output helper declarations.
 * @author Yoon-Ki Hong
 * @note Uses `<__cross_studio_io.h>` on CrossWorks/Rowley toolchains and declares
 *       `debug_printf()` directly on SEGGER Embedded Studio or STM32CubeIDE builds.
 */

#if defined(__SEGGER_LINKER) || defined(ST_CUBE_IDE)
/**
 * @brief Prints formatted debug output to the debugger console (similar to `printf`).
 * @param[in] fmt Null-terminated `printf`-style format control string.
 * @param[in] ... Optional variadic format arguments.
 * @return Number of characters written on success, or a negative value on error.
 * @author Yoon-Ki Hong
 */
int32_t  debug_printf(const char *fmt,...);
#else
#include <__cross_studio_io.h>
#endif
#endif

