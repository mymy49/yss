/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Usart.h
 * @brief Universal Synchronous/Asynchronous Receiver/Transmitter (USART) driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_USART__H_
#define YSS_DRV_USART__H_

#include "Uart.h" ///< Parent Uart driver class providing asynchronous UART functionality

#if defined(YSS_DRV_UART_UNSUPPORTED)

#define YSS_DRV_USART_UNSUPPORTED ///< Defined when the target MCU does not support a USART peripheral

#endif

/**
 * @class Usart
 * @brief Driver class extending `Uart` with synchronous clock output (SCK) support.
 *
 * Inherits all asynchronous serial communication APIs (`initialize()`, `transmit()`,
 * `getRxByte()`, `waitUntilReceive()`, etc.) from `Uart` and adds `enableSck()` to drive
 * a synchronized master clock on the USART SCK pin for synchronous slave peripherals.
 *
 * @note Enable SCK output only when communicating with a synchronous receiver expecting
 *       a bit clock alongside transmitted data.
 * @author Yoon-Ki Hong
 */
class Usart : public Uart
{
public:
	/**
	 * @brief Enables or disables the USART synchronous clock output (SCK) pin.
	 * @param[in] en True to enable SCK clock output, false to disable it (default: true).
	 */
	void enableSck(bool en = true);

	// The following are internal functions and do not need to be called by the user application.

	/**
	 * @brief Constructs a Usart driver instance.
	 * @param[in] drvConfig Base `Drv` hardware setup configuration.
	 * @param[in] config UART/USART peripheral setup configuration.
	 */
	Usart(const Drv::setup_t drvConfig, const Uart::setup_t config);
};

#endif

// Initialization guide:
//		- Use Gpio::setAsAltFunc() to configure target pins (TX, RX, SCK) for USART function.
//		- Supply clock to the peripheral using enableClock().
//		- Call initialize() to configure the receive buffer and baud rate, and enable the device.
//		- Enable USART interrupts using enableInterrupt().
//		- Call enableSck() if synchronous clock output is required.

// Transmit guide:
//		- Call lock() to prevent concurrent access from other threads.
//		- Call transmit() to transmit one or multiple bytes.
//		- Call unlock() to release ownership.

// Receive guide (using getRxByte()):
//		- Call getRxByte(). If the return value is >= 0, process it as valid data.
//		- If negative, ignore the returned value.

// Receive guide (using waitUntilReceive()):
//		- Calling waitUntilReceive() blocks the thread until data is received or timeout occurs.
//		- Process the received data upon return.
//		- Caution: This blocks the thread, so design the loop structure carefully.


