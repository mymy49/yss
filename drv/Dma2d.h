/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Dma2d.h
 * @brief DMA2D (Chrom-Art Accelerator) 2D graphics driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_DMA2D__H_
#define YSS_DRV_DMA2D__H_

#include <drv/peripherals.h>
#include <stdint.h>

#if defined(DMA2D) && (defined(STM32F7) || defined(STM32F4))

typedef DMA2D_TypeDef		YSS_DMA2D_Peri;

#else

#define YSS_DRV_DMA2D_UNSUPPORTED
typedef volatile uint32_t	YSS_DMA2D_Peri;

#endif

#include "Drv.h"
#include <yss/error.h>
#include <yss/Size.h>
#include <yss/scheduler.h>

/**
 * @class Dma2d
 * @brief Driver class for the hardware DMA2D (Chrom-Art) 2D graphic accelerator.
 *
 * Inherits from `Drv` and accelerates 2D framebuffer operations in hardware, including
 * solid rectangular fills, pixel-format conversion and block copies, layer alpha blending,
 * and anti-aliased glyph/character rendering. Operations execute asynchronously and can
 * be synchronized via `waitUntilComplete()` and `isr()`.
 *
 * @author Yoon-Ki Hong
 */
class Dma2d : public Drv
{
	YSS_DMA2D_Peri *mPeri;             ///< Pointer to the hardware DMA2D register block.
	threadId_t  mThreadId;             ///< Thread ID of the thread waiting for transfer completion.
	bool mCompleteFlag, mErrorFlag;    ///< Transfer completion and hardware error flags set by `isr()`.

  public:
	
	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for DMA2D.
	 */
	struct setup_t
	{
		YSS_DMA2D_Peri *peri;      ///< Pointer to the DMA2D hardware register block.
	};

	/**
	 * @struct FillConfig
	 * @brief Configuration structure for solid-color rectangular fill operations.
	 */
	struct FillConfig
	{
		void *address;             ///< Destination buffer start address.
		uint32_t color;            ///< Color value used to fill the destination rectangle.
		uint8_t colorMode;         ///< Destination pixel color format mode.
		int16_t destinationOffset; ///< Destination line stride offset (pixels skipped per row).
		Size size;                 ///< Width and height of the rectangular fill area.
	};

	/**
	 * @struct CopyConfig
	 * @brief Configuration structure for rectangular image copy operations.
	 */
	struct CopyConfig
	{
		void *sourceAddress;          ///< Source buffer start address.
		uint16_t sourceOffset;        ///< Source line stride offset (pixels skipped per row).
		uint8_t sourceColorMode;      ///< Source pixel color format mode.

		void *destinationAddress;     ///< Destination buffer start address.
		uint16_t destinationOffset;   ///< Destination line stride offset (pixels skipped per row).
		uint8_t destinationColorMode; ///< Destination pixel color format mode.

		Size size;                    ///< Width and height of the image block.
	};

	/**
	 * @struct BlendConfig
	 * @brief Configuration structure for alpha blending two image layers.
	 */
	struct BlendConfig
	{
		void *sourceAddress;          ///< Foreground source layer address.
		uint16_t sourceOffset;        ///< Line stride offset of the source layer.
		uint8_t sourceColorMode;      ///< Pixel color format mode of the source layer.

		void *destinationAddress;     ///< Background and output destination layer address.
		uint16_t destinationOffset;   ///< Line stride offset of the destination layer.
		uint8_t destinationColorMode; ///< Pixel color format mode of the destination layer.

		Size size;                    ///< Width and height of the blending region.
	};

	/**
	 * @struct DrawCharConfig
	 * @brief Configuration structure for rendering font glyphs/characters.
	 */
	struct DrawCharConfig
	{
		void *sourceAddress;          ///< Font glyph alpha-map source address.
		uint16_t sourceOffset;        ///< Line stride offset of the glyph texture.
		uint8_t sourceColorMode;      ///< Pixel color format mode of the glyph texture.

		void *destinationAddress;     ///< Destination framebuffer address.
		uint16_t destinationOffset;   ///< Line stride offset of the destination framebuffer.
		uint8_t destinationColorMode; ///< Pixel color format mode of the destination framebuffer.

		Size size;                    ///< Width and height of the character glyph box.
		uint32_t color;               ///< Foreground color used to draw the character.
	};

	/**
	 * @brief Constructs a Dma2d driver instance using setup structures.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] config DMA2D peripheral hardware setup configuration.
	 */
	Dma2d(const Drv::setup_t drvSetup, const setup_t config);

	/**
	 * @brief Legacy constructor for the Dma2d driver.
	 * @param[in] peri Pointer to the DMA2D hardware peripheral registers.
	 * @param[in] clockFunc Callback to enable or disable the peripheral clock.
	 * @param[in] nvicFunc Callback to enable or disable the peripheral interrupt.
	 * @deprecated Prefer `Dma2d(const Drv::setup_t, const setup_t)`.
	 */
	Dma2d(YSS_DMA2D_Peri *peri, void (*clockFunc)(bool en), void (*nvicFunc)(bool en));

	/**
	 * @brief Initializes the DMA2D controller.
	 */
	void initialize(void);

	/**
	 * @brief Fills a rectangular area in memory with a solid color.
	 * @param[in] config Fill configuration parameters.
	 */
	void fill(FillConfig &config);

	/**
	 * @brief Copies a rectangular image block from source to destination without blending.
	 * @param[in] config Copy configuration parameters.
	 */
	void copy(CopyConfig &config);

	/**
	 * @brief Alpha-blends a source foreground layer onto a destination background layer.
	 * @param[in] config Blend configuration parameters.
	 */
	void blend(BlendConfig &config);

	/**
	 * @brief Copies a rectangular image block from source to destination with alpha blending.
	 * @param[in] config Copy configuration parameters.
	 */
	void copyWithBlending(CopyConfig &config);

	/**
	 * @brief Renders a character glyph onto a destination surface using a glyph source map.
	 * @param[in] config Draw-character configuration parameters.
	 */
	void drawCharacter(DrawCharConfig &config);

	/**
	 * @brief Yields the calling thread until the active DMA2D transfer finishes or errors.
	 * @return `error_t::ERROR_NONE` on success, or an error code if a transfer error occurred.
	 */
	error_t waitUntilComplete(void);

	/**
	 * @brief Interrupt service routine handler for the DMA2D peripheral.
	 * @warning System function — called from the hardware DMA2D interrupt vector only.
	 */
	void isr(void);
};

#endif

