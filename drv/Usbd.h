/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_USBD__H_
#define YSS_DRV_USBD__H_

#include <drv/peripherals.h>

#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY) || defined(__M251_SUBFAMILY)

typedef volatile USBD_T				YSS_USB_Device_TypeDef;
#define USBD_MAX_EP_COUNT			8

#else

#include <stdint.h>
typedef volatile uint32_t			YSS_USB_TypeDef;
typedef volatile uint32_t			YSS_USB_Device_TypeDef;
#define YSS_DRV_USBD_UNSUPPORTED

#endif

#include "Drv.h"
#include <yss/error.h>
#include <usb_class/UsbClass.h>

/**
 * @file Usbd.h
 * @brief USB Device (USBD) peripheral controller driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Usbd
 * @brief Low-level USB Device (USBD) peripheral controller driver class.
 *
 * Inherits from `Drv` and manages endpoint packet transmission/reception, control endpoint
 * setup transfers, endpoint STALL/halt handling, and host-assigned device addressing.
 * Protocol-specific USB device classes (e.g., CDC, DualCDC, Audio 1.0) inherit from
 * `UsbClass` and bind to `Usbd` via `initialize(UsbClass &)`.
 *
 * ### Initialization Example
 * @code
 * gpioA.setAsAltFunc(12, Gpio::PA12_USB_VBUS);
 * gpioA.setAsAltFunc(13, Gpio::PA13_USBD_DN);
 * gpioA.setAsAltFunc(14, Gpio::PA14_USBD_DP);
 * gpioA.setAsAltFunc(15, Gpio::PA15_USB_OTG_ID);
 *
 * usbd.enableClock();
 * UsbClass_NuvotonCdc cdc;
 * cdc.initialize(cdcConfig);
 * usbd.initialize(cdc);
 * usbd.enableInterrupt();
 * @endcode
 *
 * @warning Application code should interact with a concrete `UsbClass` implementation
 *          (under `usb_class/`) rather than calling low-level `Usbd` endpoint methods directly.
 * @note Supported on Nuvoton M480 / M4xx / M251 targets; on other targets
 *       `YSS_DRV_USBD_UNSUPPORTED` is defined.
 * @author Yoon-Ki Hong
 */
class Usbd : public Drv
{
public :
	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for the USBD driver.
	 */
	struct setup_t
	{
		YSS_USB_Device_TypeDef *dev; ///< Pointer to the hardware USB device peripheral register block.
	};

	/**
	 * @brief Constructs a Usbd driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup USBD-specific peripheral setup configuration.
	 */
	Usbd(const Drv::setup_t drvSetup, const setup_t setup);

	/**
	 * @brief Initializes the USB Device controller and binds it to a `UsbClass` protocol handler.
	 * @param[in] obj Reference to the `UsbClass` instance handling descriptors, setup, and endpoints.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initialize(UsbClass &obj);

	/**
	 * @brief Transmits a payload buffer on the specified USB IN endpoint.
	 * @param[in] ep Target IN endpoint number.
	 * @param[in] src Pointer to the source buffer to send.
	 * @param[in] size Number of bytes to send.
	 * @param[in] response If true, waits for host ACK completion before returning (default: false).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t send(uint8_t ep, void *src, uint16_t size, bool response = false);

	/**
	 * @brief Sets the STALL (halt) handshake condition on the specified endpoint.
	 * @param[in] ep Endpoint number to stall.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t stall(uint8_t ep);

	/**
	 * @brief Clears the STALL (halt) condition on the specified endpoint.
	 * @param[in] ep Endpoint number to un-stall (e.g., in response to `ClearFeature(ENDPOINT_HALT)`).
	 */
	void clearFeature(uint8_t ep);

	/**
	 * @brief Discards any buffered control-endpoint OUT setup data and clears the ready flag.
	 */
	void flushSetupOutData(void);

	/**
	 * @brief Sets the host-assigned USB device address (1–127) after the SET_ADDRESS status stage.
	 * @param[in] address USB device address assigned by the host.
	 */
	void setAddress(uint8_t address);

	/**
	 * @brief Yields until OUT setup data arrives on endpoint 0 or `timeout` milliseconds elapse.
	 * @param[in] timeout Maximum wait duration in milliseconds.
	 * @return `error_t::ERROR_NONE` if setup OUT data arrived, or a timeout error code.
	 */
	error_t waitUntilRxSetupOutData(uint32_t timeout);

	/**
	 * @brief Gets the byte length of the last received control-endpoint setup OUT payload.
	 * @return Number of valid bytes in the setup OUT buffer.
	 */
	uint8_t getSetupOutDataSize(void);

	/**
	 * @brief Gets a pointer to the internal control-endpoint setup OUT data buffer.
	 * @return Pointer to the setup OUT payload (length given by `getSetupOutDataSize()`).
	 * @note Call `flushSetupOutData()` after consuming the buffer.
	 */
	uint8_t* getSetupOutDataPointer(void);

	/**
	 * @brief Copies received OUT endpoint payload bytes into `des`.
	 * @param[in] ep Target OUT endpoint number.
	 * @param[out] des Destination buffer receiving the OUT endpoint bytes.
	 * @param[in] size Maximum number of bytes to copy.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t getOutRxData(uint8_t ep, void* des, uint8_t size);

	/**
	 * @brief Gets the number of unread bytes currently buffered on the specified OUT endpoint.
	 * @param[in] ep Target OUT endpoint number.
	 * @return Number of bytes available on the OUT endpoint.
	 */
	uint32_t getOutRxDataSize(uint8_t ep);

	/**
	 * @brief USB Device hardware interrupt service routine handler.
	 * @warning System function — called from the hardware USBD interrupt vector only.
	 */
	void isr(void);

private :
	UsbClass *mUsbClass;                          ///< Bound USB protocol class handler.
	uint8_t mSetupOutData[64], mSetupOutDataSize; ///< EP0 setup OUT payload buffer and byte count.
	bool mSetupOutDataFlag;                       ///< True when unread EP0 setup OUT data is available.

#if defined(__M480_FAMILY) || defined(__M4xx_FAMILY) || defined(__M251_SUBFAMILY)
	YSS_USB_Device_TypeDef *mDev;                 ///< Pointer to the Nuvoton USBD hardware registers.
	uint8_t *mSetupRxBuffer;                      ///< Pointer to the hardware setup packet SRAM buffer.
	uint8_t mMaxPayload[USBD_MAX_EP];             ///< Maximum packet size per hardware endpoint buffer.
	uint8_t mInEpAllocTable[USBD_MAX_EP_COUNT];   ///< Logical IN endpoint to hardware buffer index map.
	uint8_t mOutEpAllocTable[USBD_MAX_EP_COUNT];  ///< Logical OUT endpoint to hardware buffer index map.
	uint8_t mOutRxSize[USBD_MAX_EP];              ///< Received byte count per OUT hardware endpoint buffer.
	uint16_t mInSendingSize;                      ///< Remaining bytes to transmit on the active IN transfer.
	uint8_t *mInSendingBuffer;                    ///< Current source pointer for multi-packet IN transfers.
	uint8_t mNewAddress;                          ///< Pending host-assigned USB address awaiting status stage.
	bool mInSendingCompleteFlag;                  ///< Flag set when the active IN transfer completes.
	bool mNewAddressUpdateFlag;                   ///< Flag indicating `mNewAddress` must be committed after status stage.

	/**
	 * @brief Copies bytes between USB SRAM endpoint memory and system RAM.
	 * @param[out] des Destination byte pointer.
	 * @param[in] src Source byte pointer.
	 * @param[in] size Number of bytes to copy.
	 */
	void copyBuffer(uint8_t *des, uint8_t *src, uint16_t size);

	/**
	 * @brief Queues the next packet chunk of an ongoing multi-packet IN transfer.
	 * @param[in] epBufNum Hardware endpoint buffer index.
	 */
	void sendRemainingData(uint8_t epBufNum);

#endif
};

#endif

