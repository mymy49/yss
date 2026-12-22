/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_SYSTEM__H_
#define YSS_SYSTEM__H_

#include <instance.h>
#include "yss/scheduler.h"
#include "yss/scheduler.h"
#include "yss/Trigger.h"
#include <yss/hmalloc.h>
#include "drv/mcu.h"
#include <config.h>

#define YSS_VERSION		2404

/**
 * @file yss.h
 * @brief Core system initialization and top-level helper declarations for YSS OS.
 * @author Yoon-Ki Hong
 * @note
 * ### Context-Switching Functions
 * 1. `thread::yield()` explicitly triggers a context switch.
 * 2. Peripheral data transfer functions (SPI, I2C, I2S, etc.) invoke `thread::yield()` while waiting for completion.
 * 3. `Mutex::lock()` and `Mutex::unlock()` may invoke `thread::yield()` while contending for ownership.
 * 4. Other system APIs may periodically yield during internal wait loops.
 *
 * ### ISR (Interrupt Service Routine) vs. Callback
 * 1. **ISR**:
 *    - Invoked directly by the hardware interrupt vector table.
 *    - Executes on the Main Stack Pointer (MSP); keep local stack usage minimal.
 * 2. **Callback**:
 *    - Invoked in normal thread context on the active thread's Process Stack Pointer (PSP).
 *    - Context-switching APIs may be safely called inside callbacks within the thread's stack budget.
 * @warning Do NOT call functions that trigger a context switch (mutex locks, delays, or blocking transfers) inside an ISR.
 */

class TftLcdDriver;
class Dma;
class Size;
class Position;
class Area;
class PointerDevice;

/**
 * @brief Initializes and starts the YSS OS scheduler, mutex subsystem, DMA, and system interrupts.
 * @pre System clocks and board-level hardware initialization should be configured before calling this function.
 * @post Scheduler ticks and core OS services are active.
 * @author Yoon-Ki Hong
 */
void initializeYss(void);

namespace yss 
{
	/**
	 * @brief Registers the primary TFT LCD driver instance used by the system.
	 * @param[in] lcd Reference to the TFT LCD driver instance.
	 * @author Yoon-Ki Hong
	 */
	void setSystemTftLcd(TftLcdDriver &lcd);

	/**
	 * @brief Returns the resolution of the registered system TFT LCD.
	 * @return Screen dimensions (width and height) of the registered TFT LCD.
	 * @author Yoon-Ki Hong
	 */
	Size getSystemTftLcdSize(void);

#if USE_GUI
	/**
	 * @brief Returns a pointer to the registered system TFT LCD driver.
	 * @return Pointer to the registered TFT LCD driver, or `nullptr` if none has been registered.
	 * @author Yoon-Ki Hong
	 */
	TftLcdDriver* getSystemTftLcd(void);

	/**
	 * @brief Draws a bitmap image onto a GUI Frame at the specified position.
	 * @param[in] obj Pointer to the destination Frame.
	 * @param[in] pos Top-left destination coordinate where the bitmap will be drawn.
	 * @param[in] bitmap Source bitmap graphics descriptor.
	 * @author Yoon-Ki Hong
	 */
	void drawBitmap(Frame *obj, Position pos, const bitmap_t bitmap);

	/**
	 * @brief Draws a cropped region of a bitmap image onto a GUI Frame.
	 * @param[in] obj Pointer to the destination Frame.
	 * @param[in] rect Destination rectangular region on the Frame.
	 * @param[in] bitmapPos Starting source offset within the bitmap.
	 * @param[in] bitmap Source bitmap graphics descriptor.
	 * @author Yoon-Ki Hong
	 */
	void drawBitmap(Frame *obj, Rectangular rect, Position bitmapPos, const bitmap_t bitmap);

	/**
	 * @brief Sets the root window Frame displayed by the GUI subsystem.
	 * @param[in] obj Pointer to the root system Frame.
	 * @author Yoon-Ki Hong
	 */
	void setSystemFrame(Frame *obj);

	/**
	 * @brief Registers the system pointing input device (e.g., touchscreen or mouse) by pointer.
	 * @param[in] obj Pointer to the PointerDevice instance.
	 * @author Yoon-Ki Hong
	 */
	void setSystemPointerDevice(PointerDevice *obj);

	/**
	 * @brief Registers the system pointing input device (e.g., touchscreen or mouse) by reference.
	 * @param[in] obj Reference to the PointerDevice instance.
	 * @author Yoon-Ki Hong
	 */
	void setSystemPointerDevice(PointerDevice &obj);
#endif

#if defined(YSS__DMA_ALLOCATION)
	/**
	 * @brief Allocates a DMA channel for exclusive use by a peripheral driver.
	 * @return Pointer to the allocated DMA instance, or `nullptr` if no free channel is available.
	 * @note Allocated DMA channels remain permanently assigned to their owning driver; no deallocation API is provided.
	 * @author Yoon-Ki Hong
	 */
	Dma *allocateDma(void);
#endif
}

#if defined(DMA2D) && USE_EVENT == true
/**
 * @brief Propagates a pointer input event to the GUI event dispatcher.
 * @param[in] pos Screen coordinate of the pointer event.
 * @param[in] event Event type code (e.g., push, drag, or release).
 * @author Yoon-Ki Hong
 */
void setEvent(Position_t pos, uint8_t event);
#endif

#if USE_GUI == true && YSS_L_HEAP_USE == true
/**
 * @brief Sets the active focus GUI Frame allocated in the local heap.
 * @param[in] obj Pointer to the Frame to activate.
 * @author Yoon-Ki Hong
 */
void setActiveFrame(Frame *obj);

/**
 * @brief Clears the currently active focus GUI Frame.
 * @author Yoon-Ki Hong
 */
void clearActiveFrame(void);
#endif

#endif
