/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */
/**
 * @file Flash.h
 * @brief Flash controller driver selector header file.
 *
 * Includes the target-specific internal Flash memory controller driver header based on
 * the active MCU macro (e.g., STM32F0/F1/F4/F7, GD32F1, or Nuvoton M480/M4xx/M25x).
 * Target Flash implementations typically expose APIs for page/sector erasure, address
 * resolution, word programming, and unique device ID reading.
 *
 * ### Erasure & Programming Example (Nuvoton Target)
 * @code
 * Flash flash;
 *
 * uint32_t pageIndex = 100;
 * uint32_t dataBuffer[128]; // 512 bytes to program
 *
 * if (flash.erasePage(pageIndex) == error_t::ERROR_NONE)
 * {
 *     if (flash.program(pageIndex, dataBuffer, 128) == error_t::ERROR_NONE)
 *     {
 *         // Programming succeeded
 *     }
 * }
 * @endcode
 *
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_FLASH__H_
#define YSS_DRV_FLASH__H_

#include <drv/mcu.h>

#if defined(STM32F4) || defined(STM32F1) || defined(STM32F7) || defined (STM32F0) || defined(GD32F1)

#include <drv/class_flash_stm32f0_f1_f4_f7.h>

#elif defined(STM32G4)

#error "Deleted due to restructuring. Needs to be rewritten."

#elif defined(__M480_FAMILY) || defined(__M4xx_FAMILY) || defined(__M25x_FAMILY)

#include <drv/NuvotonFlash.h>

#else

#define YSS_DRV_FLASH_UNSUPPORTED

#endif

#endif

