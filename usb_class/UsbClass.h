/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_USB_CLASS__H_
#define YSS_USB_CLASS__H_

#include <stdint.h>
#include <yss/error.h>
#include <yss/scheduler.h>

class Usbd;

/**
 * @file UsbClass.h
 * @brief Base USB device class driver definitions and standard descriptor structures.
 * @author Yoon-Ki Hong
 */

/**
 * @class UsbClass
 * @brief Abstract base class for implementing USB device classes (e.g., CDC, Dual CDC, Audio 1.0).
 * @author Yoon-Ki Hong
 * @note
 * Defines packed USB 2.0 standard descriptor structures, helper initializers, string descriptor
 * encoding, and an asynchronous `Trigger`-driven SETUP packet dispatcher (`process()`).
 * Concrete USB class drivers derive from `UsbClass` and implement the endpoint descriptor queries
 * and descriptor/class-specific control transfer handlers.
 */
class UsbClass
{
public :
/* ignore some GCC warnings */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wattributes"
	/**
	 * @struct request_t
	 * @brief 8-byte USB Control Transfer SETUP packet layout.
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint16_t wRequest;   ///< Packed `bmRequestType` (LSB) and `bRequest` (MSB).
		uint16_t wValue;     ///< Request-specific value parameter.
		uint16_t wIndex;     ///< Request-specific index or offset parameter.
		uint16_t wLength;    ///< Number of bytes to transfer during the data stage.
	}request_t __attribute__ ((__packed__));

	/**
	 * @struct devDesc_t
	 * @brief Standard 18-byte USB Device Descriptor (type `0x01`).
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t bLength;             ///< Size of descriptor in bytes (18).
		uint8_t bDescriptorType;     ///< Device descriptor type (`0x01`).
		uint16_t bcdUSB;             ///< USB specification release number in BCD (e.g., `0x0200`).
		uint8_t bDeviceClass;        ///< Device class code.
		uint8_t bDeviceSubclass;     ///< Device subclass code.
		uint8_t bDeviceProtocol;     ///< Device protocol code.
		uint8_t bMaxPacketSize0;     ///< Maximum packet size for Endpoint 0.
		uint16_t idVendor;           ///< USB Vendor ID (VID).
		uint16_t idProduct;          ///< USB Product ID (PID).
		uint16_t bcdDevice;          ///< Device release number in BCD.
		uint8_t iManufacturer;       ///< Index of manufacturer string descriptor.
		uint8_t iProduct;            ///< Index of product string descriptor.
		uint8_t iSerialNumber;       ///< Index of serial number string descriptor.
		uint8_t bNumConfigurations;  ///< Number of supported configurations.
	}devDesc_t __attribute__ ((__packed__));

	/**
	 * @struct devQualifier_t
	 * @brief Standard 10-byte USB Device Qualifier Descriptor (type `0x06`).
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t bLength;             ///< Size of descriptor in bytes (10).
		uint8_t bDescriptorType;     ///< Device Qualifier descriptor type (`0x06`).
		uint16_t bcdUSB;             ///< USB specification release number in BCD.
		uint8_t bDeviceClass;        ///< Class code.
		uint8_t bDeviceSubclass;     ///< Subclass code.
		uint8_t bDeviceProtocol;     ///< Protocol code.
		uint8_t bMaxPacketSize0;     ///< Maximum packet size for Endpoint 0.
		uint8_t bNumConfigurations;  ///< Number of other-speed configurations.
		uint8_t Reserved;            ///< Reserved for future use (must be zero).
	}devQualifier_t __attribute__ ((__packed__));

	/**
	 * @struct confignDesc_t
	 * @brief Standard 9-byte USB Configuration Descriptor (type `0x02`).
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t bLength;             ///< Size of descriptor in bytes (9).
		uint8_t bDescriptorType;     ///< Configuration descriptor type (`0x02`).
		uint16_t wTotalLength;       ///< Total length of configuration, interface, and endpoint descriptors.
		uint8_t bNumInterfaces;      ///< Number of interfaces supported by this configuration.
		uint8_t bConfigurationValue; ///< Value passed to `SET_CONFIGURATION` to select this configuration.
		uint8_t bConfiguration;      ///< Index of string descriptor describing this configuration.
		uint8_t bmAttributes;        ///< Configuration power/wakeup characteristics bitmap.
		uint8_t bMaxPower;           ///< Maximum bus power consumption in 2 mA units.
	}confignDesc_t __attribute__ ((__packed__));

	/**
	 * @struct interfaceDesc_t
	 * @brief Standard 9-byte USB Interface Descriptor (type `0x04`).
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t bLength;             ///< Size of descriptor in bytes (9).
		uint8_t bDescriptorType;     ///< Interface descriptor type (`0x04`).
		uint8_t bInterfaceNumber;    ///< Zero-based interface index.
		uint8_t bAlternateSetting;   ///< Alternate setting selector value.
		uint8_t bNumEndpoints;       ///< Number of non-EP0 endpoints used by this interface.
		uint8_t bInterfaceClass;     ///< Interface class code.
		uint8_t bInterfaceSubClass;  ///< Interface subclass code.
		uint8_t bInterfaceProtocol;  ///< Interface protocol code.
		uint8_t iInterface;          ///< Index of string descriptor describing this interface.
	}interfaceDesc_t;

	/**
	 * @struct configurationAttribute_t
	 * @brief Packed USB Endpoint/Configuration attribute descriptor layout.
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t bLength;             ///< Size of descriptor in bytes.
		uint8_t bDescriptorType;     ///< Descriptor type code.
		uint8_t bEndpointAddress;    ///< Endpoint number and direction bit.
		uint8_t bmAttributes;        ///< Endpoint transfer attributes bitmap.
		uint16_t wMaxPacketSize;     ///< Maximum packet size in bytes.
		uint8_t bInterval;           ///< Polling interval in frames/microframes.
	}configurationAttribute_t __attribute__ ((__packed__));

	/**
	 * @struct epDesc_t
	 * @brief Standard 7-byte USB Endpoint Descriptor (type `0x05`).
	 * @author Yoon-Ki Hong
	 */
	typedef struct
	{
		uint8_t bLength;             ///< Size of descriptor in bytes (7).
		uint8_t bDescriptorType;     ///< Endpoint descriptor type (`0x05`).
		uint8_t bEndpointAddress;    ///< Endpoint address and direction (`DIR_OUT` or `DIR_IN`).
		uint8_t bmAttributes;        ///< Endpoint transfer type (`epTransferType_t`) and sync/usage bits.
		uint16_t wMaxPacketSize;     ///< Maximum packet payload size in bytes.
		uint8_t bInterval;           ///< Polling interval for interrupt/isochronous endpoints.
	}epDesc_t __attribute__ ((__packed__));
#pragma GCC diagnostic pop

	/**
	 * @brief Construct a UsbClass base instance and register its internal SETUP processing trigger.
	 * @author Yoon-Ki Hong
	 */
	UsbClass(void);

	/**
	 * @brief Latch an incoming 8-byte USB SETUP packet and trigger asynchronous control processing.
	 * @param[in] data Pointer to the 8-byte SETUP packet buffer (4-byte aligned).
	 * @note Safe to invoke from a USBD ISR; defers parsing to `process()` via `trigger::run()`.
	 * @author Yoon-Ki Hong
	 */
	void handleRxSetupPacket(void *data);

	/**
	 * @brief Bind this USB class instance to a hardware `Usbd` controller driver.
	 * @param[in] usbd Pointer to the target `Usbd` peripheral driver.
	 * @author Yoon-Ki Hong
	 */
	void setUsbd(Usbd *usbd);

	/**
	 * @brief Decode and dispatch the latched USB SETUP packet on Endpoint 0.
	 * @note Executed in thread context by the internal scheduler trigger.
	 * @author Yoon-Ki Hong
	 */
	void process(void);

	/**
	 * @brief Return the number of received data bytes currently available.
	 * @return Received byte count.
	 * @author Yoon-Ki Hong
	 */
	uint32_t getRxDataCount(void);

	/**
	 * @brief Populate an endpoint descriptor for the specified class endpoint index.
	 * @param[in] index Zero-based endpoint index within this USB class.
	 * @param[out] des Pointer to the `epDesc_t` structure to populate.
	 * @return `true` if @p index is valid and @p des was filled; `false` otherwise.
	 * @author Yoon-Ki Hong
	 */
	virtual bool getEpDescriptor(uint8_t index, epDesc_t *des) = 0;

	/**
	 * @brief Return the number of non-EP0 endpoints required by this USB class.
	 * @return Number of endpoints used by the class.
	 * @author Yoon-Ki Hong
	 */
	virtual uint8_t getUsingEpCount(void) = 0;

	/**
	 * @brief Handle USB bus wakeup events when resuming from suspend state.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleWakeup(void) = 0;

protected :
	/**
	 * @enum epDir_t
	 * @brief USB endpoint transfer direction bitmask for `bEndpointAddress`.
	 * @author Yoon-Ki Hong
	 */
	typedef enum
	{
		DIR_OUT = 0x00,              ///< OUT endpoint (Host to Device).
		DIR_IN = 0x80                ///< IN endpoint (Device to Host).
	}epDir_t;

	/**
	 * @enum epTransferType_t
	 * @brief USB endpoint transfer type values for `bmAttributes[1:0]`.
	 * @author Yoon-Ki Hong
	 */
	typedef enum
	{
		TYPE_CONTROL = 0,            ///< Control transfer endpoint.
		TYPE_ISOCHRONOUS,            ///< Isochronous transfer endpoint.
		TYPE_BULK,                   ///< Bulk transfer endpoint.
		TYPE_INTERRUPT,              ///< Interrupt transfer endpoint.
	}epTransferType_t;

	uint8_t mSetupData[8]; ///< Buffered 8-byte SETUP packet received on Endpoint 0.
	Usbd *mUsbd;           ///< Pointer to the bound USB device controller driver.

	/**
	 * @brief Initialize an `epDesc_t` structure with standard length (`0x07`) and type (`0x05`).
	 * @param[out] des Pointer to the endpoint descriptor to initialize.
	 * @author Yoon-Ki Hong
	 */
	void getEmptyEpDescriptor(epDesc_t *des);

	/**
	 * @brief Initialize a `devDesc_t` structure with standard length (`0x12`), type (`0x01`), and USB 2.0 BCD (`0x0200`).
	 * @param[out] des Pointer to the device descriptor to initialize.
	 * @author Yoon-Ki Hong
	 */
	void getEmptyDeviceDescriptor(devDesc_t *des);

	/**
	 * @brief Initialize a `confignDesc_t` structure with standard length (`0x09`) and type (`0x02`).
	 * @param[out] des Pointer to the configuration descriptor to initialize.
	 * @author Yoon-Ki Hong
	 */
	void getEmptyConfigDescriptor(confignDesc_t *des);

	/**
	 * @brief Initialize an `interfaceDesc_t` structure with standard length (`0x09`) and type (`0x04`).
	 * @param[out] des Pointer to the interface descriptor to initialize.
	 * @author Yoon-Ki Hong
	 */
	void getEmptyInterfaceDescriptor(interfaceDesc_t *des);

	/**
	 * @brief Encode a null-terminated ASCII string into a USB UTF-16LE String Descriptor (type `0x03`).
	 * @param[out] des Destination buffer receiving the USB string descriptor (at least `2 + 2 * strlen(src)` bytes).
	 * @param[in] src Null-terminated ASCII source string (length 1 to 125 characters).
	 * @return `true` on success; `false` if @p src is empty or longer than 125 characters.
	 * @author Yoon-Ki Hong
	 */
	bool generateStringDescriptor(uint8_t *des, char *src);

	/**
	 * @brief Query the number of buffered OUT bytes waiting on the specified endpoint.
	 * @param[in] ep OUT endpoint number.
	 * @return Number of received bytes available on @p ep.
	 * @author Yoon-Ki Hong
	 */
	uint32_t getOutRxDataSize(uint8_t ep);

private :
	threadId_t mTriggerId; ///< Scheduler trigger ID executing `process()` on incoming SETUP packets.

	/**
	 * @brief Handle standard `GET_DESCRIPTOR (Device)` request on EP0.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleGetDeviceDescriptor(void) = 0;

	/**
	 * @brief Handle standard `GET_DESCRIPTOR (Configuration)` request on EP0.
	 * @param[in] size Maximum descriptor byte length requested by the host (`wLength`).
	 * @author Yoon-Ki Hong
	 */
	virtual void handleGetConfigDescriptor(uint16_t size) = 0;

	/**
	 * @brief Handle standard `GET_DESCRIPTOR (Device Qualifier)` request on EP0.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleGetDeviceQualifierDescriptor(void) = 0;

	/**
	 * @brief Handle standard `GET_DESCRIPTOR (String)` request on EP0.
	 * @param[in] index String descriptor index requested by the host.
	 * @param[in] size Maximum descriptor byte length requested by the host (`wLength`).
	 * @author Yoon-Ki Hong
	 */
	virtual void handleGetStringDescriptor(uint8_t index, uint16_t size) = 0;

	/**
	 * @brief Handle standard `SET_CONFIGURATION` request on EP0.
	 * @param[in] value Configuration value selected by the host (`wValue`).
	 * @author Yoon-Ki Hong
	 */
	virtual void handleSetConfiguration(uint16_t value) = 0;

	/**
	 * @brief Handle class-specific SETUP requests (`bmRequestType[6:5] == 0x20`) on EP0.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleClassSpecificRequest(void) = 0;
};

#endif


