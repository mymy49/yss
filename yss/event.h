/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_EVENT__H_
#define YSS_EVENT__H_

/**
 * @file event.h
 * @brief GUI pointer/touch event handling declarations.
 * @author Yoon-Ki Hong
 * @note Currently guarded out (`#if 0`) while GUI event handling is decoupled from core YSS.
 */

#if 0

#include <yss/Position.h>
#include <hal/PointerDevice.h>

/**
 * @namespace event
 * @brief Namespace containing touchscreen and pointer event queue helper functions.
 * @author Yoon-Ki Hong
 */
namespace event
{
	enum
	{
		TOUCH_DOWN = 0,             ///< Pointer pressed event.
		TOUCH_DRAG,                 ///< Pointer moved while pressed event.
		TOUCH_UP                    ///< Pointer released event.
	};

	/**
	 * @brief Initialize the pointer event queue subsystem.
	 * @author Yoon-Ki Hong
	 */
	void init(void);

	/**
	 * @brief Bind the active pointer input device.
	 * @param[in] dev Reference to the PointerDevice instance.
	 * @author Yoon-Ki Hong
	 */
	void setPointerDevice(PointerDevice &dev);

	/**
	 * @brief Enqueue a pointer event using explicit coordinates.
	 * @param[in] x Horizontal screen coordinate.
	 * @param[in] y Vertical screen coordinate.
	 * @param[in] event Event type code (`TOUCH_DOWN`, `TOUCH_DRAG`, or `TOUCH_UP`).
	 * @author Yoon-Ki Hong
	 */
	void add(uint16_t x, uint16_t y, uint8_t event);

	/**
	 * @brief Enqueue a pointer event using a Position object.
	 * @param[in] pos Screen coordinate of the event.
	 * @param[in] event Event type code (`TOUCH_DOWN`, `TOUCH_DRAG`, or `TOUCH_UP`).
	 * @author Yoon-Ki Hong
	 */
	void add(Position pos, uint8_t event);

	/**
	 * @brief Dispatch queued pointer events via the event trigger.
	 * @author Yoon-Ki Hong
	 */
	void trigger(void);

	/**
	 * @brief Discard all pending pointer events in the queue.
	 * @author Yoon-Ki Hong
	 */
	void flush(void);
};

#endif

#endif

