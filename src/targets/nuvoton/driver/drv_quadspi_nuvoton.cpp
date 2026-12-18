/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#if defined(__M46x_SUBFAMILY) || defined(__M251_SUBFAMILY) || defined(__MA35H0_FAMILY)

#include <targets/nuvoton/NuvotonQuadspi.h>
#include <yss.h>

#pragma GCC optimize("O1")

#if !defined(QSPI_CTL_SPIEN_Msk)
#define QSPI_CTL_SPIEN_Msk	QSPI_CTL_QSPIEN_Msk
#endif

/**
 * @file drv_quadspi_nuvoton.cpp
 * @brief QuadSPI target-specific driver source file for Nuvoton.
 */

/**
 * @details Passes `drvSetup` to the base `Quadspi` constructor, stores the QSPI register base and
 *          TX/RX PDMA configuration structures from `setup`, and initializes `mCapacity`, `mTxDma`,
 *          and `mRxDma` to zero/`nullptr`.
 * @see NuvotonQuadspi::initialize()
 * @todo None.
 * @bug None.
 */
NuvotonQuadspi::NuvotonQuadspi(const Drv::setup_t drvSetup, const setup_t setup) : Quadspi(drvSetup)
{
	// Save peripheral register pointer and TX/RX PDMA configuration descriptors
	mDev = setup.dev;
	mTxDmaInfo = setup.txDmaInfo;
	mRxDmaInfo = setup.rxDmaInfo;

	// Clear cached capacity and DMA channel handles until initialize()/setSpecification() are called
	mCapacity = 0;
	mTxDma = nullptr;
	mRxDma = nullptr;
}

/**
 * @details Rejects slave mode (`MODE_SUB`) with `NOT_SUPPORTED_YET`. Configures the QSPI TX/RX FIFO
 *          thresholds to 1, resets the PDMA interface (`QSPI_PDMACTL_PDMARST_Msk`), allocates two
 *          separate PDMA channels (`mTxDma` and `mRxDma`), and binds each channel to its respective
 *          QSPI peripheral request source (`mTxDmaInfo.src`, `mRxDmaInfo.src`).
 * @see NuvotonQuadspi::setSpecification()
 * @see yss::allocateDma()
 * @todo Add support for QSPI slave mode (`MODE_SUB`).
 * @bug None.
 */
error_t NuvotonQuadspi::initialize(config_t config)
{
	// Slave mode is not yet implemented
	if(config.mode == MODE_SUB)
		return error_t::NOT_SUPPORTED_YET;
	
	// Configure TX/RX FIFO trigger thresholds to 1 and reset QSPI PDMA interface
	mDev->FIFOCTL = 1 << QSPI_FIFOCTL_TXTH_Pos | 1 << QSPI_FIFOCTL_RXTH_Pos;
	mDev->PDMACTL = QSPI_PDMACTL_PDMARST_Msk;

	// Allocate and bind a dedicated PDMA channel for QSPI TX
	mTxDma = yss::allocateDma();
	if(mTxDma == nullptr)
		return error_t::DMA_ALLOCATION_FAILED;
	mTxDma->setSource(mTxDmaInfo.src);
	
	// Allocate and bind a dedicated PDMA channel for QSPI RX
	mRxDma = yss::allocateDma();
	if(mRxDma == nullptr)
		return error_t::DMA_ALLOCATION_FAILED;
	mRxDma->setSource(mRxDmaInfo.src);

	return error_t::ERROR_NONE;
}

/**
 * @details Returns immediately if `mLastSpec == &spec`. Otherwise disables the QSPI controller, waits
 *          until `QSPI_STATUS_SPIENSTS_Msk` clears, computes the integer clock divider (`CLKDIV`)
 *          using ceiling division so the resulting bus clock does not exceed `spec.maxFrequncy`,
 *          maps `spec.clockMode` (MODE0..MODE3) to Nuvoton `CLKPOL`/`TXNEG`/`RXNEG` bits in
 *          `mClockMode`, re-enables `QSPI_CTL_SPIEN_Msk`, and caches `&spec` in `mLastSpec`.
 * @see NuvotonQuadspi::updateForm()
 * @todo None.
 * @bug None.
 */
error_t NuvotonQuadspi::setSpecification(const specification_t &spec)
{
	// Skip hardware reconfiguration if the same specification object is already active
	if(mLastSpec == &spec)
		return error_t::ERROR_NONE;
	
	// Disable QSPI and wait until the controller confirms it has entered the disabled state
	mDev->CTL &= ~QSPI_CTL_SPIEN_Msk;
	while (mDev->STATUS & QSPI_STATUS_QSPIENSTS_Msk)
			;

	// Compute the minimum clock divider (ceiling) that keeps bus frequency <= spec.maxFrequncy
	uint32_t mode;
	uint32_t clk = getClockFrequency();
	uint32_t div = (clk + spec.maxFrequncy - 1) / spec.maxFrequncy;

	if(div > 0)
		div--;
	
	// Verify that the resulting clock frequency does not exceed the device limit
	if(spec.maxFrequncy < clk / (div + 1))
		return error_t::WRONG_CLOCK_FREQUENCY;

	// Program hardware clock divider and cache device capacity
	mDev->CLKDIV = div;
	mCapacity = spec.capacity;

	// Translate standard SPI clock mode (CPOL/CPHA) into Nuvoton QSPI_CTL bit encoding
	switch(spec.clockMode)
	{
	case CLOCK_MODE_MODE0 :
		mode = 0x2;
		break;

	case CLOCK_MODE_MODE1 :
		mode = 0x1;
		break;

	case CLOCK_MODE_MODE2 :
		mode = 0x3;
		break;

	case CLOCK_MODE_MODE3 :
		mode = 0x6;
		break;
	}
	
	// Build cached clock mode and suspend-interval bits for reuse by updateForm()
	mClockMode = 0;
	setFieldData(mClockMode, QSPI_CTL_CLKPOL_Msk | QSPI_CTL_TXNEG_Msk | QSPI_CTL_RXNEG_Msk, mode, QSPI_CTL_RXNEG_Pos);
	setFieldData(mClockMode, QSPI_CTL_SUSPITV_Msk, 0, QSPI_CTL_SUSPITV_Pos);

	// Re-enable QSPI controller and cache the applied specification pointer
	mDev->CTL |= QSPI_CTL_SPIEN_Msk;

	mLastSpec = (specification_t*)&spec;

	return error_t::ERROR_NONE;
}

/**
 * @details Disables the QSPI controller (`QSPI_CTL_SPIEN_Msk`), decodes `dataform.bitWidthDir` into
 *          `mRxFlag`, `mTxFlag`, and the corresponding `QSPI_CTL` mode bits (`HALFDPX`, `DATDIR`,
 *          `DUALIOEN`, `QUADIOEN`), encodes `dataWidth`, `bitOrder`, and `byteReorder` into `ctl`,
 *          waits for the controller to finish disabling, writes `mDev->CTL`, waits for any FIFO/TXRX
 *          reset to finish, re-enables `QSPI_CTL_SPIEN_Msk`, updates the PDMA transfer width
 *          (`PDMA_WIDTH_8`/`16`/`32`) in `mTxDmaInfo` and `mRxDmaInfo`, and waits until
 *          `QSPI_STATUS_SPIENSTS_Msk` confirms the controller is active again.
 * @see NuvotonQuadspi::transmit()
 * @see NuvotonQuadspi::transfer()
 * @todo None.
 * @bug None.
 */
void NuvotonQuadspi::updateForm(const dataform_t &dataform)
{
	// Start from the cached clock polarity/phase configuration
	uint32_t ctl = mClockMode;

	// Disable QSPI before modifying control register fields
	mDev->CTL &= ~QSPI_CTL_SPIEN_Msk;

	// Configure bus width (1/2/4-wire), duplex mode, direction bits, and software TX/RX flags
	switch(dataform.bitWidthDir)
	{
	case Quadspi::BIT_WIDTH_DIR_FULL_SINGLE :
		mRxFlag = true;
		mTxFlag = true;
		break;

	case Quadspi::BIT_WIDTH_DIR_HALF_READ_SINGLE :
		mRxFlag = true;
		mTxFlag = false;
		ctl |= QSPI_CTL_HALFDPX_Msk;
		break;

	case Quadspi::BIT_WIDTH_DIR_HALF_WRITE_SINGLE :
		mRxFlag = false;
		mTxFlag = true;
		ctl |= QSPI_CTL_DATDIR_Msk | QSPI_CTL_HALFDPX_Msk;
		break;

	case Quadspi::BIT_WIDTH_DIR_FULL_DOUBLE :
		mRxFlag = true;
		mTxFlag = true;
		ctl |= QSPI_CTL_DUALIOEN_Msk;
		break;

	case Quadspi::BIT_WIDTH_DIR_HALF_READ_DOUBLE :
		mRxFlag = true;
		mTxFlag = false;
		ctl |= QSPI_CTL_DUALIOEN_Msk | QSPI_CTL_HALFDPX_Msk;
		break;

	case Quadspi::BIT_WIDTH_DIR_HALF_WRITE_DOUBLE :
		mRxFlag = false;
		mTxFlag = true;
		ctl |= QSPI_CTL_DUALIOEN_Msk | QSPI_CTL_HALFDPX_Msk | QSPI_CTL_DATDIR_Msk;
		break;
	
	case Quadspi::BIT_WIDTH_DIR_READ_QUAD :
		mRxFlag = true;
		mTxFlag = false;
		ctl |= QSPI_CTL_QUADIOEN_Msk;
		break;

	case Quadspi::BIT_WIDTH_DIR_WRITE_QUAD :
		mRxFlag = false;
		mTxFlag = true;
		ctl |= QSPI_CTL_QUADIOEN_Msk | QSPI_CTL_DATDIR_Msk;
		break;
	}

	// Encode frame bit width (32-bit maps to 0 via & 0x1F), bit order, and byte reorder flags
	ctl |= ((dataform.dataWidth + 8 & 0x1F) << QSPI_CTL_DWIDTH_Pos) | (dataform.bitOrder << QSPI_CTL_LSB_Pos) | (dataform.byteReorder << QSPI_CTL_REORDER_Pos);

	// Wait until QSPI disable takes effect before writing the new CTL value
	while (mDev->STATUS & QSPI_STATUS_QSPIENSTS_Msk)
		;

	// Commit new control register value and wait for any internal FIFO/TXRX reset to clear
	mDev->CTL = ctl;
	__DSB();
#if defined(__MA35H0_FAMILY)
	while (mDev->STATUS & (QSPI_STATUS_FIFOCLR_Msk | QSPI_STATUS_TXRXRST_Msk))
	    ;
#else
	while (mDev->STATUS & QSPI_STATUS_TXRXRST_Msk)
	    ;
#endif
	// Re-enable QSPI and cache the applied dataform pointer
	mDev->CTL |= QSPI_CTL_SPIEN_Msk;

	mLastForm = &dataform;

	// Update TX/RX PDMA element transfer width to match the configured QSPI frame width
	mTxDmaInfo.ctl &= ~(PDMA_WIDTH_16 | PDMA_WIDTH_32);
	mRxDmaInfo.ctl &= ~(PDMA_WIDTH_16 | PDMA_WIDTH_32);

	switch(dataform.dataWidth)
	{
	case Quadspi::DATA_WIDTH_8BIT :
		// 8-bit width corresponds to cleared width bits (PDMA_WIDTH_8)
		break;

	case Quadspi::DATA_WIDTH_9BIT :
	case Quadspi::DATA_WIDTH_10BIT :
	case Quadspi::DATA_WIDTH_11BIT :
	case Quadspi::DATA_WIDTH_12BIT :
	case Quadspi::DATA_WIDTH_13BIT :
	case Quadspi::DATA_WIDTH_14BIT :
	case Quadspi::DATA_WIDTH_15BIT :
	case Quadspi::DATA_WIDTH_16BIT :
		mTxDmaInfo.ctl |= PDMA_WIDTH_16;
		mRxDmaInfo.ctl |= PDMA_WIDTH_16;
		break;

	default :
		mTxDmaInfo.ctl |= PDMA_WIDTH_32;
		mRxDmaInfo.ctl |= PDMA_WIDTH_32;
		break;
	}

	// Synchronize and wait until hardware confirms QSPI is enabled and ready
	__DSB();
	while (!(mDev->STATUS & QSPI_STATUS_QSPIENSTS_Msk))
		;
}

/**
 * @details Applies `dataform` via `updateForm()` if it differs from `mLastForm`, checks that `mTxFlag`
 *          is enabled (returning `WRONG_DIRECTION` otherwise), writes `data` to `mDev->TX`, yields
 *          until `QSPI_STATUS_BUSY_Msk` clears, and flushes the RX FIFO (`QSPI_FIFOCTL_RXFBCLR_Msk`).
 * @see NuvotonQuadspi::updateForm()
 * @see NuvotonQuadspi::transfer()
 * @todo None.
 * @bug None.
 */
error_t NuvotonQuadspi::transmit(const dataform_t &dataform, uint32_t data)
{
	// Reconfigure QSPI hardware format if a different dataform is requested
	if(mLastForm != &dataform)
		updateForm(dataform);

	// Reject transmit calls when the active dataform is read-only
	if(!mTxFlag)
		return error_t::WRONG_DIRECTION;

	// Write single word to TX register and yield until shifting completes
	mDev->TX = data;

	do
	{
		thread::yield();
	}while(mDev->STATUS & QSPI_STATUS_BUSY_Msk);

	// Clear any dummy/discarded bytes accumulated in the RX FIFO
	setFieldData(mDev->FIFOCTL, QSPI_FIFOCTL_RXFBCLR_Msk, 1, QSPI_FIFOCTL_RXFBCLR_Pos);

	return error_t::ERROR_NONE;
}

/**
 * @details Executes a PDMA-driven block transfer for `size` elements in `data`:
 *          1. On Cortex-A35 (`YSS__CORE_CA35_H_GENERIC`), cleans and invalidates the D-Cache for
 *             `[data, data + size)` prior to DMA.
 *          2. Updates the QSPI format via `updateForm()` if `mLastForm != &dataform`.
 *          3. Dispatches one of three PDMA paths based on `mTxFlag` and `mRxFlag`:
 *             - TX-only: prepares `mTxDma`, enables `TXPDMAEN`, and waits for `mTxDma->isComplete()`.
 *             - RX-only: prepares `mRxDma`, enables `RXPDMAEN`, sets `QSPI_CTL_RXONLY_Msk` to clock
 *               in data without TX writes, waits for `mRxDma->isComplete()`, and clears `RXONLY`.
 *             - Full-duplex (TX+RX): prepares both `mTxDma` and `mRxDma`, enables both `TXPDMAEN`
 *               and `RXPDMAEN`, and waits until both channels complete.
 *          4. Waits for `QSPI_STATUS_BUSY_Msk` to clear, flushes the RX FIFO, disables `PDMACTL`,
 *             and invalidates the D-Cache on Cortex-A35 so CPU reads see received DMA data.
 * @see NuvotonQuadspi::updateForm()
 * @see Drv::cleanInvalidateDCache()
 * @see Drv::invalidateDCache()
 * @todo None.
 * @bug In the full-duplex (`else`) branch, `QSPI_CTL_RXONLY_Msk` is set and never cleared, which
 *      may interfere with TX-driven full-duplex transfers or subsequent operations. Also, `size`
 *      passed to `cleanInvalidateDCache()`/`invalidateDCache()` assumes 8-bit elements; for 16-bit
 *      or 32-bit `dataWidth`, byte length is `size * 2` or `size * 4`.
 */
error_t NuvotonQuadspi::transfer(const dataform_t &dataform, void *data, uint32_t size)
{
#if defined(YSS__CORE_CA35_H_GENERIC)
	// Clean and invalidate D-Cache before DMA so dirty lines are flushed and stale lines are evicted
	cleanInvalidateDCache(data, size);
#endif

	// Reconfigure QSPI hardware format if a different dataform is requested
	if(mLastForm != &dataform)
		updateForm(dataform);

	if(mTxFlag && !mRxFlag)
	{
		// TX-only PDMA transfer path
		mTxDma->ready(mTxDmaInfo, data, size);

		mDev->PDMACTL = QSPI_PDMACTL_TXPDMAEN_Msk;
		__DSB();

		while(!mTxDma->isComplete())
			thread::yield();
	}
	else if(!mTxFlag && mRxFlag)
	{
		// RX-only PDMA transfer path using Receive-Only mode to generate bus clocks automatically
		mRxDma->ready(mRxDmaInfo, data, size);

		mDev->PDMACTL = QSPI_PDMACTL_RXPDMAEN_Msk;
		(void)mDev->PDMACTL; // Read-back to ensure peripheral register write has completed
		__DSB();
		__ISB();
	
		// Start Receive-Only clocking and wait until RX PDMA finishes
		mDev->CTL |= QSPI_CTL_RXONLY_Msk;

		while(!mRxDma->isComplete())
			thread::yield();

		// Stop Receive-Only mode once the requested number of elements has been received
		mDev->CTL &= ~QSPI_CTL_RXONLY_Msk;
	}
	else
	{
		// Full-duplex (simultaneous TX and RX) PDMA transfer path
		mTxDma->ready(mTxDmaInfo, data, size);
		mRxDma->ready(mRxDmaInfo, data, size);

		mDev->PDMACTL = QSPI_PDMACTL_TXPDMAEN_Msk | QSPI_PDMACTL_RXPDMAEN_Msk;
		__DSB();
		__ISB();

		mDev->CTL |= QSPI_CTL_RXONLY_Msk;

		while(!mTxDma->isComplete() || !mRxDma->isComplete())
			thread::yield();
	}

	// Wait until the QSPI shift register finishes the final clock cycles
	while(mDev->STATUS & QSPI_STATUS_BUSY_Msk)
		thread::yield();
	
	// Flush any residual RX FIFO data and disable PDMA triggers
	setFieldData(mDev->FIFOCTL, QSPI_FIFOCTL_RXFBCLR_Msk, 1, QSPI_FIFOCTL_RXFBCLR_Pos);

	mDev->PDMACTL = 0;

#if defined(YSS__CORE_CA35_H_GENERIC)
	// Invalidate D-Cache after DMA so subsequent CPU reads fetch freshly received memory contents
	invalidateDCache(data, size);
#endif

	return error_t::ERROR_NONE;
}

/**
 * @details Reconfigures the QSPI format via `updateForm()` if `mLastForm != &dataform`, writes
 *          `data` to `mDev->TX`, enforces completion with `__DSB()`, yields while
 *          `QSPI_STATUS_BUSY_Msk` is set, and stores the received word from `mDev->RX` back into
 *          `data`.
 * @see NuvotonQuadspi::updateForm()
 * @see NuvotonQuadspi::transmit()
 * @todo None.
 * @bug None.
 */
error_t NuvotonQuadspi::transfer(const dataform_t &dataform, uint32_t &data)
{
	// Reconfigure QSPI hardware format if a different dataform is requested
	if(mLastForm != &dataform)
		updateForm(dataform);

	// Initiate single-word transfer and ensure the MMIO write reaches the peripheral
	mDev->TX = data;
	__DSB();

	// Yield until the hardware finishes shifting the word
	while(mDev->STATUS & QSPI_STATUS_BUSY_Msk)
		thread::yield();
	
	// Read the received word from the RX register
	data = mDev->RX;

	return error_t::ERROR_NONE;
}

void NuvotonQuadspi::isr(void)
{
	mDev->STATUS = QSPI_STATUS_UNITIF_Msk;
}

#endif

