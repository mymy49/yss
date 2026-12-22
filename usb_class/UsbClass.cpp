/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// Base USB class driver implementation.

#include <usb_class/UsbClass.h>
#include <drv/Usbd.h>
#include <yss/debug.h>
#include <string.h>

#pragma GCC optimize("O1")

/**
 * @details Static scheduler trigger adapter that casts @p var back to `UsbClass*` and invokes
 *          `UsbClass::process()` in thread context whenever a SETUP packet is received.
 * @see UsbClass::handleRxSetupPacket(), UsbClass::process()
 */
static void trigger_process(void *var)
{
	UsbClass *obj = (UsbClass*)var;

	obj->process();
}

/**
 * @details Initializes `mUsbd` to `nullptr` and registers `trigger_process` as a one-shot
 *          scheduler trigger with a 512-byte stack for deferred SETUP packet handling.
 */
UsbClass::UsbClass(void)
{
	mUsbd = nullptr;

	mTriggerId = trigger::add(trigger_process, this, 512);
}

/**
 * @details Stores the target USB device controller driver pointer in `mUsbd`.
 */
void UsbClass::setUsbd(Usbd *usbd)
{
	mUsbd = usbd;
}

/**
 * @details Copies the 8-byte SETUP packet as two 32-bit words into `mSetupData` and fires
 *          `mTriggerId` via `trigger::run()` so `process()` handles the request outside ISR context.
 * @see UsbClass::process()
 */
void UsbClass::handleRxSetupPacket(void *data)
{
	uint32_t *des = (uint32_t*)mSetupData, *src = (uint32_t*)data;
	
	// Copy 8-byte SETUP packet into internal buffer using two 32-bit transfers.
	*des++ = *src++;
	*des++ = *src++;
	
	// Dispatch deferred control-transfer handling in trigger thread context.
	trigger::run(mTriggerId);
}

/**
 * @details Queries the bound `Usbd` controller for the number of pending OUT bytes on @p ep.
 */
uint32_t UsbClass::getOutRxDataSize(uint8_t ep)
{
	return mUsbd->getOutRxDataSize(ep);
}

/**
 * @details Populates @p des with standard endpoint descriptor size (`0x07`), descriptor type
 *          (`0x05`), and zeroes all remaining fields.
 */
void UsbClass::getEmptyEpDescriptor(epDesc_t *des)
{
	*des = 
	{
		0x07,	// bLength (7 bytes)
		0x05,	// bDescriptorType (ENDPOINT)
		0,		// bEndpointAddress
		0,		// bmAttributes
		0,		// wMaxPacketSize
		0		// bInterval
	};
}

/**
 * @details Populates @p des with standard device descriptor size (`0x12`), descriptor type
 *          (`0x01`), USB 2.0 BCD (`0x0200`), and zeroes all remaining fields.
 */
void UsbClass::getEmptyDeviceDescriptor(devDesc_t *des)
{
	*des = 
	{
		0x12,		// bLength (18 bytes)
		0x01,		// bDescriptorType (DEVICE)
		0x0200,		// bcdUSB (USB 2.0)
		0,			// bDeviceClass
		0,			// bDeviceSubclass
		0,			// bDeviceProtocol
		0,			// bMaxPacketSize0
		0,			// idVendor
		0,			// idProduct
		0,			// bcdDevice
		0,			// iManufacturer
		0,			// iProduct
		0,			// iSerialNumber
		0			// bNumConfigurations
	};
}

/**
 * @details Populates @p des with standard configuration descriptor size (`0x09`), descriptor
 *          type (`0x02`), and zeroes all remaining fields.
 */
void UsbClass::getEmptyConfigDescriptor(confignDesc_t *des)
{
	*des = 
	{
		0x09,	// bLength (9 bytes)
		0x02,	// bDescriptorType (CONFIGURATION)
		0,		// wTotalLength
		0,		// bNumInterfaces
		0,		// bConfigurationValue
		0,		// bConfiguration
		0,		// bmAttributes
		0		// bMaxPower
	};
}

/**
 * @details Populates @p des with standard interface descriptor size (`0x09`), descriptor type
 *          (`0x04`), and zeroes all remaining fields.
 */
void UsbClass::getEmptyInterfaceDescriptor(interfaceDesc_t *des)
{
	*des = 
	{
		0x09,	// bLength (9 bytes)
		0x04,	// bDescriptorType (INTERFACE)
		0,		// bInterfaceNumber
		0,		// bAlternateSetting
		0,		// bNumEndpoints
		0,		// bInterfaceClass
		0,		// bInterfaceSubClass
		0,		// bInterfaceProtocol
		0		// iInterface
	};
}

/**
 * @details Parses the 8-byte SETUP packet stored in `mSetupData` by inspecting `bmRequestType`
 *          type bits (`[6:5]`):
 *          - Standard requests (`0x00`): dispatches `GET_DESCRIPTOR` (Device, Configuration,
 *            Device Qualifier, String), `CLEAR_FEATURE`, `SET_ADDRESS` (sending status ZLP before
 *            applying the new address), `SET_CONFIGURATION`, and `SET_INTERFACE`; stalls EP0 on
 *            unrecognized standard requests.
 *          - Class-specific requests (`0x20`): delegates to `handleClassSpecificRequest()`.
 * @see UsbClass::handleRxSetupPacket(), UsbClass::handleClassSpecificRequest()
 */
void UsbClass::process(void)
{
	request_t *request = (request_t*)mSetupData;

	// Decode bmRequestType bits [6:5] (0x00 = Standard, 0x20 = Class).
	switch(mSetupData[0] & 0x60)
	{
	case 0x00 : // Standard Device Requests
		if(mSetupData[0] & 0x80) // Device to Host (IN)
		{
			switch(mSetupData[1])
			{
			case 0x06 : // GET_DESCRIPTOR
				switch(mSetupData[3])
				{
				case 0x01 : // Device Descriptor
					handleGetDeviceDescriptor();
					break;

				case 0x02 : // Configuration Descriptor
					handleGetConfigDescriptor(request->wLength);
					break;

				case 0x06 : // Device Qualifier Descriptor
					handleGetDeviceQualifierDescriptor();
					break;

				case 0x03 : // String Descriptor
					handleGetStringDescriptor(mSetupData[2], request->wLength);
					break;
					
				default :
					// Unsupported descriptor type: STALL EP0.
					mUsbd->lock();
					mUsbd->stall(0);
					mUsbd->unlock();
					break;
				}
				break;

			default :
				// Unsupported standard IN request: STALL EP0.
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
			case 0x01 : // CLEAR_FEATURE
				mUsbd->lock();
				mUsbd->clearFeature(mSetupData[4]);
				mUsbd->send(0, 0, 0, true); // Acknowledge with zero-length status packet.
				mUsbd->unlock();
				break;

			case 0x05 : // SET_ADDRESS
				// Send status ZLP before switching hardware USB address per USB 2.0 spec.
				mUsbd->lock();
				mUsbd->send(0, 0, 0, true);
				mUsbd->unlock();
				mUsbd->setAddress(request->wValue);
				break;

			case 0x09 : // SET_CONFIGURATION
				handleSetConfiguration(request->wValue);
				break;

			case 0x0B : // SET_INTERFACE
				mUsbd->lock();
				mUsbd->send(0, 0, 0, true); // Acknowledge with zero-length status packet.
				mUsbd->unlock();
				break;

			default :
				// Unsupported standard OUT request: STALL EP0.
				mUsbd->lock();
				mUsbd->stall(0);
				mUsbd->unlock();
				break;
			}
		}
		break;

	case 0x20 : // Class-specific Requests 
		handleClassSpecificRequest();
		break;
	}
}

/**
 * @details Encodes an ASCII C string into a USB String Descriptor (`bDescriptorType = 0x03`)
 *          by expanding each character into a 2-byte UTF-16LE code unit (ASCII byte followed
 *          by `0x00`). Fails and returns `false` if the string is empty or >= 126 characters
 *          (which would overflow the 1-byte `bLength` field).
 * @see UsbClass::handleGetStringDescriptor()
 */
bool UsbClass::generateStringDescriptor(uint8_t *des, char *src)
{
	uint8_t len = strlen(src);
	
	// Ensure string fits within the 255-byte USB string descriptor limit (2 + 2 * len <= 252).
	if(len > 0 && len < 126)
	{
		len *= 2;
		des[0] = len + 2;	// bLength
		des[1] = 0x03;		// bDescriptorType (STRING)

		// Expand each ASCII character to UTF-16LE.
		for(uint8_t i = 0; i < len; i+= 2)
		{
			des[2 + i] = *src++;
			des[3 + i] = 0;
		}

		return true;
	}
	else
	{
		return false;
	}
}
