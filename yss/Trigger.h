/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Trigger.h
 * @brief Trigger base class for scheduler-managed one-shot execution.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_TRIGGER_CLASS__H_
#define YSS_TRIGGER_CLASS__H_

#include "scheduler.h"
#include <yss/error.h>

/**
 * @class Trigger
 * @brief Abstract base class encapsulating a scheduler-managed one-shot trigger task.
 * @author Yoon-Ki Hong
 * @note
 * Derived classes override `trigger()` to implement a one-shot action that runs in its own
 * thread context whenever `runTrigger()` is called (including from an ISR). The trigger
 * must first be registered with `activateTrigger()` and can be released with `deactivateTriger()`.
 * After each execution of `trigger()` finishes, the task automatically returns to a dormant state.
 */
class Trigger
{
public:
	/**
	 * @brief Construct a new Trigger object in the inactive state (`mId = 0`).
	 * @author Yoon-Ki Hong
	 */
	Trigger(void);
	
	/**
	 * @brief One-shot trigger action implemented by derived classes.
	 * @note Executed once per `runTrigger()` invocation in thread context; automatically
	 *       returns to the dormant state upon completion.
	 * @author Yoon-Ki Hong
	 */
	virtual void trigger(void) = 0;

	/**
	 * @brief Register and allocate stack resources for this trigger in the scheduler.
	 * @param[in] stackSize Stack size to allocate for the trigger, in bytes (default: 512).
	 * @return `error_t::ERROR_NONE` on success, or `error_t::FAILED_TRIGGER_ADDING` on failure.
	 * @note The trigger remains dormant until `runTrigger()` is invoked. Calling this method
	 *       when already active is a safe no-op.
	 * @author Yoon-Ki Hong
	 */
	error_t activateTrigger(uint32_t stackSize = 512);

	/**
	 * @brief Deactivate the trigger and release its scheduler slot and stack memory.
	 * @post Resets `mId` to 0 so `activateTrigger()` can re-register it later.
	 * @note Safe to call if the trigger was never activated.
	 * @author Yoon-Ki Hong
	 */
	void deactivateTriger(void);

	/**
	 * @brief Schedule the trigger for a single execution.
	 * @pre `activateTrigger()` must have succeeded prior to calling this method.
	 * @note Safe to call from both thread and ISR contexts. Ignored if inactive or already running.
	 * @author Yoon-Ki Hong
	 */
	void runTrigger(void);

	/**
	 * @brief Retrieve the scheduler-assigned trigger identifier.
	 * @return Positive trigger ID if active, 0 if inactive, or a negative value if activation failed.
	 * @author Yoon-Ki Hong
	 */
	triggerId_t getTriggerId(void);

private:
	triggerId_t mId; ///< Scheduler trigger identifier (0 when inactive).
};

#endif