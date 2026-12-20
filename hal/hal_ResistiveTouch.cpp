/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <hal/ResistiveTouch.h>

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

void ResistiveTouch::setCalibrationData(calibration_t data)
{
	mCalibrationData = data;	
	update();
}

ResistiveTouch::calibration_t ResistiveTouch::getCalibrationData()
{
	return mCalibrationData;
}

Position ResistiveTouch::calculate(uint16_t x, uint16_t y)
{
	mLastConvertedAdcX = x;
	mLastConvertedAdcY = y;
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
 * @details Converts a raw 12-bit ADC X value into a calibrated screen X coordinate using
 *          signed 32-bit intermediate arithmetic to prevent unsigned underflow, updates `mPosition`,
 *          and clamps the result to the configured display width.
 * @see ResistiveTouch::calculateY, ResistiveTouch::setCalibrationData
 * @todo none
 * @bug none
 */
uint16_t ResistiveTouch::calculateX(uint16_t x)
{
	int32_t x_;
	x_ = mLastConvertedAdcX = x;
	// Scale raw ADC X value into screen pixel range using signed arithmetic
	x_ = (x_ - (int32_t)mCalibrationData.topLeftX) * (int32_t)mCalibrationData.width / mXDivider;
	mPosition.setX(x_);
	if(x_ < 0)
		x_ = 0;
	else if(x_ > mCalibrationData.width)
		x_ = x_ > mCalibrationData.width;
	return x_;
}

/**
 * @details Converts a raw 12-bit ADC Y value into a calibrated screen Y coordinate using
 *          signed 32-bit intermediate arithmetic to prevent unsigned underflow, updates `mPosition`,
 *          and clamps the result to the configured display height.
 * @see ResistiveTouch::calculateX, ResistiveTouch::setCalibrationData
 * @todo none
 * @bug none
 */
uint16_t ResistiveTouch::calculateY(uint16_t y)
{
	int32_t y_;
	y_ = mLastConvertedAdcY = y;
	// Scale raw ADC Y value into screen pixel range using signed arithmetic
	y_ = (y_ - (int32_t)mCalibrationData.topLeftY) * (int32_t)mCalibrationData.height / mYDivider;
	mPosition.setY(y_);
	if(y_ < 0)
		y_ = 0;
	else if(y_ > mCalibrationData.height)
		y_ = y_ > mCalibrationData.height;
	return y_;
}

uint16_t ResistiveTouch::getLastConvertedAdcX()
{
	return mLastConvertedAdcX;
}

uint16_t ResistiveTouch::getLastConvertedAdcY()
{
	return mLastConvertedAdcY;
}

void ResistiveTouch::update()
{
	mXDivider = (int32_t)(mCalibrationData.botRightX - mCalibrationData.topLeftX);
	mYDivider = (int32_t)(mCalibrationData.botRightY - mCalibrationData.topLeftY);
	mPosition.setMaxPosition(mCalibrationData.width, mCalibrationData.height);
}

