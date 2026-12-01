/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_NUVOTON_DRV_UART__H_
#define YSS_NUVOTON_DRV_UART__H_

#include <drv/Uart.h>
#include <drv/Dma.h>

/**
 * @file NuvotonUart.h
 * @brief UART (Universal Asynchronous Receiver-Transmitter) driver class header file for Nuvoton MCUs.
 */

/**
 * @class NuvotonUart
 * @brief Driver class for the UART peripheral on Nuvoton MCUs.
 *
 * @details
 * This class inherits from the base Uart class. It provides functions to configure the UART baudrate,
 * word configuration (stop bits, parity), enable receive interrupts, and transmit data either synchronously
 * (byte-by-byte polling) or asynchronously using a DMA channel.
 */
class NuvotonUart : public Uart
{
public :
	// Internal system configurations. Do not call from user application.
	struct setup_t
	{
		UART_T *dev;
		Dma::dmaInfo_t txDmaInfo;
	};

	NuvotonUart(const Drv::setup_t drvSetup, const NuvotonUart::setup_t setup);

	/**
	 * @brief Initializes the UART device.
	 * @details Sets up the baudrate, stop bits, parity bit depth, registers receive ring buffers, and configures DMA.
	 *
	 * @param[in] config Configuration settings for the UART (baudrate, stop bits, parity, rx buffer details, etc.).
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 */
	error_t initialize(config_t config);

	/**
	 * @brief Changes the UART communication baudrate dynamically.
	 *
	 * @param[in] baudrate Desired baudrate in bps.
	 * @return error_t Returns an error code (ERROR_NONE on success).
	 */
	virtual error_t changeBaudrate(int32_t baudrate);

	/**
	 * @brief Transmits a data block using PDMA (with unaligned prefix handling on MA35H0).
	 *
	 * @param[in] src Pointer to the data transmit buffer.
	 * @param[in] size Size of the data block in bytes.
	 * @param[in] timeout Maximum wait time in milliseconds (default: 1000).
	 * @return error_t Returns `ERROR_NONE` on success, or an error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Caller must acquire the driver mutex via `lock()` before calling in multi-threaded contexts.
	 * @note Cleans the D-Cache on Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`) before enabling TX PDMA.
	 * @pre `initialize()` must have been called and `src` must be valid when `size > 0`.
	 * @post All bytes have been transmitted and TX PDMA is disabled.
	 * @deprecated None.
	 */
	virtual error_t transmit(void *src, int32_t  size, uint32_t timeout = 1000);

	/**
	 * @brief Transmits a single byte synchronously by writing directly to the UART data register.
	 *
	 * @param[in] data Byte to transmit.
	 * @param[in] timeout Maximum wait time in milliseconds (default: 1000).
	 * @return error_t Returns `ERROR_NONE` on success.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Yields the current thread until the transmitter-empty interrupt flag (`UART_INTSTS_TXENDIF_Msk`) is set.
	 * @note Suitable for single-character transmission without DMA overhead.
	 * @pre `initialize()` must have been called.
	 * @post The byte has been completely shifted out of the UART transmitter.
	 * @deprecated None.
	 */
	virtual error_t transmit(int8_t data, uint32_t timeout = 1000);

	// Internal system interrupt routine. Do not call from user application.
	void isr(void);

private :
	UART_T *mDev;
	Dma *mTxDma;
	Dma::dmaInfo_t mTxDmaInfo;
};

#endif


