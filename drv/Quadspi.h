/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_QUADSPI__H_
#define YSS_DRV_QUADSPI__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file Quadspi.h
 * @brief Quad-SPI (QSPI) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Quadspi
 * @brief Abstract base driver class for Quad-SPI (QSPI) serial flash and memory controllers.
 *
 * Inherits from `Drv` (including `Mutex` locking) and defines the portable interface for
 * single-, dual-, and quad-wire SPI transactions with configurable bit widths (8–32 bits),
 * bit order, byte reordering, and per-device clock specifications.
 *
 * ### Initialization & Transfer Example
 * @code
 * gpioA.setAsAltFunc(6, Gpio::PA6_QUADSPI_CLK);
 * gpioA.setAsAltFunc(7, Gpio::PA7_QUADSPI_CS);
 * gpioB.setAsAltFunc(0, Gpio::PB0_QUADSPI_IO0);
 * gpioB.setAsAltFunc(1, Gpio::PB1_QUADSPI_IO1);
 * gpioB.setAsAltFunc(2, Gpio::PB2_QUADSPI_IO2);
 * gpioB.setAsAltFunc(3, Gpio::PB3_QUADSPI_IO3);
 *
 * qspi.enableClock();
 * const Quadspi::config_t qspiConfig = { Quadspi::MODE_MAIN };
 * qspi.initialize(qspiConfig);
 *
 * const Quadspi::specification_t qspiSpec = {
 *     50000000,                 // 50 MHz max clock
 *     16 * 1024 * 1024,         // 16 MB capacity
 *     Quadspi::CLOCK_MODE_MODE0 // CPOL=0, CPHA=0
 * };
 * qspi.setSpecification(qspiSpec);
 *
 * static const Quadspi::dataform_t df = {
 *     Quadspi::BIT_WIDTH_DIR_WRITE_QUAD,
 *     Quadspi::DATA_WIDTH_8BIT,
 *     Quadspi::BIT_ORDER_MSB,
 *     Quadspi::BYTE_REORDER_DISABLE
 * };
 * qspi.transmit(df, 0x02);
 * @endcode
 *
 * @author Yoon-Ki Hong
 */
class Quadspi : public Drv
{
public :
	/**
	 * @enum mode_t
	 * @brief Operating role of the QSPI controller.
	 */
	typedef enum
	{
		MODE_MAIN = 0, ///< Master (main) mode: the QSPI controller drives the serial clock.
		MODE_SUB       ///< Slave (sub) mode: clock is supplied by an external master.
	}mode_t;

	/**
	 * @enum clockMode_t
	 * @brief QSPI serial clock polarity (CPOL) and phase (CPHA) modes.
	 */
	typedef enum
	{
		CLOCK_MODE_MODE0 = 0, ///< Clock idles Low; data sampled on rising edge (CPOL=0, CPHA=0)
		CLOCK_MODE_MODE1,     ///< Clock idles Low; data sampled on falling edge (CPOL=0, CPHA=1)
		CLOCK_MODE_MODE2,     ///< Clock idles High; data sampled on falling edge (CPOL=1, CPHA=0)
		CLOCK_MODE_MODE3,     ///< Clock idles High; data sampled on rising edge (CPOL=1, CPHA=1)
	}clockMode_t;

	/**
	 * @enum bitWidthDir_t
	 * @brief Active data line width, duplex mode, and transfer direction per transaction.
	 */
	typedef enum
	{
		BIT_WIDTH_DIR_FULL_SINGLE = 0,     ///< Single-wire full-duplex simultaneous TX/RX (standard SPI).
		BIT_WIDTH_DIR_HALF_READ_SINGLE,    ///< Single-wire half-duplex receive (read-only).
		BIT_WIDTH_DIR_HALF_WRITE_SINGLE,   ///< Single-wire half-duplex transmit (write-only).
		BIT_WIDTH_DIR_FULL_DOUBLE,         ///< Dual-wire full-duplex mode.
		BIT_WIDTH_DIR_HALF_READ_DOUBLE,    ///< Dual-wire half-duplex receive (read-only).
		BIT_WIDTH_DIR_HALF_WRITE_DOUBLE,   ///< Dual-wire half-duplex transmit (write-only).
		BIT_WIDTH_DIR_READ_QUAD,           ///< Quad-wire receive (read-only).
		BIT_WIDTH_DIR_WRITE_QUAD           ///< Quad-wire transmit (write-only).
	}bitWidthDir_t;

	/**
	 * @enum dataWidth_t
	 * @brief Number of data bits per QSPI transaction frame (8 to 32 bits).
	 */
	typedef enum
	{
		DATA_WIDTH_8BIT  = 0,  ///< 8-bit data frame
		DATA_WIDTH_9BIT,       ///< 9-bit data frame
		DATA_WIDTH_10BIT,      ///< 10-bit data frame
		DATA_WIDTH_11BIT,      ///< 11-bit data frame
		DATA_WIDTH_12BIT,      ///< 12-bit data frame
		DATA_WIDTH_13BIT,      ///< 13-bit data frame
		DATA_WIDTH_14BIT,      ///< 14-bit data frame
		DATA_WIDTH_15BIT,      ///< 15-bit data frame
		DATA_WIDTH_16BIT,      ///< 16-bit data frame
		DATA_WIDTH_17BIT,      ///< 17-bit data frame
		DATA_WIDTH_18BIT,      ///< 18-bit data frame
		DATA_WIDTH_19BIT,      ///< 19-bit data frame
		DATA_WIDTH_20BIT,      ///< 20-bit data frame
		DATA_WIDTH_21BIT,      ///< 21-bit data frame
		DATA_WIDTH_22BIT,      ///< 22-bit data frame
		DATA_WIDTH_23BIT,      ///< 23-bit data frame
		DATA_WIDTH_24BIT,      ///< 24-bit data frame
		DATA_WIDTH_25BIT,      ///< 25-bit data frame
		DATA_WIDTH_26BIT,      ///< 26-bit data frame
		DATA_WIDTH_27BIT,      ///< 27-bit data frame
		DATA_WIDTH_28BIT,      ///< 28-bit data frame
		DATA_WIDTH_29BIT,      ///< 29-bit data frame
		DATA_WIDTH_30BIT,      ///< 30-bit data frame
		DATA_WIDTH_31BIT,      ///< 31-bit data frame
		DATA_WIDTH_32BIT       ///< 32-bit data frame
	}dataWidth_t;

	/**
	 * @enum bitOrder_t
	 * @brief Bit shift order within each QSPI data frame.
	 */
	typedef enum
	{
		BIT_ORDER_MSB = 0, ///< Most Significant Bit transmitted first (standard)
		BIT_ORDER_LSB      ///< Least Significant Bit transmitted first
	}bitOrder_t;

	/**
	 * @enum byteReorder_t
	 * @brief Hardware byte-order swapping option for multi-byte frames.
	 */
	typedef enum
	{
		BYTE_REORDER_DISABLE = 0, ///< No byte reordering; bytes are transferred in memory order
		BYTE_REORDER_ENABLE       ///< Byte order is reversed (endianness swap)
	}byteReorder_t;

	/**
	 * @struct specification_t
	 * @brief Device-level QSPI flash/memory clock and capacity specification.
	 * @note Pass to `setSpecification()` after `initialize()` and whenever switching target devices.
	 */
	typedef struct 
	{
		uint32_t maxFrequncy; ///< Maximum QSPI clock frequency supported by the connected device in Hz.
		uint32_t capacity;    ///< Total addressable capacity of the connected device in bytes.
		clockMode_t clockMode;///< QSPI clock polarity and phase mode compatible with the device.
	}specification_t;

	/**
	 * @struct dataform_t
	 * @brief Per-transaction data framing configuration for QSPI transfers.
	 * @note Different phases of a flash command (e.g., 1-wire opcode followed by 4-wire data)
	 *       each pass an appropriate `dataform_t` instance.
	 */
	typedef struct 
	{
		bitWidthDir_t bitWidthDir;  ///< Active data line width, duplex mode, and transfer direction.
		dataWidth_t dataWidth;      ///< Number of bits per data frame in this transaction.
		bitOrder_t bitOrder;        ///< Bit transmission order (MSB-first or LSB-first).
		byteReorder_t byteReorder;  ///< Byte reorder (endianness swap) setting for multi-byte frames.
	}dataform_t;

	/**
	 * @struct config_t
	 * @brief One-time initialization configuration for the QSPI peripheral.
	 */
	typedef struct
	{
		mode_t mode; ///< QSPI operating mode (`MODE_MAIN` or `MODE_SUB`).
	}config_t;

	/**
	 * @brief Initializes the QSPI peripheral.
	 * @param[in] config One-time initialization configuration.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	virtual error_t initialize(config_t config) = 0;

	/**
	 * @brief Applies the device-level QSPI specification (max frequency, capacity, clock mode).
	 * @param[in] spec Reference to the device specification structure.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 * @pre Must be called after `initialize()` and before any data transfers.
	 */
	virtual error_t setSpecification(const specification_t &spec) = 0;

	/**
	 * @brief Transfers (exchanges or receives) a single data word using the specified data format.
	 *
	 * @param[in] dataform Constant reference to the per-transaction data format configuration.
	 * @param[in,out] data Reference to the data word. Supplies the word to transmit on entry and stores the received word on return.
	 * @return error_t Returns ERROR_NONE on success, or an error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning The `dataform` object must persist in memory if pointer-based format caching (`mLastForm`) is used by the driver.
	 * @note Pass a static or persistent `dataform_t` instance to avoid unnecessary hardware reconfiguration between consecutive transfers.
	 * @pre `initialize()` and `setSpecification()` must have been called before invoking this method.
	 * @post `data` is updated with the word received from the QSPI RX register.
	 * @deprecated None.
	 */
	virtual error_t transfer(const dataform_t &dataform, uint32_t &data) = 0;

	/**
	 * @brief Transmits a single data word without returning received data.
	 *
	 * @param[in] dataform Constant reference to the per-transaction data format configuration.
	 * @param[in] data Data word to transmit.
	 * @return error_t Returns ERROR_NONE on success, or `error_t::WRONG_DIRECTION` if `dataform` is configured for read-only mode.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Fails with `error_t::WRONG_DIRECTION` if `dataform.bitWidthDir` does not enable transmission (`mTxFlag == false`).
	 * @note Pass a static or persistent `dataform_t` instance so the driver can skip redundant format register updates.
	 * @pre `initialize()` and `setSpecification()` must have been called, and `dataform` must enable transmit direction.
	 * @post The word is shifted out on the QSPI bus and any residual RX FIFO data is cleared.
	 * @deprecated None.
	 */
	virtual error_t transmit(const dataform_t &dataform, uint32_t data) = 0;

	/**
	 * @brief Transfers a block of data (transmit, receive, or full-duplex exchange) using the specified data format.
	 *
	 * @param[in] dataform Constant reference to the per-transaction data format configuration.
	 * @param[in,out] data Pointer to the data buffer used as TX source, RX destination, or in-place exchange buffer depending on `dataform.bitWidthDir`.
	 * @param[in] size Number of transfer units (elements matching `dataform.dataWidth`) to transfer.
	 * @return error_t Returns ERROR_NONE on success, or an error code on failure.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning In full-duplex mode, the buffer pointed to by `data` is overwritten in-place with received data.
	 *          On cached architectures (e.g., Cortex-A35), ensure the buffer does not share cache lines with unrelated variables.
	 * @note Transfer direction (TX-only, RX-only, or full-duplex) is determined automatically from `dataform.bitWidthDir`.
	 * @pre `initialize()` and `setSpecification()` must have been called, and `data` must point to a valid buffer of at least `size` elements.
	 * @post All `size` transfer units have been transmitted and/or received into `data`, and the QSPI bus is idle.
	 * @deprecated None.
	 */
	virtual error_t transfer(const dataform_t &dataform, void *data, uint32_t size) = 0;

	// The following are internal functions and do not need to be called by the user application.
	/**
	 * @brief Constructor for the Quadspi class.
	 *
	 * @param[in] drvSetup Base driver setup configuration (clock, NVIC function pointers).
	 */
	Quadspi(const Drv::setup_t drvSetup);

protected :
	uint32_t mCapacity;              ///< Cached capacity of the connected QSPI device in bytes.
	specification_t *mLastSpec;      ///< Pointer to the last applied device specification.
	const dataform_t *mLastForm;     ///< Pointer to the last applied data format configuration.
	bool mRxFlag;                    ///< Indicates whether reception is enabled by the currently active `dataform_t`.
	bool mTxFlag;                    ///< Indicates whether transmission is enabled by the currently active `dataform_t`.
};

#endif

