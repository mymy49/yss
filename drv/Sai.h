/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_SAI__H_
#define YSS_DRV_SAI__H_

#include <drv/mcu.h>

#if defined(STM32F4) && defined(SAI)

typedef SAI_TypeDef			YSS_SAI_Peri;
typedef SAI_Block_TypeDef	YSS_SAI_Block_Peri;

#else

#define YSS_DRV_SAI_UNSUPPORTED

typedef volatile uint32_t	YSS_SAI_Peri;
typedef volatile uint32_t	YSS_SAI_Block_Peri;

#endif

#include "Drv.h"
#include "Dma.h"
#include <yss/error.h>

/**
 * @file Sai.h
 * @brief Serial Audio Interface (SAI) driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Sai
 * @brief Driver class for the STM32 Serial Audio Interface (SAI) audio peripheral.
 *
 * Inherits from `Drv` and manages I2S-compatible audio streaming over an STM32 SAI block
 * using circular DMA ring buffers. A dedicated audio processing thread can register via
 * `setThreadIdOfTransferCircularDataHandler()` to be awakened on half-transfer and
 * transfer-complete DMA events.
 *
 * ### Initialization Example
 * @code
 * gpioC.setAsAltFunc(1, Gpio::PC1_SAI1_SD);
 * gpioF.setAsAltFunc(8, Gpio::PF8_SAI1_SCK);
 * gpioF.setAsAltFunc(9, Gpio::PF9_SAI1_FS);
 *
 * sai1.enableClock();
 * Sai::I2sSpecification spec = {
 *     Sai::DATA_BIT_16BIT,
 *     Sai::CHLEN_32BIT,
 *     Sai::STD_PHILIPS
 * };
 * sai1.initializeI2sReceiverAsSub(spec);
 * sai1.enableInterrupt();
 * @endcode
 *
 * @warning This driver is incomplete and not recommended for production use; only I2S
 *          receiver mode on SAI1 Block B has been implemented and tested.
 * @note Supported on STM32F4 targets with SAI hardware; on other targets
 *       `YSS_DRV_SAI_UNSUPPORTED` is defined.
 * @author Yoon-Ki Hong
 */
class Sai : public Drv
{
public:
	/**
	 * @struct Config
	 * @brief Hardware peripheral and DMA channel configuration for a SAI driver instance.
	 */
	struct Config
	{
		YSS_SAI_Peri *peri;            ///< Pointer to the parent SAI peripheral register block (e.g., SAI1).
		YSS_SAI_Block_Peri *block;     ///< Pointer to the specific SAI sub-block registers (Block A or Block B).
		Dma &txDma;                    ///< Reference to the DMA channel used for audio transmission.
		Dma::dmaInfo_t txDmaInfo;      ///< DMA transfer parameters for the transmit channel.
		Dma &rxDma;                    ///< Reference to the DMA channel used for audio reception.
		Dma::dmaInfo_t rxDmaInfo;      ///< DMA transfer parameters for the receive channel.
	};

	/**
	 * @struct I2sSpecification
	 * @brief I2S audio framing specification for SAI initialization.
	 * @note Populate fields using the constants defined in `Sai::I2S`.
	 */
	struct I2sSpecification
	{
		uint8_t dataBit;   ///< Audio sample bit depth (`I2S::DATA_BIT_16BIT`, `DATA_BIT_24BIT`, or `DATA_BIT_32BIT`).
		uint8_t chlen;     ///< Channel slot bit length (`I2S::CHLEN_16BIT` or `CHLEN_32BIT`).
		uint8_t standard;  ///< Serial audio framing standard (`I2S::STD_PHILIPS`).
	};

	/**
	 * @enum I2S
	 * @brief Hardware register encodings for I2S data width, channel slot length, and protocol standard.
	 */
	enum I2S
	{
		DATA_BIT_16BIT = 4, ///< 16-bit audio sample data width
		DATA_BIT_24BIT = 6, ///< 24-bit audio sample data width
		DATA_BIT_32BIT = 7, ///< 32-bit audio sample data width

		CHLEN_16BIT = 0,    ///< 16-bit channel slot length
		CHLEN_32BIT = 1,    ///< 32-bit channel slot length

		STD_PHILIPS = 0,    ///< Philips I2S standard
	};

	/**
	 * @brief Constructs a Sai driver instance.
	 * @param[in] drvConfig Base `Drv` hardware setup configuration.
	 * @param[in] config SAI block and DMA channel configuration.
	 */
	Sai(const Drv::setup_t drvConfig, const Config config);

	/**
	 * @brief Initializes the SAI block as an I2S slave (sub) receiver.
	 * @param[in] spec Audio format specification (bit width, channel length, standard).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initializeI2sReceiverAsSub(const I2sSpecification &spec);

	/**
	 * @brief Initializes the SAI block as an I2S master (main) transmitter.
	 * @param[in] spec Audio format specification (bit width, channel length, standard).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t initializeI2sTransmitterAsMain(const I2sSpecification &spec);

	/**
	 * @brief Starts continuous circular DMA transfer on the specified ring buffer.
	 * @param[in] src Pointer to the circular DMA audio buffer.
	 * @param[in] size Circular buffer size in bytes (maximum `0xFFFF`).
	 * @note If `setThreadIdOfTransferCircularDataHandler()` was called, the registered
	 *       handler thread is notified on half-transfer and complete-transfer events.
	 */
	void transferAsCircularMode(void *src, uint16_t size);

	/**
	 * @brief Registers the calling thread as the handler awakened by circular DMA events.
	 * @note Invoke once from the dedicated audio-processing thread prior to starting transfers.
	 */
	void setThreadIdOfTransferCircularDataHandler(void);

	/**
	 * @brief Gets the number of transmitted audio words available to refill in the ring buffer.
	 * @return Number of audio words transmitted since the last release.
	 * @pre Peripheral must be configured in transmitter mode.
	 */
	uint32_t getTxCount(void);

	/**
	 * @brief Gets the number of received audio words available to read in the ring buffer.
	 * @return Number of audio words received since the last release.
	 * @pre Peripheral must be configured in receiver mode.
	 */
	uint32_t getRxCount(void);

	/**
	 * @brief Gets a pointer to the oldest unprocessed audio data in the DMA ring buffer.
	 * @return Pointer to the current consumer position in the ring buffer.
	 * @note Call `releaseBuffer()` after consuming samples to free ring buffer slots.
	 */
	void* getCurrrentBuffer(void);

	/**
	 * @brief Advances the ring buffer consumer pointer by the specified number of samples.
	 * @param[in] count Number of audio samples consumed from `getCurrrentBuffer()`.
	 */
	void releaseBuffer(int32_t count);

	/**
	 * @brief Flushes pending audio data from the SAI and DMA hardware FIFOs.
	 * @note Typically called before stopping or restarting circular mode transfers.
	 */
	void flush(void);

private :
	YSS_SAI_Peri *mPeri;                                           ///< Pointer to the parent SAI peripheral registers.
	YSS_SAI_Block_Peri *mBlock;                                    ///< Pointer to the SAI sub-block registers.
	Dma *mTxDma, *mRxDma, *mCurrentDma;                            ///< TX, RX, and currently active DMA channel pointers.
	Dma::dmaInfo_t mTxDmaInfo, mRxDmaInfo;                         ///< Hardware DMA configuration descriptors for TX and RX.
	uint8_t *mDataBuffer, mDataSize;                               ///< Circular DMA buffer pointer and per-sample byte size.
	int32_t mLastTransferIndex, mTransferBufferSize, mLastCheckCount; ///< Ring buffer DMA index and delta-tracking counters.
};

#endif

// WARNING: This peripheral driver is incomplete and not recommended for production use.
// Current status: Only I2S receiver mode has been implemented and tested for SAI1B.