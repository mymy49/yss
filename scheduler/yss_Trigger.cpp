/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <yss/Trigger.h>

#pragma GCC optimize("O1")

/**
 * @details Internal static adapter passed to trigger::add() as the entry function.
 *          It casts the opaque @p var pointer back to a Trigger* and invokes its virtual
 *          trigger() method once. The function intentionally does not loop; upon return,
 *          execution jumps to trigger::disable() (preloaded into the exception frame's LR),
 *          keeping the trigger dormant until the next trigger::run() call.
 * @see Trigger::activateTrigger(), Trigger::trigger()
 */
static void thread_thread(void *var)
{
	// Cast the opaque scheduler argument back to the owning Trigger instance.
	Trigger *obj = (Trigger*)var;
	
	// Invoke the derived class's one-shot trigger action.
	obj->trigger();
}

/**
 * @details Initializes mId to 0 (invalid / inactive) so activateTrigger() can tell that
 *          the trigger has not yet been registered with the scheduler.
 */
Trigger::Trigger(void)
{
	// Mark the trigger ID as inactive until activateTrigger() registers it.
	mId = 0;
}

/**
 * @details Registers the trigger task with the scheduler via trigger::add(), passing
 *          thread_thread() and @c this. Registration is skipped if mId is already non-zero.
 *          The trigger's stack is allocated, but execution remains dormant until
 *          runTrigger() is invoked.
 * @see trigger::add(), Trigger::runTrigger(), Trigger::deactivateTriger()
 */
error_t Trigger::activateTrigger(uint32_t stackSize)
{
	// Register the trigger only if it has not been previously activated.
	if(mId == 0)
		mId = trigger::add(thread_thread, this, stackSize);

	// A non-positive ID indicates that no scheduler slot was available or
	// stack allocation failed.
	if(mId <= 0)
		return error_t::FAILED_TRIGGER_ADDING;
	else
		return error_t::ERROR_NONE;
}

/**
 * @details Removes the trigger from the scheduler via trigger::remove() when mId is
 *          positive, freeing its scheduler slot and stack memory, and resets mId to 0
 *          so activateTrigger() can register it again later.
 * @see trigger::remove(), Trigger::activateTrigger()
 */
void Trigger::deactivateTriger(void)
{
	// Only attempt removal if the trigger was previously registered.
	if(mId > 0)
	{
		trigger::remove(mId);
		mId = 0; // Invalidate the ID to mark the trigger as inactive.
	}
}

/**
 * @details Enqueues this trigger for one-shot execution via trigger::run() if it has
 *          been activated (mId > 0). Ignored safely if the trigger is inactive.
 * @see trigger::run(), Trigger::activateTrigger()
 */
void Trigger::runTrigger(void)
{
	// Only schedule execution if the trigger is currently active.
	if(mId > 0)
		trigger::run(mId);
}

/**
 * @details Returns the raw trigger ID assigned by trigger::add(), or 0 if inactive.
 * @see Trigger::activateTrigger()
 */
triggerId_t Trigger::getTriggerId(void)
{
	return mId;
}

