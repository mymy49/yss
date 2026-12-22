/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_I2S__H_
#define YSS_DRV_I2S__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file I2s.h
 * @brief Inter-IC Sound (I2S) audio base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class I2s
 * @brief Abstract base driver class for hardware I2S (Inter-IC Sound) audio peripherals.
 *
 * Inherits from `Drv` and defines the portable interface for configuring digital audio
 * framing (Philips I2S, MSB/LSB-justified, PCM, DSP), master/slave TX/RX modes, word width,
 * and continuous circular DMA audio streaming.
 *
 * ### Initialization & Streaming Flow
 * 1. Configure I2S GPIO pins (MCK, CK, SD, WS) as alternate functions via `Gpio::setAsAltFunc()`.
 * 2. Supply clock to the I2S peripheral via `enableClock()`.
 * 3. Configure operating mode, word width, protocol standard, and sample rate via `initialize()`.
 * 4. Enable peripheral interrupts via `enableInterrupt()`.
 * 5. Start circular DMA streaming via `transfer()`, poll `getTxCount()` / `getRxCount()`,
 *    access active segments via `getCurrentBuffer()`, and advance the ring pointer via `releaseBuffer()`.
 *
 * ### Initialization Example
 * @code
 * gpioC.setAsAltFunc(7, Gpio::PC7_I2S3_MCK);
 * gpioC.setAsAltFunc(10, Gpio::PC10_I2S3_CK);
 * gpioC.setAsAltFunc(12, Gpio::PC12_I2S3_SD);
 * gpioA.setAsAltFunc(4, Gpio::PA4_I2S3_WS);
 *
 * i2s3.enableClock();
 * const I2s::config_t i2sConfig = {
 *     I2s::MODE_MAIN_TX,
 *     I2s::WORD_WIDTH_16BIT,
 *     I2s::STD_I2S_PHILIPS,
 *     48000
 * };
 * i2s3.initialize(i2sConfig);
 * i2s3.enableInterrupt();
 * @endcode
 *
 * @warning On some MCUs (such as STM32), SPI and I2S share the same hardware instance
 *          and cannot be operated simultaneously on the same peripheral number.
 * @author Yoon-Ki Hong
 */
class I2s : public Drv
{
public:
	/**
	 * @enum mode_t
	 * @brief Operating modes for the I2S interface.
	 */
	typedef enum
	{
		MODE_NOT_INITIALIZED = 0, ///< Peripheral has not been initialized
		MODE_MAIN_TX,             ///< Master Transmitter mode
		MODE_MAIN_RX,             ///< Master Receiver mode
		MODE_SUB_TX,              ///< Slave Transmitter mode
		MODE_SUB_RX               ///< Slave Receiver mode
	}mode_t;

	/**
	 * @enum wordWidth_t
	 * @brief Audio sample data word widths supported by I2S peripherals.
	 */
	typedef enum
	{
		WORD_WIDTH_8BIT = 0,  ///< 8-bit sample word
		WORD_WIDTH_16BIT,     ///< 16-bit sample word
		WORD_WIDTH_18BIT,     ///< 18-bit sample word
		WORD_WIDTH_20BIT,     ///< 20-bit sample word
		WORD_WIDTH_24BIT,     ///< 24-bit sample word
		WORD_WIDTH_32BIT      ///< 32-bit sample word
	}wordWidth_t;
	
	/**
	 * @enum chlen_t
	 * @brief Audio channel slot length (bits per channel frame).
	 */
	typedef enum
	{
		CHLEN_16BIT = 0, ///< 16-bit channel slot length
		CHLEN_32BIT,     ///< 32-bit channel slot length
	}chlen_t;

	/**
	 * @enum std_t
	 * @brief Serial audio framing standards supported by I2S peripherals.
	 */
	typedef enum
	{
		STD_I2S_PHILIPS = 0,  ///< Philips I2S standard
		STD_MSB_JUSTIFIED,    ///< MSB-justified (Left-justified) standard
		STD_LSB_JUSTIFIED,    ///< LSB-justified (Right-justified) standard
		STD_PCM,              ///< PCM standard
		STD_PCM_MODE_A,       ///< PCM Mode A
		STD_PCM_MODE_B,       ///< PCM Mode B
		STD_DSP               ///< DSP mode
	}std_t;

	/**
	 * @struct config_t
	 * @brief Configuration parameters for I2S peripheral initialization.
	 */
	typedef struct
	{
		mode_t mode;             ///< I2S operating mode (master/slave, TX/RX).
		wordWidth_t wordWidth;   ///< Audio sample data word width.
		std_t std;               ///< Serial audio protocol standard.
		int32_t sampleRate;      ///< Target audio sample rate in Hz.
	}config_t;
	
	/**
	 * @brief Initializes the I2S peripheral with the requested audio configuration.
	 * @param[in] config Reference to the I2S configuration parameters.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note The resulting LRCLK/MCLK frequencies depend on available clock dividers;
	 *       query `getLrclkFrequency()` and `getMclkFrequency()` to inspect actual rates.
	 */
	virtual error_t initialize(const config_t &config) = 0;
	
	/**
	 * @brief Gets the actual configured LRCLK (word select / sample rate) frequency.
	 * @return Actual LRCLK frequency in Hz.
	 */
	virtual uint32_t getLrclkFrequency(void) = 0;
	
	/**
	 * @brief Gets the actual configured MCLK (master clock) output frequency.
	 * @return Actual MCLK frequency in Hz.
	 */
	virtual uint32_t getMclkFrequency(void) = 0;
	
	/**
	 * @brief Starts continuous circular DMA transmission or reception on the given ring buffer.
	 * @param[in] src Pointer to the circular DMA audio buffer.
	 * @param[in] count Number of audio frames in the circular buffer (maximum 65535).
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note DMA wraps continuously until `stop()` is called. Poll `getTxCount()` or `getRxCount()`
	 *       and advance the application pointer using `releaseBuffer()`.
	 */
	virtual error_t transfer(void *src, uint16_t count) = 0;
	
	/**
	 * @brief Stops active circular DMA audio transfer.
	 */
	virtual void stop(void) = 0;
	
	/**
	 * @brief Gets the number of transmitted words/frames available to refill in the TX ring buffer.
	 * @return Number of words sent since the last `releaseBuffer()` call.
	 * @pre Peripheral must be initialized in `MODE_MAIN_TX` or `MODE_SUB_TX`.
	 */
	virtual uint32_t getTxCount(void) = 0;
	
	/**
	 * @brief Gets the number of received words/frames available to consume in the RX ring buffer.
	 * @return Number of words received since the last `releaseBuffer()` call.
	 * @pre Peripheral must be initialized in `MODE_MAIN_RX` or `MODE_SUB_RX`.
	 */
	virtual uint32_t getRxCount(void) = 0;
	
	/**
	 * @brief Gets a pointer to the current application read/write position in the circular buffer.
	 * @return Pointer to the next unread (RX) or refillable (TX) buffer slot.
	 */
	virtual void* getCurrentBuffer(void) = 0;
	
	/**
	 * @brief Advances the application read/write pointer in the circular buffer.
	 * @param[in] count Number of frames/words consumed (RX) or filled (TX).
	 */
	virtual void releaseBuffer(int32_t count) = 0;

	/**
	 * @brief Gets the byte size of one audio sample word/frame configured on this interface.
	 * @return Size of one sample frame in bytes (cached in `mDataSize`).
	 * @pre `initialize()` must have been called to populate `mDataSize`.
	 */
	uint32_t getChannelFrameSize(void);

	/**
	 * @brief Gets the configured audio sample word width.
	 * @return Configured `wordWidth_t` value.
	 */
	virtual wordWidth_t getWordWidth(void) = 0;

	/**
	 * @brief Gets the configured serial audio framing standard.
	 * @return Configured `std_t` protocol standard.
	 */
	virtual std_t getI2sStandard(void) = 0;
	
	// The following are internal functions and do not need to be called by the user application.

	/**
	 * @brief Constructs an I2s base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 */
	I2s(const Drv::setup_t drvSetup);

protected :
	mode_t mMode;                              ///< Current I2S operating mode (master/slave, TX/RX).
	Dma *mCurrentDma;                          ///< Pointer to the DMA channel used for circular transfer.
	int32_t mLastTransferIndex;                ///< DMA transfer index recorded at the last count check.
	int32_t mTransferBufferSize;               ///< Total capacity of the circular transfer buffer in frames.
	int32_t mLastCheckCount;                   ///< Snapshot count used to compute delta frames processed.
	uint8_t *mDataBuffer;                      ///< Pointer to the circular DMA audio buffer.
	uint8_t mDataSize;                         ///< Byte size of a single audio sample word/frame.
};

/*
	// Example configuration for an STM32F407 target:

	gpioC.setAsAltFunc(7, Gpio::PC7_I2S3_MCK);
	gpioC.setAsAltFunc(10, Gpio::PC10_I2S3_CK);
	gpioC.setAsAltFunc(12, Gpio::PC12_I2S3_SD);
	gpioA.setAsAltFunc(4, Gpio::PA4_I2S3_WS);

	I2s::config_t i2s3Config = 
	{
		I2s::MODE_MAIN_TX,
		I2s::WORD_WIDTH_16BIT,
		I2s::STD_I2S_PHILIPS,
		48000
	};

	i2s3.enableClock();
	i2s3.initialize(i2s3Config);
	i2s3.enableInterrupt();
*/

#endif

