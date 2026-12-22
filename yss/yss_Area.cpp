/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <yss/Area.h>

/**
 * @details Relies on the default constructors of mPos (0, 0) and mSize (0, 0).
 */
Area::Area()
{
}

/**
 * @details Copies the origin position and dimensions from @p area into mPos and mSize.
 */
Area::Area(Area &area)
{
	mPos = area.getPosition();
	mSize = area.getSize();
}

/**
 * @details Initializes mPos and mSize from the supplied Position and Size values.
 */
Area::Area(Position pos, Size size)
{
	mPos = pos;
	mSize = size;
}

/**
 * @details Initializes the Area dimensions and origin using the scalar parameters.
 */
Area::Area(int16_t x, int16_t y, uint16_t width, uint16_t height)
{
	mSize.setSize(width, height);
	mPos.setPosition(x, y);
}

/**
 * @details Delegates to Position::operator+=() on mPos.
 */
void Area::operator+=(Position obj)
{
	mPos += obj;
}

/**
 * @details Delegates to Position::operator-=() on mPos.
 */
void Area::operator-=(Position obj)
{
	mPos -= obj;
}

/**
 * @details Delegates to Position::operator=() on mPos.
 */
void Area::operator=(Position obj)
{
	mPos = obj;
}

/**
 * @details Delegates to Size::operator+=() on mSize.
 */
void Area::operator+=(Size obj)
{
	mSize += obj;
}

/**
 * @details Delegates to Size::operator-=() on mSize.
 */
void Area::operator-=(Size obj)
{
	mSize -= obj;
}

/**
 * @details Delegates to Size::operator=() on mSize.
 */
void Area::operator=(Size obj)
{
	mSize = obj;
}

/**
 * @details Updates mSize with @p size.
 * @bug The @p pos argument is currently ignored and mPos is not updated.
 */
void Area::setRectanglar(Position pos, Size size)
{
	mSize = size;
}

/**
 * @details Updates both mSize and mPos from the supplied scalar coordinates and dimensions.
 */
void Area::setRectanglar(int16_t x, int16_t y, uint16_t width, uint16_t height)
{
	mSize.setSize(width, height);
	mPos.setPosition(x, y);
}

/**
 * @details Returns a direct reference to the member Size instance mSize.
 */
Size &Area::getSize(void)
{
	return mSize;
}

/**
 * @details Returns a direct reference to the member Position instance mPos.
 */
Position &Area::getPosition(void)
{
	return mPos;
}

/**
 * @details Forwards the X increment to Position::addX() (respecting configured min/max clamps).
 */
void Area::addX(int16_t x)
{
	mPos.addX(x);
}

/**
 * @details Forwards the X decrement to Position::subX().
 */
void Area::subX(int16_t x)
{
	mPos.subX(x);
}

/**
 * @details Forwards the Y increment to Position::addY().
 */
void Area::addY(int16_t y)
{
	mPos.addY(y);
}

/**
 * @details Forwards the Y decrement to Position::subY().
 */
void Area::subY(int16_t y)
{
	mPos.subY(y);
}

/**
 * @details Forwards the new X value to Position::setX().
 */
void Area::setX(int16_t x)
{
	mPos.setX(x);
}

/**
 * @details Forwards the new Y value to Position::setY().
 */
void Area::setY(int16_t y)
{
	mPos.setY(y);
}

/**
 * @details Forwards the width increment to Size::addWidth().
 */
void Area::addWidth(uint16_t width)
{
	mSize.addWidth(width);
}

/**
 * @details Forwards the width decrement to Size::subWidth().
 */
void Area::subWidth(uint16_t width)
{
	mSize.subWidth(width);
}

/**
 * @details Forwards the height increment to Size::addHeight().
 */
void Area::addHeight(uint16_t height)
{
	mSize.addHeight(height);
}

/**
 * @details Forwards the height decrement to Size::subHeight().
 */
void Area::subHeight(uint16_t height)
{
	mSize.subHeight(height);
}

/**
 * @details Forwards the new width to Size::setWidth().
 */
void Area::setWidth(uint16_t width)
{
	mSize.setWidth(width);
}

/**
 * @details Forwards the new height to Size::setHeight().
 */
void Area::setHeight(uint16_t height)
{
	mSize.setHeight(height);
}

/**
 * @details Computes the right edge coordinate as `mPos.getX() + mSize.getWidth()`.
 */
int16_t Area::getRightBound()
{
	return mPos.getX() + mSize.getWidth();
}

/**
 * @details Returns the left edge coordinate (`mPos.getX()`).
 */
int16_t Area::getLeftBound()
{
	return mPos.getX();
}

/**
 * @details Returns the top edge coordinate (`mPos.getY()`).
 */
int16_t Area::getTopBound()
{
	return mPos.getY();
}

/**
 * @details Computes the bottom edge coordinate as `mPos.getY() + mSize.getHeight()`.
 */
int16_t Area::getBotBound()
{
	return mPos.getY() + mSize.getHeight();
}

/**
 * @details Returns the origin X coordinate from mPos.
 */
int16_t Area::getX()
{
	return mPos.getX();
}

/**
 * @details Returns the origin Y coordinate from mPos.
 */
int16_t Area::getY()
{
	return mPos.getY();
}

/**
 * @details Returns the width stored in mSize.
 */
uint16_t Area::getWidth()
{
	return mSize.getWidth();
}

/**
 * @details Returns the height stored in mSize.
 */
uint16_t Area::getHeight()
{
	return mSize.getHeight();
}

