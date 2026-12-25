/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Area.h
 * @brief 2D rectangular area descriptor combining Position and Size.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_GUI_RECTANGULAR__H_
#define YSS_GUI_RECTANGULAR__H_

#include "Position.h"
#include "Size.h"

/**
 * @class Area
 * @brief Represents a 2D rectangular region defined by a top-left Position and a Size.
 * @author Yoon-Ki Hong
 * @note
 * Composes `Position` (`mPos`) and `Size` (`mSize`) to express screen or canvas bounding
 * boxes. Provides arithmetic operators and helpers for adjusting coordinates, dimensions,
 * and querying left/right/top/bottom boundaries.
 */
class Area
{
public:
	/**
	 * @brief Default-construct an Area at `(0, 0)` with size `0 x 0`.
	 * @author Yoon-Ki Hong
	 */
	Area();

	/**
	 * @brief Copy-construct an Area from another Area instance.
	 * @param[in] area Source Area whose position and size are copied.
	 * @author Yoon-Ki Hong
	 */
	Area(Area &area);

	/**
	 * @brief Construct an Area from explicit Position and Size objects.
	 * @param[in] pos Top-left origin coordinate.
	 * @param[in] size Width and height of the region.
	 * @author Yoon-Ki Hong
	 */
	Area(Position pos, Size size);

	/**
	 * @brief Construct an Area from explicit scalar coordinates and dimensions.
	 * @param[in] x Top-left horizontal coordinate.
	 * @param[in] y Top-left vertical coordinate.
	 * @param[in] width Width of the region in pixels/units.
	 * @param[in] height Height of the region in pixels/units.
	 * @author Yoon-Ki Hong
	 */
	Area(int16_t x, int16_t y, uint16_t width, uint16_t height);

	/**
	 * @brief Offset the Area's origin by adding a Position vector.
	 * @param[in] obj Offset vector to add to `mPos`.
	 * @author Yoon-Ki Hong
	 */
	void operator+=(Position obj);
	
	/**
	 * @brief Offset the Area's origin by subtracting a Position vector.
	 * @param[in] obj Offset vector to subtract from `mPos`.
	 * @author Yoon-Ki Hong
	 */
	void operator-=(Position obj);

	/**
	 * @brief Assign a new origin Position to the Area without modifying its Size.
	 * @param[in] obj New top-left Position.
	 * @author Yoon-Ki Hong
	 */
	void operator=(Position obj);

	/**
	 * @brief Expand the Area's dimensions by adding a Size.
	 * @param[in] obj Size increment to add to `mSize`.
	 * @author Yoon-Ki Hong
	 */
	void operator+=(Size obj);
	
	/**
	 * @brief Shrink the Area's dimensions by subtracting a Size.
	 * @param[in] obj Size decrement to subtract from `mSize`.
	 * @author Yoon-Ki Hong
	 */
	void operator-=(Size obj);

	/**
	 * @brief Assign a new Size to the Area without modifying its Position.
	 * @param[in] obj New Size.
	 * @author Yoon-Ki Hong
	 */
	void operator=(Size obj);

	/**
	 * @brief Set the rectangular region using Position and Size objects.
	 * @param[in] pos Top-left Position.
	 * @param[in] size Width and height Size.
	 * @author Yoon-Ki Hong
	 */
	void setRectanglar(Position pos, Size size);

	/**
	 * @brief Set the rectangular region using scalar coordinates and dimensions.
	 * @param[in] x Top-left X coordinate.
	 * @param[in] y Top-left Y coordinate.
	 * @param[in] width Region width.
	 * @param[in] height Region height.
	 * @author Yoon-Ki Hong
	 */
	void setRectanglar(int16_t x, int16_t y, uint16_t width, uint16_t height);

	/**
	 * @brief Return a mutable reference to the internal Size object.
	 * @return Reference to `mSize`.
	 * @author Yoon-Ki Hong
	 */
	Size &getSize();

	/**
	 * @brief Return a mutable reference to the internal Position object.
	 * @return Reference to `mPos`.
	 * @author Yoon-Ki Hong
	 */
	Position &getPosition();

	/**
	 * @brief Add a horizontal offset to the X coordinate.
	 * @param[in] x Delta X value.
	 * @author Yoon-Ki Hong
	 */
	void addX(int16_t x);

	/**
	 * @brief Subtract a horizontal offset from the X coordinate.
	 * @param[in] x Delta X value to subtract.
	 * @author Yoon-Ki Hong
	 */
	void subX(int16_t x);

	/**
	 * @brief Add a vertical offset to the Y coordinate.
	 * @param[in] y Delta Y value.
	 * @author Yoon-Ki Hong
	 */
	void addY(int16_t y);

	/**
	 * @brief Subtract a vertical offset from the Y coordinate.
	 * @param[in] y Delta Y value to subtract.
	 * @author Yoon-Ki Hong
	 */
	void subY(int16_t y);

	/**
	 * @brief Set the horizontal origin coordinate.
	 * @param[in] x New X coordinate.
	 * @author Yoon-Ki Hong
	 */
	void setX(int16_t x);

	/**
	 * @brief Set the vertical origin coordinate.
	 * @param[in] y New Y coordinate.
	 * @author Yoon-Ki Hong
	 */
	void setY(int16_t y);

	/**
	 * @brief Increase the Area's width.
	 * @param[in] width Width increment.
	 * @author Yoon-Ki Hong
	 */
	void addWidth(uint16_t width);

	/**
	 * @brief Decrease the Area's width (clamped at 0).
	 * @param[in] width Width decrement.
	 * @author Yoon-Ki Hong
	 */
	void subWidth(uint16_t width);

	/**
	 * @brief Increase the Area's height.
	 * @param[in] height Height increment.
	 * @author Yoon-Ki Hong
	 */
	void addHeight(uint16_t height);

	/**
	 * @brief Decrease the Area's height (clamped at 0).
	 * @param[in] height Height decrement.
	 * @author Yoon-Ki Hong
	 */
	void subHeight(uint16_t height);

	/**
	 * @brief Set the Area's width.
	 * @param[in] width New width value.
	 * @author Yoon-Ki Hong
	 */
	void setWidth(uint16_t width);

	/**
	 * @brief Set the Area's height.
	 * @param[in] height New height value.
	 * @author Yoon-Ki Hong
	 */
	void setHeight(uint16_t height);

	/**
	 * @brief Compute the right boundary (`X + width`).
	 * @return Right edge coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getRightBound();

	/**
	 * @brief Return the left boundary (`X`).
	 * @return Left edge coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getLeftBound();

	/**
	 * @brief Return the top boundary (`Y`).
	 * @return Top edge coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getTopBound();

	/**
	 * @brief Compute the bottom boundary (`Y + height`).
	 * @return Bottom edge coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getBotBound();

	/**
	 * @brief Get the X origin coordinate.
	 * @return Current X coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getX();

	/**
	 * @brief Get the Y origin coordinate.
	 * @return Current Y coordinate.
	 * @author Yoon-Ki Hong
	 */
	int16_t getY();

	/**
	 * @brief Get the Area's width.
	 * @return Current width.
	 * @author Yoon-Ki Hong
	 */
	uint16_t getWidth();

	/**
	 * @brief Get the Area's height.
	 * @return Current height.
	 * @author Yoon-Ki Hong
	 */
	uint16_t getHeight();

private :
	Position mPos; ///< Top-left origin coordinate of the Area.
	Size mSize;    ///< Width and height dimensions of the Area.
};

#endif

