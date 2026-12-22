/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_UART__H_
#define YSS_DRV_UART__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file Uart.h
 * @brief Universal Asynchronous Receiver/Transmitter (UART) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Uart
 * @brief Abstract base driver class for UART asynchronous serial peripherals.
 *
 * Inherits from `Drv` (including `Mutex` locking) and provides a ring-buffer-backed
 * asynchronous reception interface (`getRxByte()`, `getRxCount()`, `getRxBuffer()`,
 * `releaseRxBuffer()`, `waitUntilReceive()`, `clear()`) alongside target-specific virtual
 * `transmit()` and `changeBaudrate()` methods.
 *
 * ### Initialization & Transmission Example
 * @code
 * gpioA.setAsAltFunc(2, Gpio::PA2_USART2_TX);
 * gpioA.setAsAltFunc(3, Gpio::PA3_USART2_RX);
 *
 * uart2.enableClock();
 * const Uart::config_t uartConfig = {
 *     Uart::MODE_NORMAL,
 *     115200,
 *     Uart::STOP_1BIT,
 *     Uart::PARITY_NONE,
 *     false,   // Hardware flow control disabled
 *     nullptr, // Dynamically allocate RX buffer
 *     512      // 512-byte RX ring buffer
 * };
 * uart2.initialize(uartConfig);
 * uart2.enableInterrupt();
 *
 * char msg[] = "Hello World\r\n";
 * uart2.lock();
 * uart2.transmit(msg, sizeof(msg) - 1);
 * uart2.unlock();
 * @endcode
 *
 * ### Reception Example (Non-Blocking & Blocking)
 * @code
 * // Non-blocking ring buffer consumption
 * uint32_t count = uart2.getRxCount();
 * if (count > 0)
 * {
 *     int8_t *buf = uart2.getRxBuffer();
 *     // Process buf[0 .. count - 1]
 *     uart2.releaseRxBuffer(count);
 * }
 *
 * // Blocking wait with timeout
 * if (uart2.waitUntilReceive(1000))
 * {
 *     int16_t ch = uart2.getRxByte();
 *     if (ch >= 0)
 *     {
 *         // Handle received byte
 *     }
 * }
 * @endcode
 *
 * @author Yoon-Ki Hong
 */
class Uart : public Drv
{
public:
	/**
	 * @enum mode_t
	 * @brief UART transceiver operating modes.
	 */
	enum mode_t : uint8_t
	{
		MODE_NORMAL,  ///< Full-duplex TX and RX mode.
		MODE_TX_ONLY, ///< Transmitter-only mode.
		MODE_RX_ONLY, ///< Receiver-only mode.
		MODE_ONE_WIRE ///< Single-wire half-duplex mode.
	};

	/**
	 * @enum stopbit_t
	 * @brief UART frame stop-bit configurations.
	 */
	enum stopbit_t : uint8_t
	{
		STOP_1BIT = 0, ///< 1 stop bit
		STOP_2BIT = 1  ///< 2 stop bits
	};

	/**
	 * @enum parityBit_t
	 * @brief UART frame parity configurations.
	 */
	enum parityBit_t : uint8_t
	{
		PARITY_NONE = 0, ///< No parity bit
		PARITY_ODD,      ///< Odd parity
		PARITY_EVEN,     ///< Even parity
		PARITY_MARK,     ///< Mark (forced 1) parity
		PARITY_SPACE     ///< Space (forced 0) parity
	};

	/**
	 * @struct config_t
	 * @brief Initialization configuration parameters for a UART peripheral.
	 */
	struct config_t
	{
		mode_t mode;        ///< UART operating mode.
		uint32_t baudrate;  ///< Target baud rate in bps.
		stopbit_t stopbit;  ///< Number of stop bits per frame.
		parityBit_t parity; ///< Parity bit setting.
		bool hwfc;          ///< True to enable RTS/CTS hardware flow control.
		void *rcvBuf;       ///< Caller-provided RX buffer pointer (`nullptr` to allocate on heap).
		uint32_t rcvBufSize;///< Size of the RX ring buffer in bytes.
	};
	
	/**
	 * @struct handler_t
	 * @brief Optional ISR callback handlers for UART reception and line error events.
	 */
	typedef struct
	{
		void (*dataRx)(uint8_t rxData); ///< ISR callback invoked on each received byte.
		void (*frameError)(void);       ///< ISR callback invoked on framing error.
		void (*parityError)(void);      ///< ISR callback invoked on parity error.
	}handler_t;

	/**
	 * @brief Initializes the UART peripheral with the specified configuration.
	 * @param[in] config Framing, baudrate, flow control, and RX buffer parameters.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note When `config.rcvBuf == nullptr`, a buffer of `config.rcvBufSize` bytes is allocated from the heap.
	 */
	error_t initialize(config_t config);

	/**
	 * @brief Changes the UART communication baud rate dynamically.
	 * @param[in] baudrate New target baud rate in bps.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	virtual error_t changeBaudrate(int32_t baudrate) = 0;
	
	/**
	 * @brief Pops and returns the oldest unread byte from the RX ring buffer.
	 * @return Unsigned byte value (`0x00`..`0xFF`), or `-1` if the buffer is empty.
	 */
	int16_t getRxByte(void);
	
	/**
	 * @brief Gets the number of contiguous unread bytes available from `getRxBuffer()`.
	 * @return Number of contiguous unread bytes before the ring buffer wrap boundary.
	 */
	uint32_t getRxCount(void);

	/**
	 * @brief Gets a pointer to the oldest contiguous block of unread bytes in the RX ring buffer.
	 * @return Pointer to the current tail position in `mRcvBuf` (valid indices `0 .. getRxCount() - 1`).
	 * @note Call `releaseRxBuffer()` after consuming bytes to free space for incoming data.
	 */
	int8_t* getRxBuffer(void);
	
	/**
	 * @brief Advances the RX ring buffer tail pointer to release consumed bytes.
	 * @param[in] count Number of bytes consumed (should not exceed `getRxCount()`).
	 */
	void releaseRxBuffer(uint32_t count);
	
	/**
	 * @brief Yields the calling thread until at least one byte is received or `timeout` elapses.
	 * @param[in] timeout Maximum wait time in milliseconds.
	 * @return True if data arrived before expiration, false on timeout.
	 */
	bool waitUntilReceive(uint32_t timeout);

	/**
	 * @brief Atomically discards all unread bytes in the RX ring buffer.
	 */
	void clear(void);
	
	/**
	 * @brief Transmits a block of data over the UART interface.
	 *
	 * @param[in] src Pointer to the data payload buffer to transmit.
	 * @param[in] size Size of the data payload in bytes.
	 * @param[in] timeout Maximum wait time for transmission completion in milliseconds (default: 1000).
	 * @return error_t Returns ERROR_NONE on success, or an error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Ensure the caller holds the driver lock (`lock()`) before calling this function in multi-threaded environments.
	 * @note Renamed from `send()` to `transmit()` for consistent peripheral API naming.
	 * @pre The UART peripheral must be initialized via `initialize()` and `src` must be valid when `size > 0`.
	 * @post All requested bytes have been handed off and transmitted through the UART peripheral.
	 * @deprecated None.
	 */
	virtual error_t transmit(void *src, int32_t  size, uint32_t timeout = 1000) = 0;
	
	/**
	 * @brief Transmits a single byte of data over the UART interface.
	 *
	 * @param[in] data The byte value to transmit.
	 * @param[in] timeout Maximum wait time for transmission completion in milliseconds (default: 1000).
	 * @return error_t Returns ERROR_NONE on success, or an error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Ensure the caller holds the driver lock (`lock()`) before calling this function in multi-threaded environments.
	 * @note Renamed from `send()` to `transmit()` for consistent peripheral API naming.
	 * @pre The UART peripheral must be initialized via `initialize()`.
	 * @post The single byte has been transmitted through the UART peripheral.
	 * @deprecated None.
	 */
	virtual error_t transmit(int8_t data, uint32_t timeout = 1000) = 0;

	/**
	 * @brief Registers ISR callback handlers for UART reception and line error interrupts.
	 * @param[in] handler Callback function table (set unused entries to `nullptr`).
	 */
	void setIsrHandler(handler_t handler);

	// The following are internal functions and do not need to be called by the user application.

	/**
	 * @brief Constructs a Uart base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	Uart(const Drv::setup_t drvSetup);

	/**
	 * @brief Pushes a single received byte into the RX ring buffer from ISR context.
	 * @param[in] data Received byte to append.
	 * @warning System function — called from UART RX ISR only; do not call from user code.
	 */
	void push(int8_t data);

protected:
	int8_t *mRcvBuf;        ///< Pointer to the RX ring buffer storage.
	int32_t  mRcvBufSize;   ///< Total RX ring buffer capacity in bytes.
	int32_t  mTail, mHead;  ///< Consumer (`mTail`) and producer (`mHead`) ring buffer indices.
	mode_t mMode;           ///< Configured UART operating mode.
	handler_t mIsrHandler;  ///< Registered ISR event callback table.
};

#endif

// Initialization guide:
//		- Use Gpio::setAsAltFunc() to configure target pins for UART function.
//		- Supply clock to the peripheral using enableClock().
//		- Call initialize() to configure the receive buffer and baud rate, and enable the device.
//		- Enable UART interrupts using enableInterrupt().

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


