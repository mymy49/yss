/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <config.h>

#include <hal/PointerDevice.h>

/**
 * @details Initializes `mStep` to 0, sets `mTriggerId` to -1 (unregistered), and invokes
 *          `clearEvent()` to reset all latched event structs and flags.
 */
PointerDevice::PointerDevice(void)
{
	mStep = 0;
	mTriggerId = -1;

	// Initialize pointer event state to no-event.
	clearEvent();
}

/**
 * @details Acquires `mMutex`, records the press coordinates in `mDownEvent` only when no
 *          higher-stage drag or release event is currently pending, and runs `mTriggerId`
 *          if a valid trigger has been registered.
 * @see PointerDevice::getCurrentEvent(), PointerDevice::setTriggerId()
 */
void PointerDevice::pushDownEvent(int16_t x, int16_t y)
{
	mMutex.lock();

	// Only record a down event if no up or drag event is already pending.
	if(!upEnventFlag && !dragEnventFlag)
	{
		downEnventFlag = true;
		mDownEvent.x = x;
		mDownEvent.y = y;
	}

	// Wake the GUI event trigger if one is registered.
	if(mTriggerId > 0)
		trigger::run(mTriggerId);

	mMutex.unlock();
}

/**
 * @details Acquires `mMutex`, updates `mDragEvent` with the latest motion coordinates (so long
 *          as no release event is pending), and runs `mTriggerId` if registered.
 * @see PointerDevice::getCurrentEvent()
 */
void PointerDevice::pushDragEvent(int16_t x, int16_t y)
{
	mMutex.lock();

	// Queue a drag event only if an up event is not already pending.
	if(!upEnventFlag)
	{
		dragEnventFlag = true;
		mDragEvent.x = x;
		mDragEvent.y = y;
	}

	// Wake the GUI event trigger if one is registered.
	if(mTriggerId > 0)
		trigger::run(mTriggerId);

	mMutex.unlock();
}

/**
 * @details Acquires `mMutex`, latches the release coordinates in `mUpEvent` once until
 *          consumed by `getCurrentEvent()`, and runs `mTriggerId` if registered.
 * @see PointerDevice::getCurrentEvent()
 */
void PointerDevice::pushUpEvent(int16_t x, int16_t y)
{
	mMutex.lock();

	// Record the up event only once until it is consumed.
	if(!upEnventFlag)
	{
		upEnventFlag = true;
		mUpEvent.x = x;
		mUpEvent.y = y;
	}

	// Wake the GUI event trigger if one is registered.
	if(mTriggerId > 0)
		trigger::run(mTriggerId);

	mMutex.unlock();
}

/**
 * @details Acquires `mMutex`, clears all pending flags, zeroes coordinate fields, and assigns
 *          each latched event structure its fixed `eventType_t` tag.
 */
void PointerDevice::clearEvent(void)
{
	mMutex.lock();

	// Reset all event coordinates and pending flags.
	mNothingEvent.x = 0;
	mNothingEvent.y = 0;
	downEnventFlag = dragEnventFlag = upEnventFlag = false;

	// Initialize all event structures to zero coordinates.
	mUpEvent = mDragEvent = mDownEvent = mNothingEvent;

	// Assign each buffer its corresponding event type code.
	mNothingEvent.event = EVENT_NOTTING;
	mDownEvent.event = EVENT_TOUCH_DOWN;
	mDragEvent.event = EVENT_TOUCH_DRAG;
	mUpEvent.event = EVENT_TOUCH_UP;

	mMutex.unlock();
}

/**
 * @details Stores @p id into `mTriggerId` when @p id is positive.
 */
void PointerDevice::setTriggerId(triggerId_t id)
{
	// Store the trigger ID only if the provided ID is valid.
	if(id > 0)
	{
		mTriggerId = id;
	}
}

bool gPointerDevice; // Tracks whether a touch press is currently active (debug/status flag).

/**
 * @details Acquires `mMutex` and inspects pending flags in priority order (`Down`, `Drag`, `Up`).
 *          Clears the matched flag, updates `gPointerDevice` on Down/Up transitions, releases
 *          `mMutex`, and returns the event payload (or `mNothingEvent` if none are pending).
 * @see PointerDevice::pushDownEvent(), PointerDevice::pushDragEvent(), PointerDevice::pushUpEvent()
 */
PointerDevice::event_t PointerDevice::getCurrentEvent(void)
{
	mMutex.lock();
	// If no event has been queued, return the default no-event structure.
	if(!downEnventFlag && !dragEnventFlag && !upEnventFlag)
	{
		mMutex.unlock();
		return mNothingEvent;
	}

	// Return the highest-priority pending event and clear its flag.
	if(downEnventFlag)
	{
		downEnventFlag = false;
		gPointerDevice = true;
		mMutex.unlock();
		return mDownEvent;
	}
	else if(dragEnventFlag)
	{
		dragEnventFlag = false;
		mMutex.unlock();
		return mDragEvent;
	}
	else if(upEnventFlag)
	{
		upEnventFlag = false;
		gPointerDevice = false;
		mMutex.unlock();
		return mUpEvent;
	}
	else 
	{
		mMutex.unlock();
		return mNothingEvent;
	}
}

