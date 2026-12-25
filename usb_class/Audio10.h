/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_USB_CLASS_AUDIO10__H_
#define YSS_USB_CLASS_AUDIO10__H_

#include "UsbClass.h"
#include <yss/error.h>

/**
 * @file Audio10.h
 * @brief USB Audio Class 1.0 (UAC 1.0) base device class driver header.
 * @author Yoon-Ki Hong
 */

/**
 * @class Audio10
 * @brief Base USB class driver for USB Audio Class 1.0 streaming devices.
 * @author Yoon-Ki Hong
 * @note
 * Inherits from `UsbClass` (`<usb_class/UsbClass.h>`). Stores identity string descriptors,
 * endpoint numbers, and stereo volume state, and exposes host-to-device audio data reception
 * helpers (`getRxDataCount()`, `getRxData()`). MCU-specific subclasses (such as `NuvotonAudio10`)
 * implement descriptor serialization and audio class control requests.
 *
 * @code
 * uint32_t len = audio.getRxDataCount(); // Check received audio data size
 * if (len > 0)
 * {
 *     audio.getRxData(rcvBuf, len);      // Copy received audio data into rcvBuf
 *     // Process the received audio stream...
 * }
 * @endcode
 */
class Audio10 : public UsbClass
{
public :
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wattributes"

#pragma GCC diagnostic pop

	/**
	 * @struct config_t
	 * @brief Identity string descriptor configuration for a USB Audio Class 1.0 device.
	 * @author Yoon-Ki Hong
	 */
	typedef struct 
	{
		const char *manufactureString;   ///< Manufacturer name string descriptor.
		const char *productString;       ///< Product name string descriptor.
		const char *serialNumberString;  ///< Device serial number string descriptor.
	}config_t;
	
	/**
	 * @brief Initialize the USB Audio Class 1.0 driver with device identity strings.
	 * @param[in] config Reference to the Audio Class configuration structure.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t initialize(const config_t &config);

	/**
	 * @brief Return the number of received audio bytes currently waiting on the OUT endpoint.
	 * @return Number of buffered audio bytes received from the host.
	 * @author Yoon-Ki Hong
	 */
	uint32_t getRxDataCount(void);

	/**
	 * @brief Copy received audio bytes from the USB OUT endpoint into @p des.
	 * @param[out] des Destination buffer receiving the audio data.
	 * @param[in] size Number of bytes to copy (should match `getRxDataCount()`).
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	error_t getRxData(void *des, uint32_t size);

	/**
	 * @brief Construct an Audio10 instance with zeroed configuration state.
	 * @note Internal/base constructor; use a concrete MCU subclass in applications.
	 * @author Yoon-Ki Hong
	 */
	Audio10(void);

	/**
	 * @brief Handle USB wakeup events (overrides `UsbClass::handleWakeup()`).
	 * @note Internal system callback invoked by the USBD stack.
	 * @author Yoon-Ki Hong
	 */
	virtual void handleWakeup(void);

	/**
	 * @brief Return the number of non-EP0 endpoints used by Audio10 (2 endpoints).
	 * @return Endpoint count (`2`).
	 * @note Overrides `UsbClass::getUsingEpCount()`.
	 * @author Yoon-Ki Hong
	 */
	virtual uint8_t getUsingEpCount(void);

protected :
	config_t mConfig;                   ///< Stored device identity string pointers.
	uint8_t mOutEpNum, mInEpNum;        ///< Assigned audio OUT and IN endpoint numbers.
	int32_t mVolumeLeft, mVolumeRight;  ///< Left and right channel volume control levels.

private :
};

#endif

