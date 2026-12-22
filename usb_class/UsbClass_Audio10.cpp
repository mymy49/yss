/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// USB Audio Class 1.0 base driver implementation.

#include <usb_class/Audio10.h>
#include <drv/Usbd.h>
#include <string.h>

#pragma GCC optimize("O1")

/**
 * @details Zero-initializes `mConfig` so descriptor string pointers start null.
 */
Audio10::Audio10(void)
{
	memset(&mConfig, 0x00, sizeof(mConfig));
}

/**
 * @details Copies @p config into `mConfig` and returns `error_t::ERROR_NONE`.
 */
error_t Audio10::initialize(const config_t &config)
{
	mConfig = config;

	return error_t::ERROR_NONE;
}

/**
 * @details Reports 2 active endpoints (audio OUT and audio IN/feedback) to the USBD stack.
 */
uint8_t Audio10::getUsingEpCount(void)
{
	return 2;
}

/**
 * @details Default no-op wakeup handler; concrete subclasses may override to resume audio clocks.
 */
void Audio10::handleWakeup(void)
{
	
}

/**
 * @details Queries the bound `Usbd` controller for the byte count buffered on `mOutEpNum`.
 * @see Audio10::getRxData()
 */
uint32_t Audio10::getRxDataCount(void)
{
	return mUsbd->getOutRxDataSize(mOutEpNum);
}

/**
 * @details Reads @p size bytes from `mOutEpNum` via `Usbd::getOutRxData()` into @p des.
 * @see Audio10::getRxDataCount()
 */
error_t Audio10::getRxData(void *des, uint32_t size)
{
	return mUsbd->getOutRxData(mOutEpNum, des, size);
}

