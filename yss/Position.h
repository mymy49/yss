/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Position.h
 * @brief 2D signed coordinate container with configurable min/max clamping bounds.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_GUI_POSITION__H_
#define YSS_GUI_POSITION__H_

#include <stdint.h>

/**
 * @class Position
 * @brief Represents a 2D signed `(X, Y)` coordinate pair with optional clamping limits.
 * @author Yoon-Ki Hong
 * @note
 * By default, coordinates are clamped only to the full `int16_t` range `[-32768, 32767]`.
 * Calling `setMinPosition()` or `setMaxPosition()` restricts future assignments and arithmetic
 * mutations via `setX()`/`setY()` and immediately clamps the current coordinate.
 */
class Position
{
public:
	/**
	 * @brief Construct a Position at `(0, 0)` with full `int16_t` min/max limits.
	 * @author Yoon-Ki Hong
	 */
	Position(void);

	/**
	 * @brief Construct a Position initialized to `(x, y)` with full `int16_t` min/max limits.
	 * @param[in] x Initial horizontal coordinate.
	 * @param[in] y Initial vertical coordinate.
	 * @author Yoon-Ki Hong
	 */
	Position(int16_t x, int16_t y);
	
	/**
	 * @brief Return the current X coordinate.
	 * @return Current horizontal coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getX(void);

	/**
	 * @brief Return the current Y coordinate.
	 * @return Current vertical coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getY(void);

	/**
	 * @brief Add another Position's coordinates to this Position (clamped to bounds).
	 * @param[in] obj Offset Position to add.
	 * @author Yoon-Ki Hong
	 */
	void operator+=(Position obj);

	/**
	 * @brief Subtract another Position's coordinates from this Position (clamped to bounds).
	 * @param[in] obj Offset Position to subtract.
	 * @author Yoon-Ki Hong
	 */
	void operator-=(Position obj);

	/**
	 * @brief Copy `(X, Y)` coordinates from another Position while preserving this object's min/max bounds.
	 * @param[in] obj Source Position.
	 * @author Yoon-Ki Hong
	 */
	void operator=(Position obj);

	/**
	 * @brief Set the minimum allowed `(X, Y)` bounds and clamp the current position if needed.
	 * @param[in] x Minimum X bound.
	 * @param[in] y Minimum Y bound.
	 * @author Yoon-Ki Hong
	 */
	void setMinPosition(int16_t x, int16_t y);

	/**
	 * @brief Set the maximum allowed `(X, Y)` bounds and clamp the current position if needed.
	 * @param[in] x Maximum X bound.
	 * @param[in] y Maximum Y bound.
	 * @author Yoon-Ki Hong
	 */
	void setMaxPosition(int16_t x, int16_t y);

	/**
	 * @brief Add another Position's coordinates to this Position.
	 * @param[in] obj Offset Position to add.
	 * @author Yoon-Ki Hong
	 */
	void add(Position obj);

	/**
	 * @brief Subtract another Position's coordinates from this Position.
	 * @param[in] obj Offset Position to subtract.
	 * @author Yoon-Ki Hong
	 */
	void sub(Position obj);

	/**
	 * @brief Set `(X, Y)` from another Position (clamped to this object's bounds).
	 * @param[in] obj Source Position.
	 * @author Yoon-Ki Hong
	 */
	void setPosition(Position obj);

	/**
	 * @brief Set `(X, Y)` from explicit scalar values (clamped to bounds).
	 * @param[in] x New X coordinate.
	 * @param[in] y New Y coordinate.
	 * @author Yoon-Ki Hong
	 */
	void setPosition(int16_t x, int16_t y);

	/**
	 * @brief Add a delta to the X coordinate (clamped to bounds).
	 * @param[in] x Delta X value.
	 * @author Yoon-Ki Hong
	 */
	void addX(int16_t x);

	/**
	 * @brief Subtract a delta from the X coordinate (clamped to bounds).
	 * @param[in] x Delta X value to subtract.
	 * @author Yoon-Ki Hong
	 */
	void subX(int16_t x);

	/**
	 * @brief Add a delta to the Y coordinate (clamped to bounds).
	 * @param[in] y Delta Y value.
	 * @author Yoon-Ki Hong
	 */
	void addY(int16_t y);

	/**
	 * @brief Subtract a delta from the Y coordinate (clamped to bounds).
	 * @param[in] y Delta Y value to subtract.
	 * @author Yoon-Ki Hong
	 */
	void subY(int16_t y);

	/**
	 * @brief Set the X coordinate, clamping to `[mMinX, mMaxX]`.
	 * @param[in] x Desired X coordinate.
	 * @author Yoon-Ki Hong
	 */
	void setX(int16_t x);

	/**
	 * @brief Set the Y coordinate, clamping to `[mMinY, mMaxY]`.
	 * @param[in] y Desired Y coordinate.
	 * @author Yoon-Ki Hong
	 */
	void setY(int16_t y);

private :
	int16_t mX, mY, mMinX, mMinY, mMaxX, mMaxY; ///< Coordinates and inclusive min/max clamping bounds.
};

#endif

