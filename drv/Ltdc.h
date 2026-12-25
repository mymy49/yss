/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Ltdc.h
 * @brief LCD-TFT Display Controller (LTDC) driver class header file (currently disabled).
 * @note Entire declaration block is conditionally excluded via `#if 0` pending GUI migration.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_LTDC__H_
#define YSS_DRV_LTDC__H_

#if 0

#include <drv/peripherals.h>
#include <stdint.h>

#if defined(LTDC) && (defined(STM32F7) || defined(STM32F4))

#else

#define YSS_DRV_LTDC_UNSUPPORTED
typedef volatile uint32_t	YSS_LTDC_Peri;

#endif

//#include <yss/gui.h>
#include <yss/error.h>
#include "Drv.h"

/**
 * @class Ltdc
 * @brief Driver class for the STM32 LCD-TFT Display Controller (LTDC) peripheral.
 *
 * Inherits from `Drv` and configures display timing parameters (horizontal/vertical sync,
 * back porch, front porch, resolution, and pixel format) as well as framebuffer base
 * addresses for parallel RGB LCD panels.
 *
 * @author Yoon-Ki Hong
 */
class Ltdc : public Drv
{
public:
	/**
	 * @struct specification_t
	 * @brief Timing and geometry specification for the connected LCD-TFT panel.
	 */
	struct specification_t
	{
		uint16_t width;      ///< Active display width in pixels.
		uint16_t height;     ///< Active display height in pixels.
		uint8_t hsyncWidth;  ///< Horizontal synchronization pulse width in pixel clocks.
		uint8_t vsyncWidth;  ///< Vertical synchronization pulse width in scan lines.
		uint8_t hbp;         ///< Horizontal back porch in pixel clocks.
		uint8_t vbp;         ///< Vertical back porch in scan lines.
		uint8_t hfp;         ///< Horizontal front porch in pixel clocks.
		uint8_t vfp;         ///< Vertical front porch in scan lines.
		uint8_t pixelFormat; ///< Target pixel color format selector.
	};

	/**
	 * @brief Constructs an Ltdc driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	Ltdc(const Drv::setup_t drvSetup);

	/**
	 * @brief Initializes the LTDC hardware timing registers for the specified panel.
	 * @param[in] spec Pointer to the LCD timing and pixel format specification.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initialize(const Ltdc::specification_t *spec);

	/**
	 * @brief Sets the active display framebuffer memory address.
	 * @param[in] frame Pointer to the framebuffer pixel memory.
	 */
	void setFrameBuffer(void *frame);
	//void setFrameBuffer(FrameBuffer &obj);
	//void setFrameBuffer(FrameBuffer *obj);

	/**
	 * @brief Gets the configured LCD display resolution.
	 * @return Display dimensions (`width` × `height`).
	 */
	Size_t getLcdSize(void);

private:
	const specification_t *mSpec; ///< Cached pointer to the active LCD panel specification.
};

#endif

#endif

