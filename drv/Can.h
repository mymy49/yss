/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_CAN__H_
#define YSS_DRV_CAN__H_

#include <drv/peripherals.h>
#include "Drv.h"
#include <yss/error.h>

/**
 * @file Can.h
 * @brief CAN (Controller Area Network) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @struct canMsg_t
 * @brief Structure representing a classic CAN message frame.
 */
typedef struct
{
	bool xtd;          ///< True for an extended identifier (29-bit), false for a standard identifier (11-bit).
	uint32_t id;       ///< CAN identifier (11-bit standard or 29-bit extended).
	uint8_t dlc;       ///< Data Length Code (number of payload bytes, 0 to 8).
	uint8_t data[8];   ///< Data payload buffer.
}canMsg_t;

/**
 * @class Can
 * @brief Abstract base driver class for Classic CAN (Controller Area Network) peripherals.
 *
 * Inherits from `Drv` (and therefore `Mutex`) and defines the common virtual interface
 * for querying CAN bus timing, transmitting standard/extended frames, and retrieving
 * buffered received frames. Because initialization parameters and hardware acceptance
 * filters vary across MCU vendors, `initialize()` and filter setup APIs are provided
 * by target-specific derived classes.
 *
 * ### Initialization Flow (Target-Specific Subclass)
 * 1. Configure CAN TX/RX GPIO pins as alternate functions via `Gpio::setAsAltFunc()`.
 * 2. Prepare the target-specific `config_t` structure (baudrate, RX ring buffer depth, sample point, modes).
 * 3. Supply clock to the CAN peripheral using `enableClock()`.
 * 4. Initialize the peripheral via the target-specific `initialize()` method.
 * 5. Enable peripheral interrupts using `enableInterrupt()`.
 * 6. Configure acceptance filters (e.g., `setStdMaskFilter()`, `setExtMaskFilter()`).
 *
 * ### Initialization & Transmission Example
 * @code
 * const NuvotonCanFd::config_t canConfig = {
 *     250000,   // Nominal baudrate (250 kbps)
 *     128,      // RX packet ring-buffer depth
 *     0.875f,   // Sample point (87.5%)
 *     false,    // Silent mode
 *     false     // Loopback mode
 * };
 *
 * can1.enableClock();
 * can1.initialize(canConfig);
 * can1.enableInterrupt();
 * can1.setExtMaskFilter(0, 0x0, 0x0); // Accept all extended frames on filter 0
 *
 * uint8_t dataBuffer[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
 * can1.lock();
 * can1.sendStdCanMessage(0x123, dataBuffer, 8);
 * can1.unlock();
 * @endcode
 *
 * ### Reception Example
 * @code
 * while (true)
 * {
 *     if (can1.isNewRxMessage())
 *     {
 *         canMsg_t rcvMsg = can1.getNewRxCanMessage();
 *         if (!rcvMsg.xtd)
 *         {
 *             switch (rcvMsg.id)
 *             {
 *                 case 0x100: break;
 *                 case 0x101: break;
 *             }
 *         }
 *         else
 *         {
 *             switch (rcvMsg.id)
 *             {
 *                 case 0x10000000: break;
 *             }
 *         }
 *     }
 *     else
 *     {
 *         thread::yield();
 *     }
 * }
 * @endcode
 *
 * @note Acquire exclusive bus access with `lock()` and release it with `unlock()`
 *       when transmitting CAN frames from multiple threads.
 * @author Yoon-Ki Hong
 */
class Can : public Drv
{
public :
	/**
	 * @brief Gets the configured nominal baudrate.
	 * @return Configured nominal baudrate in bps.
	 */
	virtual uint32_t getBaudrate(void) = 0;

	/**
	 * @brief Gets the configured sample point ratio.
	 * @return Sample point as a fraction between 0.0 and 1.0 (e.g., 0.875).
	 */
	virtual float getSamplePoint(void) = 0;

	/**
	 * @brief Sends a standard Classic CAN message (11-bit identifier).
	 * @param[in] id 11-bit standard CAN identifier.
	 * @param[in] src Pointer to the payload buffer to transmit.
	 * @param[in] dlc Data Length Code (number of bytes to send, 0 to 8).
	 * @pre Call `lock()` before transmitting in multi-threaded applications.
	 */
	virtual void sendStdCanMessage(uint16_t id, uint8_t *src, uint8_t dlc) = 0;

	/**
	 * @brief Sends an extended Classic CAN message (29-bit identifier).
	 * @param[in] id 29-bit extended CAN identifier.
	 * @param[in] src Pointer to the payload buffer to transmit.
	 * @param[in] dlc Data Length Code (number of bytes to send, 0 to 8).
	 * @pre Call `lock()` before transmitting in multi-threaded applications.
	 */
	virtual void sendXtdCanMessage(uint32_t id, uint8_t *src, uint8_t dlc) = 0;

	/**
	 * @brief Checks whether an unread received message is available in the RX buffer.
	 * @return True if at least one new message is waiting, false otherwise.
	 */
	virtual bool isNewRxMessage(void) = 0;

	/**
	 * @brief Retrieves and removes the next received CAN message from the RX buffer.
	 * @return Received `canMsg_t` frame structure.
	 * @pre Verify `isNewRxMessage()` returns true before calling this method.
	 */
	virtual canMsg_t getNewRxCanMessage(void) = 0;

	/**
	 * @brief Constructs a Can base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	Can(const Drv::setup_t drvSetup);

private :
};

#endif

