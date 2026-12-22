/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_USB_CLASS_DUAL_CDC__H_
#define YSS_USB_CLASS_DUAL_CDC__H_

#include "UsbClass.h"
#include <yss/error.h>

/**
 * @file DualCdc.h
 * @brief USB Dual Communications Device Class (Dual CDC) virtual COM port base driver header.
 * @author Yoon-Ki Hong
 */

/**
 * @class DualCdc
 * @brief Base USB class driver exposing two independent CDC Virtual COM Port channels (Channel 0 and Channel 1).
 * @author Yoon-Ki Hong
 * @note
 * Inherits from `UsbClass` (`<usb_class/UsbClass.h>`). Uses 6 non-EP0 endpoints (INT IN, BULK IN,
 * BULK OUT per channel) across interfaces 0/1 (Channel 0) and 2/3 (Channel 1), with independent
 * line coding, DTE/RTS readiness, and transmit/receive APIs.
 *
 * @code
 * // Channel 0 transmit example
 * if (dualCdc.isClearToSend0())
 * {
 *     dualCdc.send0(sendBuf, len);
 * }
 *
 * // Channel 0 receive example
 * uint32_t len = dualCdc.getRxDataCount0();
 * if (len > 0)
 * {
 *     dualCdc.getRxData0(rcvBuf, len);
 * }
 * @endcode
 */
class DualCdc : public UsbClass
{
public :
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wattributes"
	/**
	 * @struct csInterfaceDesc_t
	 * @brief CDC Class-Specific Header Functional Interface Descriptor (type `0x24`).
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t bLength;             ///< Size of this descriptor in bytes (5).
		uint8_t bDescriptorType;     ///< `CS_INTERFACE` descriptor type (`0x24`).
		uint8_t bDescriptorSubtype;  ///< Functional descriptor subtype code.
		uint16_t bcdCDC;             ///< USB CDC specification release number in BCD.
	}csInterfaceDesc_t __attribute__ ((__packed__));
	
	/**
	 * @enum stopBit_t
	 * @brief CDC serial stop-bit encoding for `lineCoding_t::bCharFormat`.
	 * @author Yoon-Ki Hong
	 */
	typedef enum
	{
		STOP_1BIT = 0,               ///< 1 stop bit.
		STOP_1_5BIT,                 ///< 1.5 stop bits.
		STOP_2BIT                    ///< 2 stop bits.
	}stopBit_t;

	/**
	 * @enum parityBit_t
	 * @brief CDC serial parity encoding for `lineCoding_t::bParityType`.
	 * @author Yoon-Ki Hong
	 */
	typedef enum
	{
		PARITY_NONE = 0,             ///< No parity.
		PARITY_ODD,                  ///< Odd parity.
		PARITY_EVEN,                 ///< Even parity.
		PARITY_MARK,                 ///< Mark parity.
		PARITY_SPACE                 ///< Space parity.
	}parityBit_t;

	/**
	 * @struct lineCoding_t
	 * @brief 7-byte USB CDC Line Coding structure exchanged via `GET_LINE_CODING` / `SET_LINE_CODING`.
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint32_t dwDTERate;          ///< Data terminal rate in bits per second (baudrate).
		stopBit_t bCharFormat;       ///< Stop-bit format.
		parityBit_t bParityType;     ///< Parity mode.
		uint8_t bDataBits;           ///< Data bits per character (5, 6, 7, 8, or 16).
	}lineCoding_t  __attribute__ ((__packed__));
#pragma GCC diagnostic pop

	/**
	 * @struct config_t
	 * @brief Identity string descriptor configuration for a USB Dual CDC device.
	 * @author Yoon-Ki Hong
	 */
	typedef struct 
	{
		const char *manufactureString;   ///< Manufacturer name string descriptor.
		const char *productString;       ///< Product name string descriptor.
		const char *serialNumberString;  ///< Device serial number string descriptor.
	}config_t;
	
	/**
	 * @brief Initialize the USB Dual CDC driver with device identity strings.
	 * @param[in] config Reference to the Dual CDC configuration structure.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t initialize(const config_t &config);

	/**
	 * @brief Transmit a data block to the host on Channel 0.
	 * @param[in] src Pointer to the source transmit buffer.
	 * @param[in] size Number of bytes to send.
	 * @return `error_t::ERROR_NONE` on success.
	 * @pre Check `isClearToSend0()` before transmitting.
	 * @author Yoon-Ki Hong
	 */
	error_t send0(void *src, uint32_t size);

	/**
	 * @brief Transmit a read-only data block to the host on Channel 0.
	 * @param[in] src Pointer to the constant source transmit buffer.
	 * @param[in] size Number of bytes to send.
	 * @return `error_t::ERROR_NONE` on success.
	 * @pre Check `isClearToSend0()` before transmitting.
	 * @author Yoon-Ki Hong
	 */
	error_t send0(const void *src, uint32_t size);

	/**
	 * @brief Transmit a data block to the host on Channel 1.
	 * @param[in] src Pointer to the source transmit buffer.
	 * @param[in] size Number of bytes to send.
	 * @return `error_t::ERROR_NONE` on success.
	 * @pre Check `isClearToSend1()` before transmitting.
	 * @author Yoon-Ki Hong
	 */
	error_t send1(void *src, uint32_t size);

	/**
	 * @brief Transmit a read-only data block to the host on Channel 1.
	 * @param[in] src Pointer to the constant source transmit buffer.
	 * @param[in] size Number of bytes to send.
	 * @return `error_t::ERROR_NONE` on success.
	 * @pre Check `isClearToSend1()` before transmitting.
	 * @author Yoon-Ki Hong
	 */
	error_t send1(const void *src, uint32_t size);

	/**
	 * @brief Return the number of received bytes waiting on Channel 0.
	 * @return Number of buffered bytes received from the host on Channel 0.
	 * @author Yoon-Ki Hong
	 */
	uint32_t getRxDataCount0(void);

	/**
	 * @brief Return the number of received bytes waiting on Channel 1.
	 * @return Number of buffered bytes received from the host on Channel 1.
	 * @author Yoon-Ki Hong
	 */
	uint32_t getRxDataCount1(void);

	/**
	 * @brief Copy received Channel 0 data into @p des.
	 * @param[out] des Destination buffer receiving the data.
	 * @param[in] size Number of bytes to copy (should match `getRxDataCount0()`).
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	error_t getRxData0(void *des, uint32_t size);

	/**
	 * @brief Copy received Channel 1 data into @p des.
	 * @param[out] des Destination buffer receiving the data.
	 * @param[in] size Number of bytes to copy (should match `getRxDataCount1()`).
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	error_t getRxData1(void *des, uint32_t size);

	/**
	 * @brief Register a callback invoked when the host updates Channel 0 line coding.
	 * @param[in] func Callback receiving the updated `lineCoding_t` for Channel 0.
	 * @author Yoon-Ki Hong
	 */
	void setCallbackLineCodeHandler0(void (*func)(lineCoding_t lineCode));

	/**
	 * @brief Register a callback invoked when the host updates Channel 1 line coding.
	 * @param[in] func Callback receiving the updated `lineCoding_t` for Channel 1.
	 * @author Yoon-Ki Hong
	 */
	void setCallbackLineCodeHandler1(void (*func)(lineCoding_t lineCode));

	/**
	 * @brief Check whether both DTE and RTS are asserted on Channel 0.
	 * @return `true` if `mDte0 && mRts0` is active; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool isClearToSend0(void);

	/**
	 * @brief Check whether both DTE and RTS are asserted on Channel 1.
	 * @return `true` if `mDte1 && mRts1` is active; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool isClearToSend1(void);

	/**
	 * @brief Construct a DualCdc instance with default line coding (9600-7-N-1) on both channels.
	 * @note Internal/base constructor; instantiate an MCU-specific subclass in applications.
	 * @author Yoon-Ki Hong
	 */
	DualCdc(void);

	/**
	 * @brief Handle USB wakeup events (overrides `UsbClass::handleWakeup()`).
	 * @note Internal system callback invoked by the USBD stack.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleWakeup(void);

	/**
	 * @brief Return the number of non-EP0 endpoints used by DualCdc (6 endpoints).
	 * @return Endpoint count (`6`).
	 * @note Overrides `UsbClass::getUsingEpCount()`.
	 * @author Yoon-Ki Hong
	 */
	virtual uint8_t getUsingEpCount(void);

protected :
	config_t mConfig;                                       ///< Stored device identity string pointers.
	lineCoding_t mLineCoding0;                              ///< Active line coding for Channel 0.
	lineCoding_t mLineCoding1;                              ///< Active line coding for Channel 1.
	void (*mCallback_handleLineCode0)(lineCoding_t lineCode); ///< User callback for Channel 0 `SET_LINE_CODING`.
	void (*mCallback_handleLineCode1)(lineCoding_t lineCode); ///< User callback for Channel 1 `SET_LINE_CODING`.
	uint8_t mIntInEpNum0, mBulkInEpNum0, mBulkOutEpNum0;    ///< Endpoint numbers for Channel 0.
	uint8_t mIntInEpNum1, mBulkInEpNum1, mBulkOutEpNum1;    ///< Endpoint numbers for Channel 1.
	bool mDte0, mRts0;                                      ///< Host DTE and RTS flags for Channel 0.
	bool mDte1, mRts1;                                      ///< Host DTE and RTS flags for Channel 1.

	/**
	 * @brief Initialize a `csInterfaceDesc_t` with length `0x05` and type `0x24` (`CS_INTERFACE`).
	 * @param[out] des Pointer to the descriptor structure to initialize.
	 * @author Yoon-Ki Hong
	 */
	void getEmptyCsInterfaceDescriptor(csInterfaceDesc_t *des);

private :
	/**
	 * @brief Handle `SET_CONFIGURATION` by acknowledging with a status ZLP on EP0.
	 * @param[in] value Configuration value from the SETUP packet.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleSetConfiguration(uint16_t value);

	/**
	 * @brief Handle Dual CDC class-specific SETUP requests routed by interface index (0 or 2).
	 * @author Yoon-Ki Hong
	 */
	virtual void handleClassSpecificRequest(void);
};

#endif