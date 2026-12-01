/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_NVUTON_QUADSPI__H_
#define YSS_DRV_NVUTON_QUADSPI__H_

#include <drv/Quadspi.h>
#include <drv/Dma.h>

/**
 * @file NuvotonQuadspi.h
 * @brief Quad SPI (QSPI) driver class header file for Nuvoton MCUs.
 */

/**
 * @class NuvotonQuadspi
 * @brief Driver class for the Quad SPI (QSPI) peripheral on Nuvoton MCUs.
 *
 * @details
 * This class inherits from the base `Quadspi` class (in the yss core driver layer) and provides
 * Nuvoton-specific hardware control for the QSPI peripheral in Master mode. It manages dedicated
 * TX and RX PDMA channels for block transfers and dynamically reconfigures bus width, duplex mode,
 * data width, bit order, and byte reordering via `dataform_t`.
 *
 * @code
 * // Example from bootloader/App/src/bsp.cpp
 * gpioD.lock();
 * gpioD.setAsAltFunc(1, Gpio::PD1_QSPI0_CLK, Gpio::AF_PUSH_PULL, Gpio::SLEWRATE_HIGH);
 * gpioD.setAsAltFunc(2, Gpio::PD2_QSPI0_MOSI0, Gpio::AF_PUSH_PULL, Gpio::SLEWRATE_HIGH);
 * gpioD.setAsAltFunc(3, Gpio::PD3_QSPI0_MISO0, Gpio::AF_PUSH_PULL, Gpio::SLEWRATE_HIGH);
 * gpioD.setAsAltFunc(4, Gpio::PD4_QSPI0_MOSI1, Gpio::AF_PUSH_PULL, Gpio::SLEWRATE_HIGH);
 * gpioD.setAsAltFunc(5, Gpio::PD5_QSPI0_MISO1, Gpio::AF_PUSH_PULL, Gpio::SLEWRATE_HIGH);
 * gpioD.unlock();
 *
 * Quadspi::config_t qspi0Config = {
 *     Quadspi::MODE_MAIN
 * };
 *
 * qspi0.enableClock();
 * qspi0.initialize(qspi0Config);
 * qspi0.enableInterrupt();
 * @endcode
 */
class NuvotonQuadspi : public Quadspi
{
public :
	/**
	 * @brief Initializes the Nuvoton QSPI master peripheral and allocates TX/RX DMA channels.
	 *
	 * @param[in] config Configuration settings for the QSPI device (operating mode).
	 * @return error_t Returns `ERROR_NONE` on success, `NOT_SUPPORTED_YET` for slave mode, or `DMA_ALLOCATION_FAILED` if DMA allocation fails.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Slave mode (`MODE_SUB`) is not yet supported and returns `error_t::NOT_SUPPORTED_YET`.
	 * @note Allocates two independent DMA channels (`mTxDma` and `mRxDma`) and binds their peripheral request sources.
	 * @pre The QSPI peripheral clock must be enabled via `enableClock()` and DMA subsystem must be initialized.
	 * @post FIFO thresholds, PDMA reset, and both TX/RX DMA channels are configured and ready for transfers.
	 * @deprecated None.
	 */
	error_t initialize(config_t config) override;

	/**
	 * @brief Configures target device timing specifications (clock divider, capacity, and CPOL/CPHA mode).
	 *
	 * @param[in] spec Device specification parameters (max frequency, capacity, clock mode).
	 * @return error_t Returns `ERROR_NONE` on success, or `WRONG_CLOCK_FREQUENCY` if the target frequency cannot be satisfied.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Disables and re-enables the QSPI controller while updating clock settings; do not call during an active transfer.
	 * @note Caches the `spec` pointer in `mLastSpec` to skip redundant register reconfiguration when the same specification is reused.
	 * @pre `initialize()` must have been called and the QSPI peripheral must be idle.
	 * @post `CLKDIV`, `mClockMode`, `mCapacity`, and `mLastSpec` are updated and the QSPI peripheral is re-enabled.
	 * @deprecated None.
	 */
	error_t setSpecification(const specification_t &spec) override;

	/**
	 * @brief Transfers a single data word via the Nuvoton QSPI peripheral.
	 *
	 * @param[in] dataform Constant reference to the transaction data format configuration.
	 * @param[in,out] data Reference to the data word: input value is written to TX, and received RX value is stored back on return.
	 * @return error_t Returns `ERROR_NONE` on success.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Blocks the calling thread via `thread::yield()` until the QSPI hardware busy flag clears.
	 * @note Calls `updateForm()` automatically if `&dataform` differs from `mLastForm`.
	 * @pre `initialize()` and `setSpecification()` must have been called.
	 * @post The word has been shifted over the bus and `data` contains the value read from `mDev->RX`.
	 * @deprecated None.
	 */
	error_t transfer(const dataform_t &dataform, uint32_t &data) override;

	/**
	 * @brief Transmits a single data word via the Nuvoton QSPI peripheral and discards any received data.
	 *
	 * @param[in] dataform Constant reference to the transaction data format configuration.
	 * @param[in] data Data word to transmit.
	 * @return error_t Returns `ERROR_NONE` on success, or `WRONG_DIRECTION` if `dataform` disables transmission.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Returns `error_t::WRONG_DIRECTION` without transmitting if `mTxFlag` is false for the given `dataform`.
	 * @note Clears the RX FIFO after the transfer completes to prevent stale bytes from affecting subsequent reads.
	 * @pre `initialize()` and `setSpecification()` must have been called, and `dataform` must enable TX.
	 * @post The word is transmitted and the QSPI RX FIFO is cleared.
	 * @deprecated None.
	 */
	error_t transmit(const dataform_t &dataform, uint32_t data) override;

	/**
	 * @brief Transfers a block of data using PDMA according to the direction and bus width specified in `dataform`.
	 *
	 * @param[in] dataform Constant reference to the transaction data format configuration.
	 * @param[in,out] data Pointer to the TX/RX data buffer.
	 * @param[in] size Number of transfer units (matching `dataform.dataWidth`) to transfer via PDMA.
	 * @return error_t Returns `ERROR_NONE` on success.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning On Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`), performs D-Cache clean-invalidate before DMA and invalidate after DMA.
	 *          Ensure `data` is properly aligned or isolated from unrelated variables in the same 64-byte cache line.
	 * @note Selects TX-only, RX-only (using `QSPI_CTL_RXONLY_Msk`), or simultaneous TX+RX PDMA transfer based on `mTxFlag` and `mRxFlag`.
	 * @pre `initialize()` and `setSpecification()` must have been called, and `data` must be a valid buffer for `size` units.
	 * @post All PDMA transfers and bus shifting have completed, RX FIFO is cleared, and PDMA requests are disabled.
	 * @deprecated None.
	 */
	error_t transfer(const dataform_t &dataform, void *data, uint32_t size) override;

	// Internal system interrupt routine. Do not call from user application.
	void isr(void);

	// Internal system configurations. Do not call from user application.
	struct setup_t
	{
		QSPI_T *dev;                 ///< Pointer to the Nuvoton QSPI peripheral register block.
		Dma::dmaInfo_t txDmaInfo;    ///< PDMA transfer configuration for QSPI TX.
		Dma::dmaInfo_t rxDmaInfo;    ///< PDMA transfer configuration for QSPI RX.
	};

	NuvotonQuadspi(const Drv::setup_t drvSetup, const setup_t setup);

private :
	QSPI_T *mDev;                            ///< Pointer to the QSPI hardware register structure.
	Dma *mTxDma, *mRxDma;                    ///< Allocated PDMA channel instances for TX and RX transfers.
	Dma::dmaInfo_t mTxDmaInfo, mRxDmaInfo;   ///< Cached PDMA channel configuration structures for TX and RX.
	uint32_t mClockMode;                     ///< Precomputed `QSPI_CTL` clock polarity/phase and suspend-interval bits.

	/**
	 * @brief Reconfigures the QSPI control register and PDMA transfer width to match the requested `dataform`.
	 *
	 * @param[in] dataform Constant reference to the new transaction data format configuration.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Temporarily disables `QSPI_CTL_SPIEN_Msk` while updating `CTL`; must only be called when the bus is idle.
	 * @note Updates `mRxFlag`, `mTxFlag`, `mLastForm`, and the PDMA element width in `mTxDmaInfo` and `mRxDmaInfo`.
	 * @pre `setSpecification()` has populated `mClockMode` and no transfer is currently in progress.
	 * @post Hardware `QSPI_CTL` and PDMA widths match `dataform`, and the QSPI controller is re-enabled and ready.
	 * @deprecated None.
	 */
	void updateForm(const dataform_t &dataform);
};

#endif


