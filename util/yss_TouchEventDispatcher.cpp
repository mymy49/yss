// Implementation of TouchEventDispatcher region hit-testing and event routing.

#include <util/TouchEventDispatcher.h>
#include <yss/debug.h>

/**
 * @details Allocates the `eventMap_t` array of length @p depth, initializes counters and
 *          selection state, and activates the inherited `Trigger` with @p stackSize bytes.
 */
TouchEventDispatcher::TouchEventDispatcher(uint32_t depth, uint32_t stackSize)
{
	mDepth = depth;
	mEventMap = new eventMap_t[depth];
	mCount = 0;
	mPointerDev = nullptr;
	mSelectedIndex = -1;

	// Activate the internal trigger that will be fired by the bound PointerDevice.
	activateTrigger(stackSize);
}

/**
 * @details Frees the dynamically allocated `mEventMap` array.
 * @bug Does not clear the trigger ID on `mPointerDev` or call `deactivateTriger()` before
 *      freeing `mEventMap`.
 */
TouchEventDispatcher::~TouchEventDispatcher()
{
	delete[] mEventMap;
}

/**
 * @details Appends an `(area, callback)` entry to `mEventMap` if `mCount < mDepth`;
 *          otherwise returns `error_t::INDEX_OVER`.
 * @see TouchEventDispatcher::clear(), TouchEventDispatcher::trigger()
 */
error_t TouchEventDispatcher::add(Area area, void (*callback)(PointerDevice::event_t))
{
	if(mCount < mDepth)
	{
		mEventMap[mCount].area = area;
		mEventMap[mCount++].callback = callback;
		return error_t::ERROR_NONE;
	}
	else
		return error_t::INDEX_OVER;
}

/**
 * @details Registers this dispatcher's trigger ID on @p dev via `PointerDevice::setTriggerId()`
 *          and stores `&dev` in `mPointerDev`.
 * @see PointerDevice::setTriggerId()
 */
void TouchEventDispatcher::setPointerDevice(PointerDevice &dev)
{
	dev.setTriggerId(getTriggerId());
	mPointerDev = &dev;
}

/**
 * @details Runs inside the `Trigger` context for a complete touch gesture (down -> drag* -> up):
 *          - Exits immediately if no regions are registered (`mCount == 0`).
 *          - Loops polling `mPointerDev->getCurrentEvent()`, yielding on `EVENT_NOTTING`.
 *          - On `EVENT_TOUCH_DOWN`, scans `mEventMap` for the first `Area` containing `(x, y)`,
 *            converts coordinates to area-relative offsets, invokes the callback, and latches
 *            `mSelectedIndex`.
 *          - On `EVENT_TOUCH_DRAG`, forwards area-relative coordinates to the latched callback.
 *          - On `EVENT_TOUCH_UP`, forwards the final area-relative coordinates and returns,
 *            placing the trigger back into dormant state until the next touch gesture.
 * @bug Dereferences `mPointerDev` without checking for `nullptr` if triggered before
 *      `setPointerDevice()` is called.
 * @see PointerDevice::getCurrentEvent(), TouchEventDispatcher::add()
 */
void TouchEventDispatcher::trigger()
{
	PointerDevice::event_t event;
	Area area;

	if(mCount == 0)
		return;

	while(1)
	{
		// Poll the next prioritized event from the bound pointer device.
		event = mPointerDev->getCurrentEvent();
		
		switch(event.event)
		{
		case PointerDevice::EVENT_NOTTING :
			// Yield while awaiting the next touch sample in the current gesture.
			thread::yield();
			break;

		case PointerDevice::EVENT_TOUCH_UP :
			// Deliver final release event in area-local coordinates, then exit the trigger.
			if(mSelectedIndex >= 0)
			{
				area = mEventMap[mSelectedIndex].area;
				event.x -= area.getX();
				event.y -= area.getY();
				mEventMap[mSelectedIndex].callback(event);			
			}
			return;
		
		case PointerDevice::EVENT_TOUCH_DOWN :
			// Reset active capture and hit-test all registered areas in order.
			mSelectedIndex = -1;

			for(uint32_t i = 0; i < mCount; i++)
			{
				area = mEventMap[i].area;
				if(	area.getX() <= event.x && event.x <= area.getRightBound() &&
					area.getY() <= event.y && event.y <= area.getBotBound())
				{
					// Translate global touch coordinates into the matched area's local frame.
					event.x -= area.getX();
					event.y -= area.getY();
					mEventMap[i].callback(event);
					mSelectedIndex = i;
					break;
				}
			}
			break;

		case PointerDevice::EVENT_TOUCH_DRAG :
			// Route drag updates to the region captured during EVENT_TOUCH_DOWN.
			if(mSelectedIndex >= 0)
			{
				area = mEventMap[mSelectedIndex].area;
				event.x -= area.getX();
				event.y -= area.getY();
				mEventMap[mSelectedIndex].callback(event);
			}
			break;
		}
	}
}

/**
 * @details Resets `mCount` to 0, clears `mSelectedIndex` to -1, and flushes pending events on
 *          `mPointerDev` if bound.
 */
void TouchEventDispatcher::clear()
{
	mCount = 0;
	mSelectedIndex = -1;
	if(mPointerDev != nullptr)
		mPointerDev->clearEvent();
}

