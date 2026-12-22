/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Size.h
 * @brief 2D unsigned dimension (width and height) container with configurable maximum bounds.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_GUI_SIZE__H_
#define YSS_GUI_SIZE__H_

#include <stdint.h>

/**
 * @class Size
 * @brief Represents a 2D unsigned `(width, height)` pair with configurable upper clamping bounds.
 * @author Yoon-Ki Hong
 * @note
 * By default, maximum bounds are initialized to `0xFFFF`. Calling `setMaxSize()` restricts
 * subsequent width/height updates via `setWidth()`/`setHeight()` and immediately clamps the
 * stored dimensions.
 */
class Size
{
public:
	/**
	 * @brief Construct a Size initialized to `0 x 0` with maximum bounds `0xFFFF x 0xFFFF`.
	 * @author Yoon-Ki Hong
	 */
	Size(void);

	/**
	 * @brief Construct a Size with explicit initial width and height.
	 * @param[in] width Initial width value.
	 * @param[in] height Initial height value.
	 * @author Yoon-Ki Hong
	 */
	Size(uint16_t width, uint16_t height);

	/**
	 * @brief Set upper clamping limits for width and height and clamp current dimensions.
	 * @param[in] width Maximum allowed width.
	 * @param[in] height Maximum allowed height.
	 * @author Yoon-Ki Hong
	 */
	void setMaxSize(uint16_t width, uint16_t height);
	
	/**
	 * @brief Return the current width.
	 * @return Stored width value.
	 * @author Yoon-Ki Hong
	 */
	uint16_t getWidth(void);

	/**
	 * @brief Return the current height.
	 * @return Stored height value.
	 * @author Yoon-Ki Hong
	 */
	uint16_t getHeight(void);

	/**
	 * @brief Add another Size's dimensions to this Size (clamped to max bounds).
	 * @param[in] obj Size increment to add.
	 * @author Yoon-Ki Hong
	 */
	void operator+=(Size obj);

	/**
	 * @brief Copy width and height from another Size while keeping this object's max bounds.
	 * @param[in] obj Source Size.
	 * @author Yoon-Ki Hong
	 */
	void operator=(Size obj);

	/**
	 * @brief Subtract another Size's dimensions from this Size.
	 * @param[in] obj Size decrement to subtract.
	 * @author Yoon-Ki Hong
	 */
	void operator-=(Size obj);

	/**
	 * @brief Increase width and height by scalar increments (clamped to max bounds).
	 * @param[in] width Width increment.
	 * @param[in] height Height increment.
	 * @author Yoon-Ki Hong
	 */
	void add(uint16_t width, uint16_t height);

	/**
	 * @brief Increase width and height by adding another Size (clamped to max bounds).
	 * @param[in] obj Size increment to add.
	 * @author Yoon-Ki Hong
	 */
	void add(Size obj);

	/**
	 * @brief Set width and height from scalar values (clamped to max bounds).
	 * @param[in] width Desired width.
	 * @param[in] height Desired height.
	 * @author Yoon-Ki Hong
	 */
	void setSize(uint16_t width, uint16_t height);

	/**
	 * @brief Set width and height from another Size (clamped to this object's max bounds).
	 * @param[in] obj Source Size.
	 * @author Yoon-Ki Hong
	 */
	void setSize(Size obj);

	/**
	 * @brief Decrease width and height by scalar decrements (clamped at 0).
	 * @param[in] width Width decrement.
	 * @param[in] height Height decrement.
	 * @author Yoon-Ki Hong
	 */
	void sub(uint16_t width, uint16_t height);

	/**
	 * @brief Decrease width and height by subtracting another Size (clamped at 0).
	 * @param[in] obj Size decrement.
	 * @author Yoon-Ki Hong
	 */
	void sub(Size obj);

	/**
	 * @brief Add a delta to width (clamped to max width).
	 * @param[in] width Width increment.
	 * @author Yoon-Ki Hong
	 */
	void addWidth(uint16_t width);

	/**
	 * @brief Subtract a delta from width (clamped at 0).
	 * @param[in] width Width decrement.
	 * @author Yoon-Ki Hong
	 */
	void subWidth(uint16_t width);

	/**
	 * @brief Add a delta to height (clamped to max height).
	 * @param[in] height Height increment.
	 * @author Yoon-Ki Hong
	 */
	void addHeight(uint16_t height);

	/**
	 * @brief Subtract a delta from height (clamped at 0).
	 * @param[in] height Height decrement.
	 * @author Yoon-Ki Hong
	 */
	void subHeight(uint16_t height);

	/**
	 * @brief Set width, clamping to `[0, mMaxWidth]`.
	 * @param[in] width Desired width.
	 * @author Yoon-Ki Hong
	 */
	void setWidth(uint16_t width);

	/**
	 * @brief Set height, clamping to `[0, mMaxHeight]`.
	 * @param[in] height Desired height.
	 * @author Yoon-Ki Hong
	 */
	void setHeight(uint16_t height);

private :
	uint16_t mWidth, mHeight, mMaxWidth, mMaxHeight; ///< Current dimensions and maximum clamping limits.
};

#endif

