/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Adc.h>

/**
 * @file drv_Adc.cpp
 * @details Implementation of common `Adc` base driver methods including construction,
 *          channel array allocation, and scaled conversion result retrieval.
 */

/**
 * @details Forwards `drvSetup` to the `Drv` base class and initializes the channel
 *          pointer and channel counters to their empty state prior to allocation.
 * @see Adc::malloc()
 */
Adc::Adc(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
	// Initialize ADC channel state and counters before allocation.
	mChannel = nullptr;
	mConvertingIndex = 0;
	mChCount = 0;
	mMaxChCount = 0;
}

/**
 * @details Validates `index` against the number of registered channels (`mChCount`).
 *          If valid, right-shifts the fixed-point filtered accumulator (`mChannel[index].result`)
 *          by the configured `bit_t` shift count (`mChannel[index].bit`) to obtain the
 *          requested virtual resolution. Returns `-1` when `index` is out of range.
 * @see Adc::bit_t
 */
int32_t Adc::getResult(uint8_t index)
{
	// Return the converted value at the requested channel index.
	// Shift the raw ADC result by the configured resolution bits.
	if(index < mChCount)
		return mChannel[index].result >> mChannel[index].bit;
	else
		return -1;
}

/**
 * @details Allocates an array of `numOfCh` `channel_t` descriptors from the heap and
 *          records `mMaxChCount` on success. Returns `error_t::MALLOC_FAILED` if the
 *          allocation returns `nullptr`.
 * @see Adc::initialize()
 * @bug Calling `malloc()` more than once without freeing the previous `mChannel` array
 *      leaks memory, and the newly allocated `channel_t` entries are not zero-initialized.
 */
error_t Adc::malloc(uint8_t numOfCh)
{
	// Allocate the channel descriptor array for the requested number of ADC inputs.
	mChannel = new channel_t[numOfCh];

	// Fail gracefully if heap allocation did not succeed.
	if(mChannel == nullptr)
		return error_t::MALLOC_FAILED;

	// Store the allocated channel capacity.
	mMaxChCount = numOfCh;

	return error_t::ERROR_NONE;
}


