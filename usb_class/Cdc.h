/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_USB_CLASS_CDC__H_
#define YSS_USB_CLASS_CDC__H_

#include "UsbClass.h"
#include <yss/error.h>

/**
 * @file Cdc.h
 * @brief USB Communications Device Class (CDC) virtual COM port base driver header.
 * @author Yoon-Ki Hong
 */

/**
 * @class Cdc
 * @brief Base USB class driver implementing a single USB CDC Virtual COM Port (VCP).
 * @author Yoon-Ki Hong
 * @note
 * Inherits from `UsbClass` (`<usb_class/UsbClass.h>`). Manages CDC class-specific control
 * requests (`GET_LINE_CODING`, `SET_LINE_CODING`, `SET_CONTROL_LINE_STATE`), tracks host
 * DTE/RTS readiness (`isClearToSend()`), and provides bulk IN/OUT data transfer APIs.
 *
 * @code
 * // Transmit example
 * if (cdc.isClearToSend())
 * {
 *     cdc.send(sendBuf, len);
 * }
 *
 * // Receive example
 * uint32_t len = cdc.getRxDataCount();
 * if (len > 0)
 * {
 *     cdc.getRxData(rcvBuf, len);
 * }
 * @endcode
 */
class Cdc : public UsbClass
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
	 * @brief Identity string descriptor configuration for a USB CDC device.
	 * @author Yoon-Ki Hong
	 */
	typedef struct 
	{
		const char *manufactureString;   ///< Manufacturer name string descriptor.
		const char *productString;       ///< Product name string descriptor.
		const char *serialNumberString;  ///< Device serial number string descriptor.
	}config_t;
	
	/**
	 * @brief Initialize the USB CDC driver with device identity strings.
	 * @param[in] config Reference to the CDC configuration structure.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t initialize(const config_t &config);

	/**
	 * @brief Transmit a data buffer to the USB host over the CDC bulk IN endpoint.
	 * @param[in] src Pointer to the source buffer to transmit.
	 * @param[in] size Number of bytes to send.
	 * @return `error_t::ERROR_NONE` on success.
	 * @pre Check `isClearToSend()` before transmitting to verify the host terminal is open.
	 * @author Yoon-Ki Hong
	 */
	error_t send(void *src, uint32_t size);

	/**
	 * @brief Transmit a read-only data buffer to the USB host over the CDC bulk IN endpoint.
	 * @param[in] src Pointer to the constant source buffer to transmit.
	 * @param[in] size Number of bytes to send.
	 * @return `error_t::ERROR_NONE` on success.
	 * @pre Check `isClearToSend()` before transmitting to verify the host terminal is open.
	 * @author Yoon-Ki Hong
	 */
	error_t send(const void *src, uint32_t size);

	/**
	 * @brief Return the number of received bytes waiting on the CDC bulk OUT endpoint.
	 * @return Number of buffered bytes received from the host.
	 * @author Yoon-Ki Hong
	 */
	uint32_t getRxDataCount(void);

	/**
	 * @brief Copy received CDC data from the bulk OUT endpoint into @p des.
	 * @param[out] des Destination buffer receiving the data.
	 * @param[in] size Number of bytes to copy (should match `getRxDataCount()`).
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	error_t getRxData(void *des, uint32_t size);

	/**
	 * @brief Register a callback invoked whenever the host updates line coding (`SET_LINE_CODING`).
	 * @param[in] func Callback function receiving the updated `lineCoding_t`.
	 * @author Yoon-Ki Hong
	 */
	void setCallbackLineCodeHandler(void (*func)(lineCoding_t lineCode));

	/**
	 * @brief Check whether the host has asserted DTE or RTS control line state.
	 * @return `true` if `mDte || mRts` is active and host is ready; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	bool isClearToSend(void);

	/**
	 * @brief Construct a Cdc instance with default line coding (9600-7-N-1) and cleared control lines.
	 * @note Internal/base constructor; instantiate an MCU-specific subclass in applications.
	 * @author Yoon-Ki Hong
	 */
	Cdc(void);

	/**
	 * @brief Handle USB wakeup events (overrides `UsbClass::handleWakeup()`).
	 * @note Internal system callback invoked by the USBD stack.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleWakeup(void);

	/**
	 * @brief Return the number of non-EP0 endpoints used by Cdc (3 endpoints: INT IN, BULK IN, BULK OUT).
	 * @return Endpoint count (`3`).
	 * @note Overrides `UsbClass::getUsingEpCount()`.
	 * @author Yoon-Ki Hong
	 */
	virtual uint8_t getUsingEpCount(void);

protected :
	config_t mConfig;                                     ///< Stored device identity string pointers.
	lineCoding_t mLineCoding;                             ///< Active virtual serial line coding state.
	void (*mCallback_handleLineCode)(lineCoding_t lineCode); ///< User callback invoked on `SET_LINE_CODING`.
	uint8_t mIntInEpNum, mBulkInEpNum, mBulkOutEpNum;     ///< Assigned Interrupt IN, Bulk IN, and Bulk OUT endpoints.
	bool mDte, mRts;                                      ///< Host DTE (bit 0) and RTS (bit 1) control line states.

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
	 * @brief Handle CDC class-specific SETUP requests (`GET_LINE_CODING`, `SET_LINE_CODING`, `SET_CONTROL_LINE_STATE`).
	 * @author Yoon-Ki Hong
	 */
	virtual void handleClassSpecificRequest(void);
};

#endif