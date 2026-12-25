/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Pdm.h
 * @brief Pulse Density Modulation (PDM) microphone interface driver class header file.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_PDM__H_
#define YSS_DRV_PDM__H_

#include <drv/peripherals.h> ///< Target-specific peripheral register definitions

#if defined(EFM32PG22)
typedef PDM_TypeDef			YSS_PDM_Peri; ///< Hardware PDM peripheral type for EFM32PG22
#else
typedef volatile uint32_t	YSS_PDM_Peri; ///< Dummy peripheral type for unsupported targets
#define YSS_DRV_PDM_UNSUPPORTED           ///< Defined when the target MCU does not support a PDM peripheral
typedef volatile uint32_t	YSS_PDM_Peri; ///< Duplicate typedef kept for compatibility
#endif

#include "Drv.h"       ///< Base driver class (clock, NVIC, reset management)
#include "Dma.h"       ///< DMA driver class (used for background data transfers)
#include <yss/error.h> ///< yss error code definitions

/**
 * @class Pdm
 * @brief Driver class for the PDM (Pulse Density Modulation) MEMS microphone audio interface.
 *
 * Inherits from `Drv` and manages on-chip PDM demodulator peripherals (e.g., Silicon Labs
 * EFM32PG22). Hardware demodulates 1-bit PDM bitstreams into PCM audio words and transfers
 * them via DMA/ISR into a ring buffer managed by head/tail indices so the application can
 * consume samples asynchronously without blocking CPU capture.
 *
 * ### Initialization & Reception Example
 * @code
 * Pdm::Configuration pdmConfig = {
 *     0,     // ch0ClkPol
 *     0,     // ch1ClkPol
 *     1,     // stereoMode
 *     4,     // fifoLevel
 *     0,     // dataFormat
 *     2,     // numOfCh (stereo)
 *     5,     // filterOrder (CIC)
 *     0,     // delayMuxSel
 *     16000, // sampleRate (16 kHz)
 *     64     // downSampleRate (decimation ratio)
 * };
 *
 * pdm0.enableClock();
 * pdm0.initialize(pdmConfig, 256); // Heap-allocate 256-word receive ring buffer
 * pdm0.start();
 *
 * uint32_t cnt = pdm0.getCount();
 * uint32_t *buf = pdm0.getCurrentBuffer();
 * // Process cnt samples from buf...
 * pdm0.releaseBuffer(cnt);
 * @endcode
 *
 * @note Supported on Silicon Labs EFM32PG22 (`PDM_TypeDef`); on other targets
 *       `YSS_DRV_PDM_UNSUPPORTED` is defined.
 * @author Yoon-Ki Hong
 */
class Pdm : public Drv
{
public:
	/**
	 * @struct Configuration
	 * @brief Hardware configuration parameters for the PDM demodulator peripheral.
	 * @note Field encodings depend on the target MCU PDM register definitions.
	 */
	struct Configuration
	{
		uint8_t  ch0ClkPol;      ///< Channel 0 clock edge polarity (0 = falling edge, 1 = rising edge).
		uint8_t  ch1ClkPol;      ///< Channel 1 clock edge polarity (0 = falling edge, 1 = rising edge).
		uint8_t  stereoMode;     ///< Stereo/mono mode selector (0 = mono, 1 = stereo; hardware-dependent).
		uint8_t  fifoLevel;      ///< FIFO fill level threshold triggering DMA/interrupt servicing.
		uint8_t  dataFormat;     ///< Output PCM word format selector (hardware-dependent).
		uint8_t  numOfCh;        ///< Number of active PDM channels (1 = mono, 2 = stereo).
		uint8_t  filterOrder;    ///< CIC decimation filter order.
		uint8_t  delayMuxSel;    ///< Data delay multiplexer selection for multi-microphone alignment.
		uint32_t sampleRate;     ///< Target PCM output sample rate in Hz (e.g., 8000, 16000, 44100).
		uint8_t  downSampleRate; ///< PDM clock-to-PCM decimation ratio (`sampleRate = pdmClk / downSampleRate`).
	};

	/**
	 * @brief Initializes the PDM peripheral using a caller-provided receive ring buffer.
	 * @param[in] config PDM hardware configuration structure.
	 * @param[in] receiveBuffer Pointer to the caller-allocated 32-bit word ring buffer.
	 * @param[in] receiveBufferLength Capacity of `receiveBuffer` in 32-bit words.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @note Use this overload when deterministic buffer placement (e.g., SRAM/DTCM) is required.
	 */
	error_t initialize(Configuration config, uint32_t *receiveBuffer, int32_t receiveBufferLength);

	/**
	 * @brief Initializes the PDM peripheral and allocates the receive ring buffer from the heap.
	 * @param[in] config PDM hardware configuration structure.
	 * @param[in] receiveBufferLength Number of 32-bit words to allocate for the ring buffer.
	 * @return `error_t::ERROR_NONE` on success, or an error code if allocation/setup fails.
	 */
	error_t initialize(Configuration config, int32_t receiveBufferLength);

	/**
	 * @brief Enables the PDM peripheral and starts continuous audio sample capture.
	 */
	void start(void);

	/**
	 * @brief Disables the PDM peripheral and stops audio sample capture.
	 * @note Samples already captured in the ring buffer remain readable until released.
	 */
	void stop(void);

	/**
	 * @brief Gets the number of unread 32-bit PCM samples available in the ring buffer.
	 * @return Number of unprocessed 32-bit audio words currently available.
	 */
	uint32_t getCount(void);

	/**
	 * @brief Advances the ring buffer tail pointer to release consumed audio samples.
	 * @param[in] count Number of 32-bit audio samples consumed from `getCurrentBuffer()`.
	 * @pre `count` must not exceed the value returned by the preceding `getCount()` call.
	 */
	void releaseBuffer(uint32_t count);

	/**
	 * @brief Gets a pointer to the oldest unread audio sample in the receive ring buffer.
	 * @return Pointer to the current tail element of the ring buffer.
	 */
	uint32_t* getCurrentBuffer(void);

	// The following are internal functions and do not need to be called by the user application.

	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for the PDM driver.
	 */
	struct setup_t
	{
		YSS_PDM_Peri *dev; ///< Pointer to the hardware PDM peripheral register block.
	};

	/**
	 * @brief Constructs a Pdm driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup PDM-specific hardware setup configuration.
	 */
	Pdm(const Drv::setup_t drvSetup, const Setup setup);

	/**
	 * @brief Pushes a single decoded 32-bit PCM sample into the receive ring buffer.
	 * @param[in] data Decoded 32-bit PCM audio sample to store.
	 * @warning System function — called from ISR context only; do not call from user code.
	 */
	void push(int32_t data);

	/**
	 * @brief Interrupt service routine handler for the PDM peripheral.
	 * @warning System function — called from the hardware PDM interrupt vector only.
	 */
	void isr(void);

private :
	YSS_PDM_Peri *mDev;       ///< Pointer to the hardware PDM peripheral register block.
	uint32_t *mRcvBuf;         ///< Pointer to the receive ring buffer.
	int32_t  mRcvBufLen;       ///< Length of the receive ring buffer in 32-bit words.
	int32_t  mTail;            ///< Ring buffer consumer (tail) index.
	int32_t  mHead;            ///< Ring buffer producer (head) index.
	int32_t  mLastCheckCount;  ///< Snapshot of producer index at the last `getCount()` call.
};

#endif

