/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <instance.h>

/**
 * @details Global internal flash memory controller driver instance.
 *          Instantiated when the target MCU exposes a FLASH or FMC peripheral register
 *          block and flash driver support is not disabled via YSS_DRV_FLASH_UNSUPPORTED.
 * @see Flash
 */
#ifndef YSS_DRV_FLASH_UNSUPPORTED
#if defined(FLASH) || defined (FMC)
Flash flash;
#endif
#endif

/**
 * @details Global Nested Vectored Interrupt Controller (NVIC) driver instance.
 *          Instantiated on all targets unless disabled via YSS_DRV_NVIC_UNSUPPORTED.
 * @see Nvic
 */
#ifndef YSS_DRV_NVIC_UNSUPPORTED
Nvic nvic;
#endif
