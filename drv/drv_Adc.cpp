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
 * @details Validates `numOfCh > 0` (returning `error_t::WRONG_SIZE` otherwise), frees any
 *          previously allocated `mChannel` buffer, resets channel tracking counters, allocates
 *          an array of `numOfCh` `channel_t` descriptors from the heap, initializes every entry
 *          to safe defaults (`result = 0`, `lpfLevel = LPF_LV0`, `bit = RES_BIT12`), and stores
 *          `mMaxChCount`. Returns `error_t::MALLOC_FAILED` if allocation fails.
 * @see Adc::initialize()
 */
error_t Adc::malloc(uint8_t numOfCh)
{
	// Reject invalid zero-channel allocation requests.
	if (numOfCh == 0)
		return error_t::WRONG_SIZE;

	// Release previously allocated channel descriptors to prevent memory leaks.
	if (mChannel != nullptr)
	{
		delete[] mChannel;
		mChannel = nullptr;
	}

	// Reset channel tracking state before attempting allocation.
	mConvertingIndex = 0;
	mChCount = 0;
	mMaxChCount = 0;

	// Allocate the channel descriptor array for the requested number of ADC inputs.
	mChannel = new channel_t[numOfCh];

	// Fail gracefully if heap allocation did not succeed.
	if(mChannel == nullptr)
		return error_t::MALLOC_FAILED;

	// Initialize all channel entries to safe default values.
	for (uint8_t i = 0; i < numOfCh; i++)
	{
		mChannel[i].result = 0;
		mChannel[i].lpfLevel = LPF_LV0;
		mChannel[i].bit = RES_BIT12;
	}

	// Store the allocated channel capacity.
	mMaxChCount = numOfCh;

	return error_t::ERROR_NONE;
}


