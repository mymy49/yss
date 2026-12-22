/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_CAN_FD__H_
#define YSS_DRV_CAN_FD__H_

#include "Can.h"

/**
 * @file CanFd.h
 * @brief CAN FD (Controller Area Network Flexible Data-Rate) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @enum dlc_t
 * @brief Data Length Code (DLC) values for CAN FD frames.
 * @note CAN FD encodes payloads from 0 to 64 bytes non-linearly across 4-bit DLC values (0..15).
 */
typedef enum
{
	DLC_0BYTE = 0,   ///< 0 bytes of data payload
	DLC_1BYTE1,      ///< 1 byte of data payload
	DLC_2BYTES,      ///< 2 bytes of data payload
	DLC_3BYTES,      ///< 3 bytes of data payload
	DLC_4BYTES,      ///< 4 bytes of data payload
	DLC_5BYTES,      ///< 5 bytes of data payload
	DLC_6BYTES,      ///< 6 bytes of data payload
	DLC_7BYTES,      ///< 7 bytes of data payload
	DLC_8BYTES,      ///< 8 bytes of data payload
	DLC_12BYTES,     ///< 12 bytes of data payload
	DLC_16BYTES,     ///< 16 bytes of data payload
	DLC_20BYTES,     ///< 20 bytes of data payload
	DLC_24BYTES,     ///< 24 bytes of data payload
	DLC_32BYTES,     ///< 32 bytes of data payload
	DLC_48BYTES,     ///< 48 bytes of data payload
	DLC_64BYTES      ///< 64 bytes of data payload
}dlc_t;

/**
 * @struct canfdMsg_t
 * @brief Structure representing a CAN FD message frame.
 */
typedef struct 
{
	bool xtd;          ///< True for an extended identifier (29-bit), false for a standard identifier (11-bit).
	bool fdf;          ///< FD Format indicator (true for CAN FD format, false for Classic CAN).
	uint32_t id;       ///< CAN FD message identifier.
	dlc_t dlc;         ///< Data Length Code specifying payload size.
	uint8_t data[64];  ///< Data payload buffer (up to 64 bytes).
}canfdMsg_t;

/**
 * @class CanFd
 * @brief Abstract base driver class for CAN FD (Flexible Data-Rate) peripherals.
 *
 * Inherits from `Can` and extends the Classic CAN interface with CAN FD protocol features,
 * including dual bit-rate timing (nominal arbitration phase and high-speed data phase with
 * optional Bit Rate Switching) and payloads up to 64 bytes.
 *
 * ### Initialization Flow
 * 1. Configure TX/RX GPIO pins as alternate functions via `Gpio::setAsAltFunc()`.
 * 2. Supply clock to the peripheral via `enableClock()`.
 * 3. Prepare the target-specific `config_t` (nominal/data baudrates, sample points, RX depth).
 * 4. Initialize the peripheral via the target-specific `initialize()` method.
 * 5. Enable peripheral interrupts via `enableInterrupt()`.
 * 6. Configure acceptance filters (e.g., `setStdMaskFilter()`, `setExtMaskFilter()`).
 *
 * ### Usage Example
 * @code
 * gpioA.setAsAltFunc(11, Gpio::PA11_CAN1_RX);
 * gpioA.setAsAltFunc(12, Gpio::PA12_CAN1_TX);
 *
 * canFd1.enableClock();
 * const NuvotonCanFd::config_t canfdConfig = {
 *     500000,  // Nominal baudrate (500 kbps)
 *     2000000, // Data baudrate (2 Mbps)
 *     128,     // RX buffer depth
 *     0.875f,  // Nominal sample point (87.5%)
 *     0.750f,  // Data sample point (75%)
 *     false,   // Silent mode
 *     false    // Loopback mode
 * };
 * canFd1.initialize(canfdConfig);
 * canFd1.enableInterrupt();
 *
 * uint8_t payload[64] = {0xAA, 0xBB, 0xCC, 0xDD};
 * canFd1.lock();
 * canFd1.sendStdCanfdMessage(0x321, payload, DLC_64BYTES, true);
 * canFd1.unlock();
 * @endcode
 *
 * @note Received frames are buffered asynchronously; poll `isNewRxMessage()` and retrieve
 *       CAN FD frames with `getNewRxCanfdMessage()` (or Classic CAN frames with `getNewRxCanMessage()`).
 * @author Yoon-Ki Hong
 */
class CanFd : public Can
{
public :
	/**
	 * @brief Gets the configured data-phase baudrate.
	 * @return Configured data-phase baudrate in bps.
	 */
	virtual uint32_t getDataBuadrate(void) = 0;

	/**
	 * @brief Gets the configured data-phase sample point ratio.
	 * @return Data-phase sample point as a fraction between 0.0 and 1.0 (e.g., 0.75).
	 */
	virtual float getDataSamplePoint(void) = 0;

	/**
	 * @brief Sends a standard CAN FD message (11-bit identifier).
	 * @param[in] id 11-bit standard CAN identifier.
	 * @param[in] src Pointer to the payload buffer to transmit.
	 * @param[in] dlc Data Length Code specifying the payload length.
	 * @param[in] brs Bit Rate Switch flag (true to switch to data-phase baudrate).
	 * @pre Call `lock()` before transmitting in multi-threaded applications.
	 */
	virtual void sendStdCanfdMessage(uint16_t id, uint8_t *src, dlc_t dlc, bool brs = true) = 0;

	/**
	 * @brief Sends an extended CAN FD message (29-bit identifier).
	 * @param[in] id 29-bit extended CAN identifier.
	 * @param[in] src Pointer to the payload buffer to transmit.
	 * @param[in] dlc Data Length Code specifying the payload length.
	 * @param[in] brs Bit Rate Switch flag (true to switch to data-phase baudrate).
	 * @pre Call `lock()` before transmitting in multi-threaded applications.
	 */
	virtual void sendXtdCanfdMessage(uint32_t id, uint8_t *src, dlc_t dlc, bool brs = true) = 0;

	/**
	 * @brief Retrieves and removes the next received CAN FD message from the RX buffer.
	 * @return Received `canfdMsg_t` frame structure.
	 * @pre Verify `isNewRxMessage()` returns true before calling this method.
	 */
	virtual canfdMsg_t getNewRxCanfdMessage(void) = 0;

	/**
	 * @brief Constructs a CanFd base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	CanFd(const Drv::setup_t drvSetup);

protected :
	static const uint8_t mDlcTable[16]; ///< Lookup table converting 4-bit DLC codes (0..15) to payload byte lengths.
};

#endif

