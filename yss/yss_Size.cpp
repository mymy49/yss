/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <yss/Size.h>

/**
 * @details Initializes width and height to 0 and upper clamping limits to 0xFFFF.
 */
Size::Size(void)
{
	mWidth = mHeight = 0;
	mMaxWidth = mMaxHeight = 0xFFFF;
}

/**
 * @details Initializes width and height directly and sets upper clamping limits to 0xFFFF.
 */
Size::Size(uint16_t width, uint16_t height)
{
	mWidth = width;
	mHeight = height;
	mMaxWidth = mMaxHeight = 0xFFFF;
}

/**
 * @details Adds @p obj's dimensions via setWidth()/setHeight() so maximum bounds are enforced.
 */
void Size::operator+=(Size obj)
{
	setWidth(mWidth + obj.mWidth);
	setHeight(mHeight + obj.mHeight);
}

/**
 * @details Copies @p obj's width and height via setWidth()/setHeight(), preserving this object's limits.
 */
void Size::operator=(Size obj)
{
	setWidth(obj.mWidth);
	setHeight(obj.mHeight);
}

/**
 * @details Adds scalar width and height increments via setWidth()/setHeight().
 */
void Size::add(uint16_t width, uint16_t height)
{
	setWidth(mWidth + width);
	setHeight(mHeight + height);
}

/**
 * @details Adds @p obj's width and height via setWidth()/setHeight().
 */
void Size::add(Size obj)
{
	setWidth(mWidth + obj.mWidth);
	setHeight(mHeight + obj.mHeight);
}

/**
 * @details Returns the stored width value mWidth.
 */
uint16_t Size::getWidth(void)
{
	return mWidth;
}

/**
 * @details Returns the stored height value mHeight.
 */
uint16_t Size::getHeight(void)
{
	return mHeight;
}

/**
 * @details Updates mMaxWidth and mMaxHeight, then clamps current dimensions via setWidth()/setHeight().
 */
void Size::setMaxSize(uint16_t width, uint16_t height)
{
	mMaxWidth = width;
	mMaxHeight = height;

	// Re-clamp existing width and height to the new upper limits.
	setWidth(mWidth);
	setHeight(mHeight);
}

/**
 * @details Updates width and height through setWidth()/setHeight() so clamping is applied.
 */
void Size::setSize(uint16_t width, uint16_t height)
{
	setWidth(width);
	setHeight(height);
}

/**
 * @details Copies width and height from @p obj through setWidth()/setHeight().
 */
void Size::setSize(Size obj)
{
	setWidth(obj.mWidth);
	setHeight(obj.mHeight);
}

/**
 * @details Subtracts @p width from mWidth with zero clamping, then updates mHeight.
 * @bug Calls `setHeight(mHeight - height)` prior to the `if (mHeight > height)` check,
 *      subtracting @p height twice (or underflowing before clamping).
 */
void Size::sub(uint16_t width, uint16_t height)
{
	// Saturate width subtraction at 0 to avoid unsigned underflow.
	if(mWidth > width)
		setWidth(mWidth - width);
	else
		setWidth(0);

	setHeight(mHeight - height);
	if(mHeight > height)
		setHeight(mHeight - height);
	else
		setHeight(0);
}

/**
 * @details Subtracts @p obj's width with zero clamping, then updates mHeight.
 * @bug Calls `setHeight(mHeight - obj.mHeight)` prior to the `if (mHeight > obj.mHeight)`
 *      check, subtracting @p obj.mHeight twice (or underflowing before clamping).
 */
void Size::sub(Size obj)
{
	// Saturate width subtraction at 0 to avoid unsigned underflow.
	if(mWidth > obj.mWidth)
		setWidth(mWidth - obj.mWidth);
	else
		setWidth(0);

	setHeight(mHeight - obj.mHeight);
	if(mHeight > obj.mHeight)
		setHeight(mHeight - obj.mHeight);
	else
		setHeight(0);
}

/**
 * @details Subtracts @p obj's width and height and passes the results to setWidth()/setHeight().
 * @bug Does not guard against unsigned underflow when `obj.mWidth > mWidth` or `obj.mHeight > mHeight`.
 */
void Size::operator-=(Size obj)
{
	setWidth(mWidth - obj.mWidth);
	setHeight(mHeight - obj.mHeight);
}

/**
 * @details Increments mWidth via setWidth() to enforce mMaxWidth.
 */
void Size::addWidth(uint16_t width)
{
	setWidth(mWidth + width);
}

/**
 * @details Subtracts @p width from mWidth, saturating at 0 on underflow.
 */
void Size::subWidth(uint16_t width)
{
	if(mWidth > width)
		setWidth(mWidth - width);
	else
		setWidth(0);
}

/**
 * @details Increments mHeight via setHeight() to enforce mMaxHeight.
 */
void Size::addHeight(uint16_t height)
{
	setHeight(mHeight + height);
}

/**
 * @details Subtracts @p height from mHeight, saturating at 0 on underflow.
 */
void Size::subHeight(uint16_t height)
{
	if(mHeight > height)
		setHeight(mHeight - height);
	else
		setHeight(0);
}

/**
 * @details Clamps @p width to mMaxWidth and stores it in mWidth.
 */
void Size::setWidth(uint16_t width)
{
	if(width > mMaxWidth)
		width = mMaxWidth;

	mWidth = width;
}

/**
 * @details Clamps @p height to mMaxHeight and stores it in mHeight.
 */
void Size::setHeight(uint16_t height)
{
	if(height  > mMaxHeight)
		height = mMaxHeight;

	mHeight = height;
}
