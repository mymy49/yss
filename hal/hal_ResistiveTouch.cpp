/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <hal/ResistiveTouch.h>

/**
 * @details Initializes default calibration parameters assuming a 12-bit ADC range (0..4095)
 *          and a 320x240 display, then invokes `update()` to precompute axis scaling dividers.
 * @see ResistiveTouch::update(), ResistiveTouch::setCalibrationData()
 */
ResistiveTouch::ResistiveTouch()
{
	mCalibrationData.topLeftX = 0;
	mCalibrationData.topLeftY = 0;
	mCalibrationData.botRightX = 4095;
	mCalibrationData.botRightY = 4095;
	mCalibrationData.width = 320;
	mCalibrationData.height = 240;
	update();
}

/**
 * @details Stores the supplied calibration parameters in `mCalibrationData` and calls
 *          `update()` to refresh `mXDivider`, `mYDivider`, and `mPosition` bounds.
 * @see ResistiveTouch::update(), ResistiveTouch::getCalibrationData()
 */
void ResistiveTouch::setCalibrationData(calibration_t data)
{
	mCalibrationData = data;	
	update();
}

/**
 * @details Returns a copy of `mCalibrationData`.
 */
ResistiveTouch::calibration_t ResistiveTouch::getCalibrationData()
{
	return mCalibrationData;
}

/**
 * @details Records the raw ADC samples in `mLastConvertedAdcX`/`mLastConvertedAdcY`, linearly
 *          maps both axes to `[0, width]` and `[0, height]`, updates `mPosition`, and returns it.
 * @bug Because `x` and `y` are `uint16_t`, negative scaling results wrap before `if (x < 0)` /
 *      `if (y < 0)` (which are always false). Furthermore, the upper-bound clamps execute
 *      `x = x > mCalibrationData.width;` and `y = y > mCalibrationData.height;`, assigning `1`
 *      instead of `mCalibrationData.width` / `mCalibrationData.height`.
 * @see ResistiveTouch::calculateX(), ResistiveTouch::calculateY()
 */
Position ResistiveTouch::calculate(uint16_t x, uint16_t y)
{
	// Save raw ADC readings for diagnostic or calibration-screen queries.
	mLastConvertedAdcX = x;
	mLastConvertedAdcY = y;

	// Scale raw ADC values linearly into screen coordinates.
	x = ((int32_t)x - mCalibrationData.topLeftX) * mCalibrationData.width / mXDivider;
	y = ((int32_t)y - mCalibrationData.topLeftY) * mCalibrationData.height / mYDivider;

	if(x < 0)
		x = 0;
	else if(x > mCalibrationData.width)
		x = x > mCalibrationData.width;
	if(y < 0)
		y = 0;
	else if(y > mCalibrationData.height)
		y = y > mCalibrationData.height;

	mPosition.setPosition(x, y);
	return mPosition;
}

/**
 * @details Converts a raw ADC X sample into a calibrated screen X coordinate using signed
 *          32-bit intermediate arithmetic, updates `mPosition`, and clamps the result.
 * @bug The upper-bound clamp `x_ = x_ > mCalibrationData.width;` assigns `1` instead of
 *      `mCalibrationData.width` when `x_` exceeds the configured width.
 * @see ResistiveTouch::calculateY(), ResistiveTouch::setCalibrationData()
 */
uint16_t ResistiveTouch::calculateX(uint16_t x)
{
	int32_t x_;
	x_ = mLastConvertedAdcX = x;
	// Scale raw ADC X value into screen pixel range using signed arithmetic.
	x_ = (x_ - (int32_t)mCalibrationData.topLeftX) * (int32_t)mCalibrationData.width / mXDivider;
	mPosition.setX(x_);
	if(x_ < 0)
		x_ = 0;
	else if(x_ > mCalibrationData.width)
		x_ = x_ > mCalibrationData.width;
	return x_;
}

/**
 * @details Converts a raw ADC Y sample into a calibrated screen Y coordinate using signed
 *          32-bit intermediate arithmetic, updates `mPosition`, and clamps the result.
 * @bug The upper-bound clamp `y_ = y_ > mCalibrationData.height;` assigns `1` instead of
 *      `mCalibrationData.height` when `y_` exceeds the configured height.
 * @see ResistiveTouch::calculateX(), ResistiveTouch::setCalibrationData()
 */
uint16_t ResistiveTouch::calculateY(uint16_t y)
{
	int32_t y_;
	y_ = mLastConvertedAdcY = y;
	// Scale raw ADC Y value into screen pixel range using signed arithmetic.
	y_ = (y_ - (int32_t)mCalibrationData.topLeftY) * (int32_t)mCalibrationData.height / mYDivider;
	mPosition.setY(y_);
	if(y_ < 0)
		y_ = 0;
	else if(y_ > mCalibrationData.height)
		y_ = y_ > mCalibrationData.height;
	return y_;
}

/**
 * @details Returns the raw ADC X value captured during the last conversion call.
 */
uint16_t ResistiveTouch::getLastConvertedAdcX()
{
	return mLastConvertedAdcX;
}

/**
 * @details Returns the raw ADC Y value captured during the last conversion call.
 */
uint16_t ResistiveTouch::getLastConvertedAdcY()
{
	return mLastConvertedAdcY;
}

/**
 * @details Recomputes signed ADC spans `mXDivider` and `mYDivider` from the corner calibration
 *          points and updates `mPosition`'s maximum bounds to match the display dimensions.
 * @see ResistiveTouch::setCalibrationData()
 */
void ResistiveTouch::update()
{
	mXDivider = (int32_t)(mCalibrationData.botRightX - mCalibrationData.topLeftX);
	mYDivider = (int32_t)(mCalibrationData.botRightY - mCalibrationData.topLeftY);
	mPosition.setMaxPosition(mCalibrationData.width, mCalibrationData.height);
}

