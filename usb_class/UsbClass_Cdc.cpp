/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// USB CDC (Communications Device Class) virtual COM port base driver implementation.

#include <usb_class/Cdc.h>
#include <drv/Usbd.h>
#include <string.h>

#pragma GCC optimize("O1")

/**
 * @details Clears callback and DTE/RTS flags, initializes default line coding (9600 bps,
 *          1 stop bit, no parity, 7 data bits), and zeroes `mConfig`.
 */
Cdc::Cdc(void)
{
	mCallback_handleLineCode = nullptr;
	mDte = mRts = false;
	mLineCoding.dwDTERate = 9600;
	mLineCoding.bCharFormat = STOP_1BIT;
	mLineCoding.bParityType = PARITY_NONE;
	mLineCoding.bDataBits = 7;

	memset(&mConfig, 0x00, sizeof(mConfig));
}

/**
 * @details Copies @p config into `mConfig` and returns `error_t::ERROR_NONE`.
 */
error_t Cdc::initialize(const config_t &config)
{
	mConfig = config;

	return error_t::ERROR_NONE;
}

/**
 * @details Reports 3 active endpoints (Interrupt IN, Bulk IN, Bulk OUT) to the USBD stack.
 */
uint8_t Cdc::getUsingEpCount(void)
{
	return 3;
}

/**
 * @details Default no-op wakeup handler.
 */
void Cdc::handleWakeup(void)
{
	
}

/**
 * @details Acknowledges the host's `SET_CONFIGURATION` request by sending a zero-length
 *          status packet on Endpoint 0 while holding the `Usbd` mutex.
 */
void Cdc::handleSetConfiguration(uint16_t __attribute__((unused))value)
{
	mUsbd->lock();
	mUsbd->send(0, 0, 0, true);
	mUsbd->unlock();
}

/**
 * @details Populates @p des with standard CDC class-specific descriptor length (`0x05`) and
 *          type (`0x24`), zeroing subtype and BCD version fields.
 */
void Cdc::getEmptyCsInterfaceDescriptor(csInterfaceDesc_t *des)
{
	*des = 
	{
		0x05,	// bLength (5 bytes)
		0x24,	// bDescriptorType (CS_INTERFACE)
		0,		// bDescriptorSubtype
		0		// bcdCDC
	};
}

/**
 * @details Stores the user line-coding notification callback in `mCallback_handleLineCode`.
 */
void Cdc::setCallbackLineCodeHandler(void (*func)(lineCoding_t lineCode))
{
	mCallback_handleLineCode = func;
}

/**
 * @details Acquires the `Usbd` mutex and transmits @p size bytes from @p src over `mBulkInEpNum`.
 * @see Cdc::isClearToSend()
 */
error_t Cdc::send(void *src, uint32_t size)
{
	mUsbd->lock();
	mUsbd->send(mBulkInEpNum, src, size);
	mUsbd->unlock();

	return error_t::ERROR_NONE;
}

/**
 * @details Casts @p src to `void*` and delegates to `Cdc::send(void *, uint32_t)`.
 */
error_t Cdc::send(const void *src, uint32_t size)
{
	return send((void*)src, size);
}

/**
 * @details Returns `true` when either DTE or RTS has been asserted by the host via
 *          `SET_CONTROL_LINE_STATE`.
 * @see Cdc::handleClassSpecificRequest()
 */
bool Cdc::isClearToSend(void)
{
	return mDte || mRts;
}

/**
 * @details Queries the number of received bytes waiting on `mBulkOutEpNum`.
 */
uint32_t Cdc::getRxDataCount(void)
{
	return getOutRxDataSize(mBulkOutEpNum);
}

/**
 * @details Copies @p size bytes from `mBulkOutEpNum` into @p des via `Usbd::getOutRxData()`.
 */
error_t Cdc::getRxData(void *des, uint32_t size)
{
	return mUsbd->getOutRxData(mBulkOutEpNum, des, size);
}

/**
 * @details Handles USB CDC ACM class-specific control requests on Endpoint 0:
 *          - `0x21` (`GET_LINE_CODING`, IN): returns the 7-byte `mLineCoding` structure.
 *          - `0x22` (`SET_CONTROL_LINE_STATE`, OUT): updates `mDte` (bit 0) and `mRts` (bit 1)
 *            from `wValue` and acknowledges with a ZLP.
 *          - `0x20` (`SET_LINE_CODING`, OUT): flushes setup OUT buffer, waits up to 200 ms for
 *            the 7-byte line coding payload, updates `mLineCoding`, and invokes
 *            `mCallback_handleLineCode` if registered.
 *          - Stalls EP0 for any unrecognized class request.
 * @see UsbClass::process(), Cdc::setCallbackLineCodeHandler()
 */
void Cdc::handleClassSpecificRequest(void)
{
	uint8_t rcvSize;

	if(mSetupData[0] & 0x80) // Device to Host (IN)
	{
		switch(mSetupData[1])
		{
		case 0x21 : // GET_LINE_CODING
			mUsbd->lock();
			mUsbd->send(0, &mLineCoding, 7, true);
			mUsbd->unlock();
			break;

		default :
			// Unsupported class IN request: STALL EP0.
			mUsbd->lock();
			mUsbd->stall(0);
			mUsbd->unlock();
			break;
		}
	}
	else // Host to Device (OUT)
	{
		switch(mSetupData[1])
		{
		case 0x22 : // SET_CONTROL_LINE_STATE
			mUsbd->lock();
			mDte = mSetupData[2] & 0x01;
			mRts = (mSetupData[2] >> 1) & 0x01;
			mUsbd->send(0, 0, 0, true); // Acknowledge with status ZLP.
			mUsbd->unlock();
			break;
		
		case 0x20 : // SET_LINE_CODING
			// Prepare to receive the 7-byte line coding data stage from the host.
			mUsbd->flushSetupOutData();
			
			mUsbd->lock();
			mUsbd->send(0, 0, 0, true);
			mUsbd->unlock();
			
			if(mUsbd->waitUntilRxSetupOutData(200) == error_t::ERROR_NONE)
			{
				rcvSize = mUsbd->getSetupOutDataSize();
				if(rcvSize == 7)
				{
					memcpy(&mLineCoding, mUsbd->getSetupOutDataPointer(), rcvSize);

					// Notify application of updated serial parameters.
					if(mCallback_handleLineCode)
						mCallback_handleLineCode(mLineCoding);
				}
			}
			break;
		
		default :
			// Unsupported class OUT request: STALL EP0.
			mUsbd->lock();
			mUsbd->stall(0);
			mUsbd->unlock();
			break;
		}
	}
}


