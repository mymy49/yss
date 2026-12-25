/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file ResistiveTouch.h
 * @brief Hardware Abstraction Layer (HAL) base class for 4-wire resistive touchscreens.
 * @author Yoon-Ki Hong
 */

#ifndef	YSS_HAL_RESISTIVE_TOUCH__H_
#define	YSS_HAL_RESISTIVE_TOUCH__H_

#include "PointerDevice.h"
#include <yss/Position.h>

class Position;

/**
 * @class ResistiveTouch
 * @brief HAL base class for resistive touchscreen controllers, adding linear ADC-to-screen calibration.
 * @author Yoon-Ki Hong
 * @note
 * Inherits from `PointerDevice` (`<hal/PointerDevice.h>`) to push calibrated touch events
 * into the GUI event pipeline. Stores two-point corner calibration coordinates and display
 * resolution (`calibration_t`) and converts raw ADC readings into screen pixel coordinates.
 */
class ResistiveTouch : public PointerDevice
{		
public :
	/**
	 * @struct calibration_t
	 * @brief Two-point calibration parameters mapping raw ADC readings to screen coordinates.
	 * @author Yoon-Ki Hong
	 */
	struct calibration_t
	{
		uint16_t topLeftX;  ///< Raw ADC X value at the top-left corner of the display.
		uint16_t topLeftY;  ///< Raw ADC Y value at the top-left corner of the display.
		uint16_t botRightX; ///< Raw ADC X value at the bottom-right corner of the display.
		uint16_t botRightY; ///< Raw ADC Y value at the bottom-right corner of the display.
		uint16_t width;     ///< Display horizontal resolution in pixels.
		uint16_t height;    ///< Display vertical resolution in pixels.
	};

	/**
	 * @brief Construct a ResistiveTouch instance with default 12-bit ADC (0..4095) and 320x240 calibration.
	 * @author Yoon-Ki Hong
	 */
	ResistiveTouch();

	/**
	 * @brief Apply new touchscreen calibration parameters and recompute axis scaling dividers.
	 * @param[in] data Calibration parameters structure.
	 * @pre `data.botRightX != data.topLeftX` and `data.botRightY != data.topLeftY` to avoid division by zero.
	 * @author Yoon-Ki Hong
	 */
	void setCalibrationData(calibration_t data);

	/**
	 * @brief Retrieve the currently active touchscreen calibration parameters.
	 * @return Copy of the active `calibration_t` structure.
	 * @author Yoon-Ki Hong
	 */
	calibration_t getCalibrationData();

	/**
	 * @brief Convert raw ADC `(x, y)` samples into a calibrated screen `Position`.
	 * @param[in] x Raw ADC X sample.
	 * @param[in] y Raw ADC Y sample.
	 * @return Calibrated `Position` clamped to the configured display dimensions.
	 * @author Yoon-Ki Hong
	 */
	Position calculate(uint16_t x, uint16_t y);

	/**
	 * @brief Convert a raw ADC X sample into a calibrated screen X coordinate.
	 * @param[in] x Raw ADC X sample.
	 * @return Calibrated horizontal pixel coordinate.
	 * @author Yoon-Ki Hong
	 */
	uint16_t calculateX(uint16_t x);

	/**
	 * @brief Convert a raw ADC Y sample into a calibrated screen Y coordinate.
	 * @param[in] y Raw ADC Y sample.
	 * @return Calibrated vertical pixel coordinate.
	 * @author Yoon-Ki Hong
	 */
	uint16_t calculateY(uint16_t y);

	/**
	 * @brief Return the most recent raw ADC X sample passed to `calculate()` or `calculateX()`.
	 * @return Last converted raw ADC X value.
	 * @author Yoon-Ki Hong
	 */
	uint16_t getLastConvertedAdcX();
	
	/**
	 * @brief Return the most recent raw ADC Y sample passed to `calculate()` or `calculateY()`.
	 * @return Last converted raw ADC Y value.
	 * @author Yoon-Ki Hong
	 */
	uint16_t getLastConvertedAdcY();

protected :
	int32_t mXDivider; ///< Precomputed signed X ADC span (`botRightX - topLeftX`).
	int32_t mYDivider; ///< Precomputed signed Y ADC span (`botRightY - topLeftY`).
	Position mPosition;///< Cached last calibrated screen coordinate.

	/**
	 * @brief Recompute `mXDivider`, `mYDivider`, and `mPosition` maximum bounds from `mCalibrationData`.
	 * @author Yoon-Ki Hong
	 */
	void update();

private :
	calibration_t mCalibrationData; ///< Active touchscreen calibration settings.
	uint16_t mLastConvertedAdcX;    ///< Last raw ADC X reading recorded during conversion.
	uint16_t mLastConvertedAdcY;    ///< Last raw ADC Y reading recorded during conversion.
};

#endif

