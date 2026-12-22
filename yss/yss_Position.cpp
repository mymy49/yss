/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <yss/Position.h>

/**
 * @details Initializes coordinates to (0, 0) and sets the clamping range to the full
 *          signed 16-bit integer limits [-32768, 32767].
 */
Position::Position(void)
{
	mX = mY = 0;
	mMinX = mMinY = -32768;
	mMaxX = mMaxY = 32767;
}

/**
 * @details Initializes the clamping range to [-32768, 32767] and assigns (x, y) via setX()/setY().
 */
Position::Position(int16_t x, int16_t y)
{
	mMinX = mMinY = -32768;
	mMaxX = mMaxY = 32767;
	setX(x);
	setY(y);
}

/**
 * @details Adds @p obj's X and Y components to mX and mY through setX()/setY() so bounds are enforced.
 */
void Position::operator+=(Position obj)
{
	setX(mX + obj.mX);
	setY(mY + obj.mY);
}

/**
 * @details Delegates to sub() to subtract @p obj's coordinates while enforcing bounds.
 */
void Position::operator-=(Position obj)
{
	sub(obj);
}

/**
 * @details Copies @p obj's X and Y coordinates through setX()/setY() without altering this object's limits.
 */
void Position::operator=(Position obj)
{
	setX(obj.mX);
	setY(obj.mY);
}

/**
 * @details Updates mMinX and mMinY, then re-applies setX()/setY() to clamp the current position.
 */
void Position::setMinPosition(int16_t x, int16_t y)
{
	mMinX = x;
	mMinY = y;
	
	// Re-clamp current coordinates against the updated lower bounds.
	setX(mX);
	setY(mY);
}

/**
 * @details Updates mMaxX and mMaxY, then re-applies setX()/setY() to clamp the current position.
 */
void Position::setMaxPosition(int16_t x, int16_t y)
{
	mMaxX = x;
	mMaxY = y;

	// Re-clamp current coordinates against the updated upper bounds.
	setX(mX);
	setY(mY);
}

/**
 * @details Adds @p obj's coordinates and clamps the result via setX()/setY().
 */
void Position::add(Position obj)
{
	setX(mX + obj.mX);
	setY(mY + obj.mY);
}

/**
 * @details Subtracts @p obj's coordinates and clamps the result via setX()/setY().
 */
void Position::sub(Position obj)
{
	setX(mX - obj.mX);
	setY(mY - obj.mY);
}

/**
 * @details Returns the stored horizontal coordinate mX.
 */
int16_t Position::getX(void)
{
	return mX;
}

/**
 * @details Returns the stored vertical coordinate mY.
 */
int16_t Position::getY(void)
{
	return mY;
}

/**
 * @details Copies coordinates from @p obj through setX()/setY() to enforce bounds.
 */
void Position::setPosition(Position obj)
{
	setX(obj.mX);
	setY(obj.mY);
}

/**
 * @details Sets both coordinates via setX()/setY() to enforce bounds.
 */
void Position::setPosition(int16_t x, int16_t y)
{
	setX(x);
	setY(y);
}

/**
 * @details Adds @p x to mX and clamps through setX().
 */
void Position::addX(int16_t x)
{
	setX(mX + x);
}

/**
 * @details Subtracts @p x from mX and clamps through setX().
 */
void Position::subX(int16_t x)
{
	setX(mX - x);
}

/**
 * @details Adds @p y to mY and clamps through setY().
 */
void Position::addY(int16_t y)
{
	setY(mY + y);
}

/**
 * @details Subtracts @p y from mY and clamps through setY().
 */
void Position::subY(int16_t y)
{
	setY(mY - y);
}

/**
 * @details Clamps @p x to the inclusive interval [mMinX, mMaxX] and stores it in mX.
 */
void Position::setX(int16_t x)
{
	// Clamp to lower or upper X limit.
	if(mMinX > x)
		x = mMinX;
	else if(mMaxX < x)
		x = mMaxX;
	mX = x;
}

/**
 * @details Clamps @p y to the inclusive interval [mMinY, mMaxY] and stores it in mY.
 */
void Position::setY(int16_t y)
{
	// Clamp to lower or upper Y limit.
	if(mMinY > y)
		y = mMinY;
	else if(mMaxY < y)
		y = mMaxY;
	mY = y;
}
