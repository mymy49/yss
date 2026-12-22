/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/I2s.h>

#pragma GCC optimize("O1")

/**
 * @file drv_I2s.cpp
 * @details Implementation of generic `I2s` base driver methods including construction
 *          and audio channel frame size retrieval.
 */

/**
 * @details Forwards `drvSetup` to the `Drv` base class constructor.
 * @see Drv::Drv(const setup_t &)
 * @bug Protected state members (`mMode`, `mCurrentDma`, `mLastTransferIndex`,
 *      `mTransferBufferSize`, `mLastCheckCount`, `mDataBuffer`, `mDataSize`) are not
 *      initialized here; accessing `getChannelFrameSize()` before `initialize()` returns
 *      an uninitialized value for non-static instances.
 */
I2s::I2s(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
}

/**
 * @details Returns the cached byte size of a single audio sample frame (`mDataSize`)
 *          configured by the target-specific `initialize()` implementation.
 * @see I2s::initialize()
 */
uint32_t I2s::getChannelFrameSize(void)
{
	// Return the configured I2S data channel frame size.
	return mDataSize;
}

