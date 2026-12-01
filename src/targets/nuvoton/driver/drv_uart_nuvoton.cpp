/*
 * Copyright (c) 2024 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/mcu.h>

/**
 * @file drv_uart_nuvoton.cpp
 * @brief UART target-specific driver source file for Nuvoton.
 */

#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY) || defined(__M25x_FAMILY) || defined(__MA35H0_FAMILY)

#include <yss.h>
#include <drv/peripheral.h>
#include <targets/nuvoton/NuvotonUart.h>
#include <yss/scheduler.h>
#include <yss/reg.h>

#pragma GCC optimize("O1")

NuvotonUart::NuvotonUart(const Drv::setup_t drvSetup, const setup_t setup) : Uart(drvSetup)
{
	mDev = setup.dev;
	mTxDmaInfo = setup.txDmaInfo;
	mTxDma = nullptr;
}

error_t NuvotonUart::initialize(config_t config)
{
	error_t result;
	uint32_t stopbit, parity;

	if(config.mode == MODE_ONE_WIRE)
		return error_t::NOT_SUPPORTED_YET;
	
	// Configure baudrate.
	result = changeBaudrate(config.baudrate);
	if(result != error_t::ERROR_NONE)
		return result;

	// Configure data length to 8 bits.
	setFieldData(mDev->LINE, UART_LINE_WLS_Msk, 0x3, UART_LINE_WLS_Pos);
	
	// Configure stop bits.
	switch(config.stopbit)
	{
	case STOP_1BIT :
		stopbit =  0;
		break;
	
	default :
	case STOP_2BIT :
		stopbit =  1;
		break;
	}

	// Configure parity bit.
	switch(config.parity)
	{
	case Uart::PARITY_NONE :
		parity = 0x00;
		break;
	
	case Uart::PARITY_ODD :
		parity = 0x01;
		break;
	
	case Uart::PARITY_EVEN :
		parity = 0x03;
		break;
	
	case Uart::PARITY_MARK :
		parity = 0x05;
		break;
	
	case Uart::PARITY_SPACE :
		parity = 0x07;
		break;
	}

	setThreeFieldsData(mDev->LINE,	UART_LINE_NSB_Msk, config.stopbit, UART_LINE_NSB_Pos,
									UART_LINE_PBE_Msk | UART_LINE_EPE_Msk | UART_LINE_SPE_Msk, parity, UART_LINE_PBE_Pos,
									UART_LINE_WLS_Msk, 0x3, UART_LINE_WLS_Pos);
	
	if(config.mode != MODE_TX_ONLY)
	{
		// Enable RX interrupts.
		setBitData(mDev->INTEN, true, UART_INTEN_RDAIEN_Pos);
		setBitData(mDev->INTEN, true, UART_INTEN_RLSIEN_Pos);

		// Configure receive buffer.
		if(config.rcvBuf == nullptr)
		{
			if(mRcvBuf == nullptr)
				delete mRcvBuf;

			mRcvBuf = new int8_t[config.rcvBufSize];
		}
		else
			mRcvBuf = (int8_t*)config.rcvBuf;

		mRcvBufSize = config.rcvBufSize;
	}
	
	if(config.mode != MODE_RX_ONLY && mTxDma == nullptr)
	{
		mTxDma = yss::allocateDma();
		if(mTxDma == nullptr)
			return error_t::DMA_ALLOCATION_FAILED;

		mTxDma->setSource(mTxDmaInfo.src);
	}

	mMode = config.mode;

	return error_t::ERROR_NONE;
}

error_t NuvotonUart::changeBaudrate(int32_t baud)
{
	int32_t  clk = Drv::getClockFrequency(), brd;
	
	brd = clk / baud;
	brd -= 2;

	if(brd > 0xFFFF || brd < 0)
		return error_t::WRONG_CONFIG;
	
	setTwoFieldsData(mDev->BAUD,	UART_BAUD_BRD_Msk, brd, UART_BAUD_BRD_Pos,
									UART_BAUD_BAUDM0_Msk | UART_BAUD_BAUDM1_Msk, 3, UART_BAUD_BAUDM0_Pos);

	return error_t::ERROR_NONE;
}

/**
 * @details Transmits `size` bytes from `src` over the Nuvoton UART peripheral using TX PDMA.
 *          On MA35H0 (`__MA35H0_FAMILY`), leading unaligned bytes (up to 3 bytes) are written directly
 *          to `mDev->DAT` so that the PDMA source address (`cSrc`) is 4-byte aligned. On Cortex-A35
 *          (`YSS__CORE_CA35_H_GENERIC`), cleans the D-Cache for `src` and executes `__DSB()` before
 *          enabling `UART_INTEN_TXPDMAEN_Pos`. Yields the current thread until both PDMA completion
 *          and UART transmitter-empty (`UART_INTSTS_TXENDIF_Msk`) are asserted, then disables TX PDMA.
 * @see NuvotonUart::transmit(int8_t data, uint32_t timeout)
 * @see Drv::cleanDCache()
 * @todo Implement timeout handling using the `timeout` parameter.
 * @bug None.
 */
error_t NuvotonUart::transmit(void *src, int32_t  size, uint32_t timeout)
{
	if(size == 0)
		return error_t::ERROR_NONE;

	uint8_t *cSrc = (uint8_t *)src;

#if defined(__MA35H0_FAMILY)
	// MA35H0 PDMA requires the source address (SA) to be 4-byte aligned in UART Advanced Mode.
	// Send the leading 1~3 unaligned bytes directly via the UART TX FIFO (16-byte depth).
	while (((uintptr_t)cSrc & 0x3) && size > 0)
	{
		mDev->DAT = *cSrc++;
		size--;
	}
	if (size == 0)
	{
		while (~mDev->INTSTS & UART_INTSTS_TXENDIF_Msk)
			thread::yield();
		return error_t::ERROR_NONE;
	}
#endif

#if defined(YSS__CORE_CA35_H_GENERIC)
	// Clean D-Cache so PDMA reads up-to-date transmit data from main memory
	cleanDCache(src, size);
#endif

	// Prepare TX PDMA channel with the (aligned) buffer pointer and remaining byte count
	mTxDma->ready(mTxDmaInfo, cSrc, size);

#if defined(YSS__CORE_CA35_H_GENERIC)
	// Ensure cache maintenance and PDMA descriptor writes complete before enabling TX PDMA
	__DSB();
#endif
	setBitData(mDev->INTEN, true, UART_INTEN_TXPDMAEN_Pos);

	// Wait until both the PDMA transfer and UART shift-register transmission finish
	while (!mTxDma->isComplete() || ~mDev->INTSTS & UART_INTSTS_TXENDIF_Msk)
		thread::yield();

	// Disable UART TX PDMA request
	setBitData(mDev->INTEN, false, UART_INTEN_TXPDMAEN_Pos);

	return error_t::ERROR_NONE;
}

/**
 * @details Writes a single byte directly into the UART data register (`mDev->DAT`) and yields the
 *          current thread until the transmit-end flag (`UART_INTSTS_TXENDIF_Msk`) indicates that
 *          the byte has finished shifting out.
 * @see NuvotonUart::transmit(void *src, int32_t size, uint32_t timeout)
 * @todo Implement timeout handling using the `timeout` parameter.
 * @bug None.
 */
error_t NuvotonUart::transmit(int8_t data, uint32_t timeout)
{
	// Write byte directly into the UART TX FIFO/data register
	mDev->DAT = data;

	// Yield until the transmitter shift register completes sending the byte
	while (~mDev->INTSTS & UART_INTSTS_TXENDIF_Msk)
		thread::yield();

	return error_t::ERROR_NONE;
}

void NuvotonUart::isr(void)
{
	uint32_t sr = mDev->FIFOSTS;

	if(sr & (UART_FIFOSTS_FEF_Msk | UART_FIFOSTS_PEF_Msk))
	{
		if(sr & UART_FIFOSTS_FEF_Msk && mIsrHandler.frameError)
			mIsrHandler.frameError();
		if(sr & UART_FIFOSTS_PEF_Msk && mIsrHandler.parityError)
			mIsrHandler.parityError();

		mDev->DAT;
		mDev->FIFOSTS = sr;
	}
	else
	{
		sr = mDev->INTSTS;
		if(sr & UART_INTSTS_RDAINT_Msk)
		{
			if(mIsrHandler.dataRx)
				mIsrHandler.dataRx(mDev->DAT);
			else
				push(mDev->DAT);
		}
	}
}
#endif

