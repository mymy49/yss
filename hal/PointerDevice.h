/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file PointerDevice.h
 * @brief Hardware Abstraction Layer (HAL) interface for pointing input devices.
 * @author Yoon-Ki Hong
 */

#ifndef	YSS_HAL_POINTER_DEVICE__H_
#define	YSS_HAL_POINTER_DEVICE__H_

#include <stdint.h>
#include <yss/scheduler.h>
#include <yss/Mutex.h>

/**
 * @class PointerDevice
 * @brief Hardware abstraction base class for pointing devices (touchscreens, mice, touchpads).
 * @author Yoon-Ki Hong
 * @note
 * Provides thread-safe event latching and scheduler trigger notifications for pointing input
 * devices. Derived touchscreen drivers push press (`pushDownEvent`), motion (`pushDragEvent`),
 * and release (`pushUpEvent`) events, while the GUI subsystem consumes them in priority order
 * (`Down > Drag > Up`) through `getCurrentEvent()`.
 */
class PointerDevice
{
public :
	/**
	 * @enum eventType_t
	 * @brief Enumeration of supported pointer touch event types.
	 * @author Yoon-Ki Hong
	 */
	typedef enum
	{
		EVENT_NOTTING = 0,  ///< No pointer event currently active.
		EVENT_TOUCH_DOWN,   ///< Touch screen press/down event.
		EVENT_TOUCH_DRAG,   ///< Touch drag/motion event.
		EVENT_TOUCH_UP      ///< Touch screen release/up event.
	}eventType_t;
	
	/**
	 * @struct event_t
	 * @brief Structure containing pointer coordinates and event type.
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		int16_t x;          ///< Horizontal (X) coordinate of the touch event.
		int16_t y;          ///< Vertical (Y) coordinate of the touch event.
		eventType_t event;  ///< Type of pointing event.
	}event_t;
	
	/**
	 * @brief Construct a PointerDevice initialized with empty event buffers and invalid trigger ID (`-1`).
	 * @author Yoon-Ki Hong
	 */
	PointerDevice(void);

	/**
	 * @brief Register a scheduler trigger ID to be run whenever a new pointer event is pushed.
	 * @param[in] id Positive trigger identifier used to wake the GUI event dispatcher.
	 * @note Non-positive IDs are ignored.
	 * @author Yoon-Ki Hong
	 */
	void setTriggerId(triggerId_t id);

	/**
	 * @brief Clear the registered system GUI trigger ID.
	 * @author Yoon-Ki Hong
	 */
	void clearTriggerId(void);

	/**
	 * @brief Reset all pending pointer event flags and zero internal event coordinates.
	 * @note Thread-safe (protected by internal `mMutex`).
	 * @author Yoon-Ki Hong
	 */
	void clearEvent(void);

	/**
	 * @brief Retrieve and consume the highest-priority pending touch event (`Down > Drag > Up`).
	 * @return Active `event_t` structure, or an event with `EVENT_NOTTING` if none is pending.
	 * @note Thread-safe (protected by internal `mMutex`).
	 * @author Yoon-Ki Hong
	 */
	event_t getCurrentEvent(void);
	
protected :
	/**
	 * @brief Latch a touch-down event at `(x, y)` and notify the registered trigger if set.
	 * @param[in] x Horizontal X coordinate of the press.
	 * @param[in] y Vertical Y coordinate of the press.
	 * @note Intended for derived touchscreen drivers; thread-safe.
	 * @author Yoon-Ki Hong
	 */
	void pushDownEvent(int16_t x, int16_t y);

	/**
	 * @brief Latch a touch-drag event at `(x, y)` and notify the registered trigger if set.
	 * @param[in] x Horizontal X coordinate of the motion.
	 * @param[in] y Vertical Y coordinate of the motion.
	 * @note Intended for derived touchscreen drivers; thread-safe.
	 * @author Yoon-Ki Hong
	 */
	void pushDragEvent(int16_t x, int16_t y);

	/**
	 * @brief Latch a touch-up event at `(x, y)` and notify the registered trigger if set.
	 * @param[in] x Horizontal X coordinate of the release.
	 * @param[in] y Vertical Y coordinate of the release.
	 * @note Intended for derived touchscreen drivers; thread-safe.
	 * @author Yoon-Ki Hong
	 */
	void pushUpEvent(int16_t x, int16_t y);

private :
	uint8_t mStep;                                              ///< Internal touch state step counter.
	event_t mDownEvent, mDragEvent, mUpEvent, mNothingEvent;    ///< Latched event payloads per event type.
	bool downEnventFlag, dragEnventFlag, upEnventFlag;          ///< Pending flags for Down, Drag, and Up events.
	triggerId_t mTriggerId;                                     ///< Associated GUI notification trigger ID (-1 if unset).
	Mutex mMutex;                                               ///< Mutex serializing event push and pop operations.
};

#endif

