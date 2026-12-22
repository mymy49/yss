/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_RUNTIME__H_
#define YSS_RUNTIME__H_

#include <stdint.h>
#include <drv/mcu.h>

/**
 * @file runtime.h
 * @brief System runtime monotonic clock query and control APIs.
 * @author Yoon-Ki Hong
 */

/**
 * @namespace runtime
 * @brief Provides monotonic system uptime queries (seconds, milliseconds, microseconds) and timer control.
 * @author Yoon-Ki Hong
 */
namespace runtime
{
/**
 * @brief Return elapsed monotonic time since system timer startup in seconds.
 * @return Elapsed time in seconds.
 * @author Yoon-Ki Hong
 */
uint32_t getSec(void);

/**
 * @brief Return elapsed monotonic time since system timer startup in milliseconds.
 * @return Elapsed time in milliseconds.
 * @author Yoon-Ki Hong
 */
uint64_t getMsec(void);

/**
 * @brief Return elapsed monotonic time since system timer startup in microseconds.
 * @return Elapsed time in microseconds.
 * @author Yoon-Ki Hong
 */
uint64_t getUsec(void);

/**
 * @brief Start the underlying hardware timer driving the runtime clock.
 * @author Yoon-Ki Hong
 */
void start(void);

/**
 * @brief Stop the underlying hardware timer driving the runtime clock.
 * @author Yoon-Ki Hong
 */
void stop(void);
}

#endif