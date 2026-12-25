/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// USB Dual CDC virtual COM port base driver implementation.

#include <usb_class/DualCdc.h>
#include <drv/Usbd.h>
#include <string.h>

#pragma GCC optimize("O1")

/**
 * @details Clears callbacks and DTE/RTS flags for both channels, initializes default line
 *          coding (9600 bps, 1 stop bit, no parity, 7 data bits) on both channels, and zeroes `mConfig`.
 */
DualCdc::DualCdc(void)
{
	mCallback_handleLineCode0 = nullptr;
	mCallback_handleLineCode1 = nullptr;
	mDte0 = mRts0 = false;
	mDte1 = mRts1 = false;
	mLineCoding0.dwDTERate = 9600;
	mLineCoding0.bCharFormat = STOP_1BIT;
	mLineCoding0.bParityType = PARITY_NONE;
	mLineCoding0.bDataBits = 7;

	mLineCoding1 = mLineCoding0;

	memset(&mConfig, 0x00, sizeof(mConfig));
}

/**
 * @details Copies @p config into `mConfig` and returns `error_t::ERROR_NONE`.
 */
error_t DualCdc::initialize(const config_t &config)
{
	mConfig = config;

	return error_t::ERROR_NONE;
}

/**
 * @details Reports 6 active endpoints (3 per CDC channel) to the USBD stack.
 */
uint8_t DualCdc::getUsingEpCount(void)
{
	return 6;
}

/**
 * @details Default no-op wakeup handler.
 */
void DualCdc::handleWakeup(void)
{
	
}

/**
 * @details Acknowledges the host's `SET_CONFIGURATION` request by sending a status ZLP on EP0.
 */
void DualCdc::handleSetConfiguration(uint16_t __attribute__((unused))value)
{
	mUsbd->lock();
	mUsbd->send(0, 0, 0, true);
	mUsbd->unlock();
}

/**
 * @details Populates @p des with standard CDC class-specific descriptor length (`0x05`) and
 *          type (`0x24`), zeroing subtype and BCD version fields.
 */
void DualCdc::getEmptyCsInterfaceDescriptor(csInterfaceDesc_t *des)
{
	*des = 
	{
		0x05,	// bLength (5 bytes)
		0x24,	// bDescriptorType (CS_INTERFACE)
		0,		// bDescriptorSubtype
		0,		// bcdCDC
	};
}

/**
 * @details Stores the Channel 0 line-coding notification callback in `mCallback_handleLineCode0`.
 */
void DualCdc::setCallbackLineCodeHandler0(void (*func)(lineCoding_t lineCode))
{
	mCallback_handleLineCode0 = func;
}

/**
 * @details Stores the Channel 1 line-coding notification callback in `mCallback_handleLineCode1`.
 */
void DualCdc::setCallbackLineCodeHandler1(void (*func)(lineCoding_t lineCode))
{
	mCallback_handleLineCode1 = func;
}

/**
 * @details Acquires the `Usbd` mutex and transmits @p size bytes on Channel 0 (`mBulkInEpNum0`).
 * @see DualCdc::isClearToSend0()
 */
error_t DualCdc::send0(void *src, uint32_t size)
{
	mUsbd->lock();
	mUsbd->send(mBulkInEpNum0, src, size);
	mUsbd->unlock();

	return error_t::ERROR_NONE;
}

/**
 * @details Casts @p src to `void*` and delegates to `DualCdc::send0(void *, uint32_t)`.
 */
error_t DualCdc::send0(const void *src, uint32_t size)
{
	return send0((void*)src, size);
}

/**
 * @details Acquires the `Usbd` mutex and transmits @p size bytes on Channel 1 (`mBulkInEpNum1`).
 * @see DualCdc::isClearToSend1()
 */
error_t DualCdc::send1(void *src, uint32_t size)
{
	mUsbd->lock();
	mUsbd->send(mBulkInEpNum1, src, size);
	mUsbd->unlock();

	return error_t::ERROR_NONE;
}

/**
 * @details Const-buffer transmit overload for Channel 1.
 * @bug Delegates to `send0()` instead of `send1()`, transmitting Channel 1 data on Channel 0.
 * @see DualCdc::send1(void *, uint32_t)
 */
error_t DualCdc::send1(const void *src, uint32_t size)
{
	return send0((void*)src, size);
}

/**
 * @details Returns `true` when both `mDte0` and `mRts0` are asserted on Channel 0.
 */
bool DualCdc::isClearToSend0(void)
{
	return mDte0 && mRts0;
}

/**
 * @details Returns `true` when both `mDte1` and `mRts1` are asserted on Channel 1.
 */
bool DualCdc::isClearToSend1(void)
{
	return mDte1 && mRts1;
}

/**
 * @details Queries the number of received bytes waiting on Channel 0 (`mBulkOutEpNum0`).
 */
uint32_t DualCdc::getRxDataCount0(void)
{
	return getOutRxDataSize(mBulkOutEpNum0);
}

/**
 * @details Queries the number of received bytes waiting on Channel 1 (`mBulkOutEpNum1`).
 */
uint32_t DualCdc::getRxDataCount1(void)
{
	return getOutRxDataSize(mBulkOutEpNum1);
}

/**
 * @details Copies @p size bytes from Channel 0 (`mBulkOutEpNum0`) into @p des.
 */
error_t DualCdc::getRxData0(void *des, uint32_t size)
{
	return mUsbd->getOutRxData(mBulkOutEpNum0, des, size);
}

/**
 * @details Copies @p size bytes from Channel 1 (`mBulkOutEpNum1`) into @p des.
 */
error_t DualCdc::getRxData1(void *des, uint32_t size)
{
	return mUsbd->getOutRxData(mBulkOutEpNum1, des, size);
}

/**
 * @details Dispatches USB Dual CDC class-specific control requests on Endpoint 0 based on
 *          `wIndex` (`mSetupData[4]`, where interface `0` maps to Channel 0 and interface `2`
 *          maps to Channel 1):
 *          - `0x21` (`GET_LINE_CODING`, IN): returns the 7-byte line coding structure.
 *          - `0x22` (`SET_CONTROL_LINE_STATE`, OUT): updates DTE/RTS flags for the targeted
 *            channel and sends a status ZLP.
 *          - `0x20` (`SET_LINE_CODING`, OUT): receives the 7-byte payload, updates the targeted
 *            channel's `lineCoding_t`, and invokes its registered callback.
 *          - Stalls EP0 on unrecognized interface indices or request codes.
 * @bug In `GET_LINE_CODING` (`0x21`), the branch for interface `2` (Channel 1) transmits
 *      `&mLineCoding0` instead of `&mLineCoding1`.
 * @see UsbClass::process(), DualCdc::setCallbackLineCodeHandler0(), DualCdc::setCallbackLineCodeHandler1()
 */
void DualCdc::handleClassSpecificRequest(void)
{
	uint8_t rcvSize;

	if(mSetupData[0] & 0x80) // Device to Host (IN)
	{
		switch(mSetupData[1])
		{
		case 0x21 : // GET_LINE_CODING
			if(mSetupData[4] == 0)
			{
				// Interface 0 (Channel 0)
				mUsbd->lock();
				mUsbd->send(0, &mLineCoding0, 7, true);
				mUsbd->unlock();
			}
			else if(mSetupData[4] == 2)
			{
				// Interface 2 (Channel 1)
				mUsbd->lock();
				mUsbd->send(0, &mLineCoding0, 7, true);
				mUsbd->unlock();
			}
			else
			{
				// Unknown interface index: STALL EP0.
				mUsbd->lock();
				mUsbd->stall(0);
				mUsbd->unlock();
			}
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
			if(mSetupData[4] == 0)
			{
				// Update Channel 0 DTE/RTS flags.
				mDte0 = mSetupData[2] & 0x01;
				mRts0 = (mSetupData[2] >> 1) & 0x01;
			}
			else if(mSetupData[4] == 2)
			{
				// Update Channel 1 DTE/RTS flags.
				mDte1 = mSetupData[2] & 0x01;
				mRts1 = (mSetupData[2] >> 1) & 0x01;
			}
			mUsbd->send(0, 0, 0, true); // Acknowledge with status ZLP.
			mUsbd->unlock();
			break;
		
		case 0x20 : // SET_LINE_CODING
			// Prepare to receive the 7-byte line coding payload from the host.
			mUsbd->flushSetupOutData();
			
			mUsbd->lock();
			mUsbd->send(0, 0, 0, true);
			mUsbd->unlock();
			
			if(mUsbd->waitUntilRxSetupOutData(200) == error_t::ERROR_NONE)
			{
				rcvSize = mUsbd->getSetupOutDataSize();
				if(rcvSize == 7)
				{
					if(mSetupData[4] == 0)
					{
						// Apply Channel 0 line coding and invoke user callback.
						memcpy(&mLineCoding0, mUsbd->getSetupOutDataPointer(), rcvSize);

						if(mCallback_handleLineCode0)
							mCallback_handleLineCode0(mLineCoding0);
					}
					else if(mSetupData[4] == 2)
					{
						// Apply Channel 1 line coding and invoke user callback.
						memcpy(&mLineCoding1, mUsbd->getSetupOutDataPointer(), rcvSize);

						if(mCallback_handleLineCode1)
							mCallback_handleLineCode1(mLineCoding1);
					}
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


