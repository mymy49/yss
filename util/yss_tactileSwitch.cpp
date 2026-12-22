/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/mcu.h>

#if !defined(__MCU_SMALL_SRAM_NO_SCHEDULE) && !defined(ERROR_MCU_NOT_ABLE)


#include <config.h>
#include <util/tactileSwitch.h>
#include <util/runtime.h>
#include <yss/scheduler.h>
#include <stdint.h>

// Internal per-key state container managing one polling thread and its bound switch action.
class TactileSwitch
{
	bool (*mTrigger[2])(void);          // Switch state polling predicate(s).
	bool *mPushFlag, mCycleFlag;        // Target boolean flag pointer and wrap-around mode flag.
	void (*mHandler)(void);             // User callback function pointer.
	int32_t mThreadId;                  // Scheduler thread ID monitoring this switch (0 when idle).
	int32_t *mInt, mIntMax, mIntMin;    // Target counter pointer and inclusive [min, max] limits.
	uint32_t mDeadtime, mRepeatDelayTime; // Debounce dead-time and repeat interval in milliseconds.
	uint32_t mAcceptTime;               // Hold duration in milliseconds before auto-repeat starts.

  public:
	TactileSwitch(void);
	bool setPush(bool (*trigger)(void), void (*handler)(void));
	bool setPushWithRepeat(bool (*trigger)(void), void (*handler)(void), uint32_t repeatDelay);
	bool setPush(bool (*trigger)(void), bool &flag);
	bool setRelease(bool (*trigger)(void), bool &flag);
	bool setCountUp(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max);
	bool setCountUpWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, uint32_t acceptTime, uint32_t repeatDelay);
	bool setCountDown(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max);
	bool setCountDownWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, uint32_t acceptTime, uint32_t repeatDelay);
	void reset(void);
	~TactileSwitch(void);
	bool isDetect(void);
	void waitWhileDeadtime(void);
	void delayForRepeatTime(void);
	void handle(void);
	void setFlag(void);
	void countup(void);
	void countdown(void);
	void setCycle(bool en);
	uint32_t getAcceptTime(void);
	uint32_t getDeadTime(void);
	void setDeadTime(uint32_t time);
};

// Fixed-size pool of tactile switch slots sized by NUM_OF_YSS_KEY in config.h.
static TactileSwitch gKey[NUM_OF_YSS_KEY];

namespace tactileSwitch
{
uint8_t gHandlerCnt; // Number of currently registered tactile switch handlers.

/**
 * @details Resets all registered `TactileSwitch` instances (stopping their polling threads)
 *          and zeroes `gHandlerCnt`.
 */
void clear(void)
{
	for (int32_t  i = 0; i < gHandlerCnt; i++)
		gKey[i].reset();
	gHandlerCnt = 0;
}

/**
 * @details Allocates the next free slot in `gKey`, configures a debounced push callback via
 *          `TactileSwitch::setPush()`, and applies @p deadTime on success.
 * @see TactileSwitch::setPush()
 */
bool addPushHandler(bool (*trigger)(void), void (*handler)(void), int32_t  deadTime)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	if (gKey[gHandlerCnt].setPush(trigger, handler))
	{
		gKey[gHandlerCnt++].setDeadTime(deadTime);
		return true;
	}
	else
		return false;
}

/**
 * @details Allocates the next free slot in `gKey`, configures a debounced push flag handler
 *          via `TactileSwitch::setPush()`, and applies @p deadTime on success.
 * @see TactileSwitch::setPush()
 */
bool addPushHandler(bool (*trigger)(void), bool &flag, int32_t  deadTime)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	if (gKey[gHandlerCnt].setPush(trigger, flag))
	{
		gKey[gHandlerCnt++].setDeadTime(deadTime);
		return true;
	}
	else
		return false;
}

/**
 * @details Allocates the next free slot in `gKey` and configures a debounced release flag
 *          handler via `TactileSwitch::setRelease()`.
 * @see TactileSwitch::setRelease()
 */
bool addReleaseHandler(bool (*trigger)(void), bool &flag)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	if (gKey[gHandlerCnt].setRelease(trigger, flag))
	{
		gHandlerCnt++;
		return true;
	}
	else
		return false;
}

/**
 * @details Configures the next slot in `gKey` with a repeating push callback handler.
 * @bug Increments `gHandlerCnt` unconditionally even if `setPushWithRepeat()` returns `false`.
 * @see TactileSwitch::setPushWithRepeat()
 */
bool addHandlerWithRepeat(bool (*trigger)(void), void (*handler)(void), uint32_t repeatDelay)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	return gKey[gHandlerCnt++].setPushWithRepeat(trigger, handler, repeatDelay);
}

/**
 * @details Configures the next slot in `gKey` with a single-step count-up handler and cycle mode.
 * @bug Increments `gHandlerCnt` unconditionally even if `setCountUp()` returns `false`.
 * @see TactileSwitch::setCountUp()
 */
bool addCountUpHandler(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	gKey[gHandlerCnt].setCycle(cycle);
	return gKey[gHandlerCnt++].setCountUp(trigger, num, min, max);
}

/**
 * @details Configures the next slot in `gKey` with an auto-repeating count-up handler.
 * @bug Increments `gHandlerCnt` unconditionally even if `setCountUpWithRepeat()` returns `false`.
 * @see TactileSwitch::setCountUpWithRepeat()
 */
bool addCountUpHandlerWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle, uint32_t acceptDelay, uint32_t repeatDelay)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	gKey[gHandlerCnt].setCycle(cycle);
	return gKey[gHandlerCnt++].setCountUpWithRepeat(trigger, num, min, max, acceptDelay, repeatDelay);
}

/**
 * @details Configures the next slot in `gKey` with a single-step count-down handler and cycle mode.
 * @bug Increments `gHandlerCnt` unconditionally even if `setCountDown()` returns `false`.
 * @see TactileSwitch::setCountDown()
 */
bool addCountDownHandler(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	gKey[gHandlerCnt].setCycle(cycle);
	return gKey[gHandlerCnt++].setCountDown(trigger, num, min, max);
}

/**
 * @details Configures the next slot in `gKey` with an auto-repeating count-down handler.
 * @bug Increments `gHandlerCnt` unconditionally even if `setCountDownWithRepeat()` returns `false`.
 * @see TactileSwitch::setCountDownWithRepeat()
 */
bool addCountDownHandlerWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, bool cycle, uint32_t acceptDelay, uint32_t repeatDelay)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wtype-limits"	
	if (gHandlerCnt >= NUM_OF_YSS_KEY)
		return false;
#pragma GCC diagnostic pop

	gKey[gHandlerCnt].setCycle(cycle);
	return gKey[gHandlerCnt++].setCountDownWithRepeat(trigger, num, min, max, acceptDelay, repeatDelay);
}
}

static void thread_handlerPush(void *arg);
static void thread_handlerPushWithRepeat(void *arg);
static void thread_handlerPushUsingBoolFlag(void *arg);
static void thread_handlerReleaseUsingBoolFlag(void *arg);
static void thread_handlerCountUp(void *arg);
static void thread_handlerCountUpWithRepeat(void *arg);
static void thread_handlerCountDown(void *arg);
static void thread_handlerCountDownWithRepeat(void *arg);

/**
 * @details Initializes `mThreadId` to 0 and calls `reset()` to set default timing and null callbacks.
 */
TactileSwitch::TactileSwitch(void)
{
	mThreadId = 0;
	reset();
}

/**
 * @details Stops and removes the polling thread if one is currently active.
 */
TactileSwitch::~TactileSwitch(void)
{
	if (mThreadId)
		thread::remove(mThreadId);
}

/**
 * @details Removes any active polling thread and resets trigger/handler pointers and default
 *          50 ms debounce and repeat intervals.
 */
void TactileSwitch::reset(void)
{
	if (mThreadId)
	{
		thread::remove(mThreadId);
		mThreadId = 0;
	}

	mTrigger[0] = 0;
	mTrigger[1] = 0;
	mHandler = 0;
	mDeadtime = 50;
	mRepeatDelayTime = 50;
}

/**
 * @details Validates non-null @p trigger and @p handler and spawns `thread_handlerPush` (512 B stack).
 */
bool TactileSwitch::setPush(bool (*trigger)(void), void (*handler)(void))
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	if (handler)
		mHandler = handler;
	else
		return false;

	mThreadId = thread::add(thread_handlerPush, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Validates @p trigger and @p handler, stores @p repeatDelay, and spawns `thread_handlerPushWithRepeat`.
 */
bool TactileSwitch::setPushWithRepeat(bool (*trigger)(void), void (*handler)(void), uint32_t repeatDelay)
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	if (handler)
		mHandler = handler;
	else
		return false;

	mRepeatDelayTime = repeatDelay;
	mThreadId = thread::add(thread_handlerPushWithRepeat, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Validates @p trigger, binds `mPushFlag` to @p flag, and spawns `thread_handlerPushUsingBoolFlag`.
 */
bool TactileSwitch::setPush(bool (*trigger)(void), bool &flag)
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	mPushFlag = &flag;
	mThreadId = thread::add(thread_handlerPushUsingBoolFlag, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Validates @p trigger, binds `mPushFlag` to @p flag, and spawns `thread_handlerReleaseUsingBoolFlag`.
 */
bool TactileSwitch::setRelease(bool (*trigger)(void), bool &flag)
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	mPushFlag = &flag;
	mThreadId = thread::add(thread_handlerReleaseUsingBoolFlag, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Validates @p trigger, binds counter target and bounds, and spawns `thread_handlerCountUp`.
 */
bool TactileSwitch::setCountUp(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max)
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	mInt = &num;
	mIntMin = min;
	mIntMax = max;
	mThreadId = thread::add(thread_handlerCountUp, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Validates @p trigger, configures counter bounds and repeat timing, and spawns `thread_handlerCountUpWithRepeat`.
 */
bool TactileSwitch::setCountUpWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, uint32_t acceptDelay, uint32_t repeatDelay)
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	mInt = &num;
	mIntMin = min;
	mIntMax = max;
	mRepeatDelayTime = repeatDelay;
	mAcceptTime = acceptDelay;
	mThreadId = thread::add(thread_handlerCountUpWithRepeat, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Validates @p trigger, binds counter target and bounds, and spawns `thread_handlerCountDown`.
 */
bool TactileSwitch::setCountDown(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max)
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	mInt = &num;
	mIntMin = min;
	mIntMax = max;
	mThreadId = thread::add(thread_handlerCountDown, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Validates @p trigger, configures counter bounds and repeat timing, and spawns `thread_handlerCountDownWithRepeat`.
 */
bool TactileSwitch::setCountDownWithRepeat(bool (*trigger)(void), int32_t &num, int32_t  min, int32_t  max, uint32_t acceptDelay, uint32_t repeatDelay)
{
	if (trigger)
		mTrigger[0] = trigger;
	else
		return false;

	mInt = &num;
	mIntMin = min;
	mIntMax = max;
	mRepeatDelayTime = repeatDelay;
	mAcceptTime = acceptDelay;
	mThreadId = thread::add(thread_handlerCountDownWithRepeat, this, 512);

	if (mThreadId < 0)
		return false;
	else
		return true;
}

/**
 * @details Delays the calling worker thread for `mRepeatDelayTime` milliseconds when non-zero.
 */
void TactileSwitch::delayForRepeatTime(void)
{
	if (mRepeatDelayTime)
		thread::delay(mRepeatDelayTime);
}

/**
 * @details Invokes the registered switch-state polling predicate `mTrigger[0]()`.
 */
bool TactileSwitch::isDetect(void)
{
	return mTrigger[0]();
}

/**
 * @details Delays the calling worker thread for `mDeadtime` milliseconds when positive.
 */
void TactileSwitch::waitWhileDeadtime(void)
{
	if (mDeadtime > 0)
		thread::delay(mDeadtime);
}

/**
 * @details Invokes the registered user callback `mHandler()`.
 */
void TactileSwitch::handle(void)
{
	mHandler();
}

/**
 * @details Sets whether counter operations wrap around (`true`) or saturate (`false`).
 */
void TactileSwitch::setCycle(bool en)
{
	mCycleFlag = en;
}

/**
 * @details Sets `*mPushFlag = true` when `mPushFlag` is non-null.
 */
void TactileSwitch::setFlag(void)
{
	if (mPushFlag)
		*mPushFlag = true;
}

/**
 * @details Increments `*mInt` by 1, wrapping to `mIntMin` past `mIntMax` if `mCycleFlag` is
 *          enabled or saturating at `mIntMax` otherwise.
 */
void TactileSwitch::countup(void)
{
	if (mCycleFlag)
	{
		*mInt += 1;
		if (*mInt > mIntMax)
			*mInt = mIntMin;
	}
	else
	{
		if (*mInt < mIntMax)
			*mInt += 1;
	}
}

/**
 * @details Decrements `*mInt` by 1, wrapping to `mIntMax` below `mIntMin` if `mCycleFlag` is
 *          enabled or saturating at `mIntMin` otherwise.
 */
void TactileSwitch::countdown(void)
{
	if (mCycleFlag)
	{
		*mInt -= 1;
		if (*mInt < mIntMin)
			*mInt = mIntMax;
	}
	else
	{
		if (*mInt > mIntMin)
			*mInt -= 1;
	}
}

/**
 * @details Returns the configured hold duration (`mAcceptTime`) in milliseconds.
 */
uint32_t TactileSwitch::getAcceptTime(void)
{
	return mAcceptTime;
}

/**
 * @details Returns the configured debounce dead-time (`mDeadtime`) in milliseconds.
 */
uint32_t TactileSwitch::getDeadTime(void)
{
	return mDeadtime;
}

/**
 * @details Updates the debounce dead-time (`mDeadtime`) in milliseconds.
 */
void TactileSwitch::setDeadTime(uint32_t time)
{
	mDeadtime = time;
}

/**
 * @details Polling worker thread for single-shot push callbacks. Waits for initial release,
 *          detects a press lasting at least `getDeadTime()` ms without bounce, invokes `handle()`,
 *          and waits for full release before re-arming.
 */
static void thread_handlerPush(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint64_t detectTime;

	// Wait until the switch is initially released before monitoring.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for switch press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Confirm the press persists continuously across the debounce dead-time.
		detectTime = runtime::getMsec() + key->getDeadTime();

		while (detectTime >= runtime::getMsec())
		{
			thread::yield();
			if (key->isDetect() == false)
				goto start;
		}

		// Fire user push callback once and wait until the switch is released.
		key->handle();

		while (key->isDetect() == true)
			thread::yield();
	}
}

/**
 * @details Polling worker thread for auto-repeating push callbacks. Debounces the initial
 *          press across `getDeadTime()` ms, then repeatedly calls `handle()` every
 *          `delayForRepeatTime()` ms while the switch remains pressed.
 */
static void thread_handlerPushWithRepeat(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint64_t detectTime;

	// Wait for initial release.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Verify press stability across the debounce window.
		detectTime = runtime::getMsec() + key->getDeadTime();

		while (detectTime >= runtime::getMsec())
		{
			thread::yield();
			if (key->isDetect() == false)
				goto start;
		}

		// Invoke callback repeatedly at the configured repeat interval while held.
		while (key->isDetect())
		{
			key->handle();
			key->delayForRepeatTime();
		}
	}
}

/**
 * @details Polling worker thread that sets the bound boolean flag on each debounced press
 *          and waits for switch release before re-arming.
 */
static void thread_handlerPushUsingBoolFlag(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint64_t detectTime;

	// Wait for initial release.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Debounce across dead-time.
		detectTime = runtime::getMsec() + key->getDeadTime();

		while (detectTime >= runtime::getMsec())
		{
			thread::yield();
			if (key->isDetect() == false)
				goto start;
		}

		// Latch boolean push flag and wait for release.
		key->setFlag();

		while (key->isDetect() == true)
			thread::yield();
	}
}

/**
 * @details Polling worker thread that waits for a debounced press followed by full release,
 *          then sets the bound boolean flag to `true`.
 */
static void thread_handlerReleaseUsingBoolFlag(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint64_t detectTime;

	// Wait for initial release.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Confirm valid press across debounce dead-time.
		detectTime = runtime::getMsec() + key->getDeadTime();

		while (detectTime >= runtime::getMsec())
		{
			thread::yield();
			if (key->isDetect() == false)
				goto start;
		}

		// Wait until the switch is released, then latch the boolean flag.
		while (key->isDetect() == true)
			thread::yield();

		key->setFlag();
	}
}

/**
 * @details Polling worker thread that increments the bound counter once per debounced press
 *          and waits for release before re-arming.
 */
static void thread_handlerCountUp(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint64_t detectTime;

	// Wait for initial release.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Debounce across dead-time.
		detectTime = runtime::getMsec() + key->getDeadTime();

		while (detectTime >= runtime::getMsec())
		{
			thread::yield();
			if (key->isDetect() == false)
				goto start;
		}

		// Perform single increment and wait for release.
		key->countup();

		while (key->isDetect() == true)
			thread::yield();
	}
}

/**
 * @details Polling worker thread for auto-repeating count-up. A short press longer than
 *          `deadTime` increments once on release; holding past `acceptTime` enters continuous
 *          `countup()` increments spaced by `delayForRepeatTime()`.
 */
static void thread_handlerCountUpWithRepeat(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint32_t acceptTime = key->getAcceptTime(), deadTime = key->getDeadTime();
	uint64_t time, start;

	// Wait for initial release.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Measure hold duration up to acceptTime; trigger a single step if released after deadTime.
		start = runtime::getMsec();
		do
		{
			thread::yield();
			time = runtime::getMsec();
			if (key->isDetect() == false)
			{
				if (time > start + (uint64_t)deadTime)
					key->countup();
				goto start;
			}
		} while (start + (uint64_t)acceptTime > time);

		// Held past acceptTime: repeatedly increment while switch remains pressed.
		while (key->isDetect())
		{
			key->countup();
			key->delayForRepeatTime();
		}
	}
}

/**
 * @details Polling worker thread that decrements the bound counter once per debounced press
 *          and waits for release before re-arming.
 */
static void thread_handlerCountDown(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint64_t detectTime;

	// Wait for initial release.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Debounce across dead-time.
		detectTime = runtime::getMsec() + key->getDeadTime();

		while (detectTime >= runtime::getMsec())
		{
			thread::yield();
			if (key->isDetect() == false)
				goto start;
		}

		// Perform single decrement and wait for release.
		key->countdown();

		while (key->isDetect() == true)
			thread::yield();
	}
}

/**
 * @details Polling worker thread for auto-repeating count-down. A short press longer than
 *          `deadTime` decrements once on release; holding past `acceptTime` enters continuous
 *          `countdown()` decrements spaced by `delayForRepeatTime()`.
 */
static void thread_handlerCountDownWithRepeat(void *arg)
{
	TactileSwitch *key = (TactileSwitch *)arg;
	uint32_t acceptTime = key->getAcceptTime(), deadTime = key->getDeadTime();
	uint64_t time, start;

	// Wait for initial release.
	while (key->isDetect())
		thread::yield();

	while (1)
	{
	start:
		// Wait for press edge.
		while (key->isDetect() == false)
			thread::yield();

		// Measure hold duration up to acceptTime; trigger a single step if released after deadTime.
		start = runtime::getMsec();
		do
		{
			thread::yield();
			time = runtime::getMsec();
			if (key->isDetect() == false)
			{
				if (time > start + (uint64_t)deadTime)
					key->countdown();
				goto start;
			}
		} while (start + (uint64_t)acceptTime > time);

		// Held past acceptTime: repeatedly decrement while switch remains pressed.
		while (key->isDetect())
		{
			key->countdown();
			key->delayForRepeatTime();
		}
	}
}

#endif