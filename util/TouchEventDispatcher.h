/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file TouchEventDispatcher.h
 * @brief Region-based touch event hit-testing and callback dispatcher.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_UTIL_TOUCH_EVENT_DISPATCHER__H_
#define YSS_UTIL_TOUCH_EVENT_DISPATCHER__H_

#include <yss/Trigger.h>
#include <yss/Area.h>
#include <hal/PointerDevice.h>

/**
 * @class TouchEventDispatcher
 * @brief Maps rectangular screen `Area` regions to touch callbacks and dispatches `PointerDevice` events.
 * @author Yoon-Ki Hong
 * @note
 * Privately inherits from `Trigger` (`<yss/Trigger.h>`). When bound to a `PointerDevice` via
 * `setPointerDevice()`, the pointer device fires this dispatcher's trigger on touch input.
 * On `EVENT_TOUCH_DOWN`, registered areas are hit-tested in registration order; the matching
 * callback receives coordinates translated relative to that area's origin, and subsequent
 * `EVENT_TOUCH_DRAG` and `EVENT_TOUCH_UP` events are routed to the same selected region.
 */
class TouchEventDispatcher : private Trigger
{
public :
	/**
	 * @brief Construct a TouchEventDispatcher with a fixed region capacity and trigger stack size.
	 * @param[in] depth Maximum number of touchable `Area` entries that can be registered.
	 * @param[in] stackSize Stack size in bytes for the internal `Trigger` task.
	 * @author Yoon-Ki Hong
	 */
	TouchEventDispatcher(uint32_t depth, uint32_t stackSize);

	/**
	 * @brief Destroy the TouchEventDispatcher and free its internal region map array.
	 * @author Yoon-Ki Hong
	 */
	~TouchEventDispatcher();

	/**
	 * @brief Register a touchable rectangular region and its associated event callback.
	 * @param[in] area Screen bounding box in global display coordinates.
	 * @param[in] callback Callback invoked with local (area-relative) `PointerDevice::event_t`.
	 * @return `error_t::ERROR_NONE` on success, or `error_t::INDEX_OVER` if `depth` is reached.
	 * @author Yoon-Ki Hong
	 */
	error_t add(Area area, void (*callback)(PointerDevice::event_t));

	/**
	 * @brief Bind a `PointerDevice` source and register this dispatcher's trigger ID on it.
	 * @param[in,out] dev Reference to the `PointerDevice` instance supplying touch events.
	 * @author Yoon-Ki Hong
	 */
	void setPointerDevice(PointerDevice &dev);

	/**
	 * @brief Remove all registered touch regions and flush any pending pointer events.
	 * @author Yoon-Ki Hong
	 */
	void clear();

private :
	/**
	 * @struct eventMap_t
	 * @brief Associates a screen `Area` with its touch event callback function.
	 * @author Yoon-Ki Hong
	 */
	struct eventMap_t
	{
		Area area;                                ///< Global screen bounding box for hit-testing.
		void (*callback)(PointerDevice::event_t); ///< Callback invoked when events match `area`.
	};

	eventMap_t *mEventMap;      ///< Dynamically allocated array of registered area-callback pairs.
	uint32_t mDepth;            ///< Maximum capacity of `mEventMap`.
	uint32_t mCount;            ///< Current number of registered entries in `mEventMap`.
	int32_t mSelectedIndex;     ///< Index of the region captured on `EVENT_TOUCH_DOWN` (`-1` if none).
	PointerDevice *mPointerDev; ///< Bound `PointerDevice` supplying touch events.

	/**
	 * @brief Internal `Trigger` override that polls and routes events until `EVENT_TOUCH_UP`.
	 * @author Yoon-Ki Hong
	 */
	void trigger() override;
};

#endif

