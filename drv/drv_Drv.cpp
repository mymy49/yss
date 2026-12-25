/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Drv.h>
#include <instance.h>

/**
 * @file drv_Drv.cpp
 * @details Implementation of the `Drv` base peripheral driver class, providing clock control,
 *          interrupt control, hardware reset, frequency query, DMA channel acquisition, and
 *          AArch64 data cache maintenance helpers.
 */

/**
 * @details Stores the individual clock, interrupt, and reset callback pointers supplied to
 *          the legacy constructor.
 * @see Drv::Drv(const setup_t &)
 * @bug `mGetClockFunc` is not initialized by this constructor; calling `getClockFrequency()`
 *      on an instance constructed with this overload invokes an uninitialized function pointer.
 */
Drv::Drv(void (*clockFunc)(bool en), void (*nvicFunc)(bool en), void (*resetFunc)(void))
{
	// Store the platform-specific callbacks for clock, interrupt, and reset control.
	mClockFunc = clockFunc;
	mNvicFunc = nvicFunc;
	mResetFunc = resetFunc;
}

/**
 * @details Copies all four platform-specific callback pointers (clock, interrupt, reset,
 *          and clock frequency query) from the provided `setup_t` structure.
 * @see Drv::setup_t
 */
Drv::Drv(const setup_t &setup)
{
	// Initialize callback members from the provided driver setup structure.
	mClockFunc = setup.clockFunc;
	mNvicFunc = setup.nvicFunc;
	mResetFunc = setup.resetFunc;
	mGetClockFunc = setup.getClockFunc;
}

/**
 * @details Sets all four platform callback pointers to zero (null) so that subsequent
 *          control methods perform safe no-op checks.
 */
Drv::Drv(void)
{
	// Initialize all callbacks to null so driver methods can safely check existence.
	mClockFunc = 0;
	mNvicFunc = 0;
	mResetFunc = 0;
	mGetClockFunc = 0;
}

/**
 * @details Calls the registered clock-gating callback `mClockFunc(en)` if non-null.
 * @see Drv::setup_t::clockFunc
 */
void Drv::enableClock(bool en)
{
	// Invoke the platform-specific clock enable/disable callback if available.
	if (mClockFunc)
		mClockFunc(en);
}

/**
 * @details Calls the registered interrupt-control callback `mNvicFunc(en)` if non-null.
 * @see Drv::setup_t::nvicFunc
 */
void Drv::enableInterrupt(bool en)
{
	// Invoke the platform-specific interrupt enable/disable callback if provided.
	if (mNvicFunc)
		mNvicFunc(en);
}

/**
 * @details Calls the registered peripheral reset callback `mResetFunc()` if non-null.
 * @see Drv::setup_t::resetFunc
 */
void Drv::reset(void)
{
	// Reset the peripheral using the registered reset callback.
	if (mResetFunc)
		mResetFunc();
}

/**
 * @details Calls the registered frequency-query callback `mGetClockFunc()` if non-null;
 *          returns 0 otherwise.
 * @see Drv::setup_t::getClockFunc
 */
uint32_t Drv::getClockFrequency(void)
{
	// Query the current peripheral clock frequency if a callback is available.
	if (mGetClockFunc)
		return mGetClockFunc();
	else
		return 0;
}

#if defined(DMA_OCCUPANCY_ABLE)
/**
 * @details Iterates backwards from `DMA_COUNT - 1` down to `0`, invoking `check()` on each
 *          DMA channel in `dmaChannelList` until a free channel is acquired. Yields the
 *          calling thread between scan passes when all channels are busy.
 * @see Drv::getIdleDma()
 * @bug Declaration in `Drv.h` is guarded by `YSS__UART_RX_DMA`, whereas this definition is
 *      guarded by `DMA_OCCUPANCY_ABLE`; mismatch between the two macros causes build/link errors.
 */
Dma* Drv::getOccupancyDma(void)
{
	// Search DMA channels from highest to lowest priority for an available channel.
	while(1)
	{
		for(int8_t ch = DMA_COUNT-1; ch >= 0; ch--)
		{
			if(dmaChannelList[ch]->check())
				return dmaChannelList[ch];
		}
		// Relinquish CPU while waiting for any DMA channel to become free.
		thread::yield();
	}
}

/**
 * @details Iterates forward from `0` up to `DMA_COUNT - 1`, invoking `check()` on each
 *          DMA channel in `dmaChannelList` until an idle channel is acquired. Yields the
 *          calling thread between scan passes when all channels are busy.
 * @see Drv::getOccupancyDma()
 * @bug Declaration in `Drv.h` is guarded by `YSS__UART_RX_DMA`, whereas this definition is
 *      guarded by `DMA_OCCUPANCY_ABLE`; mismatch between the two macros causes build/link errors.
 */
Dma* Drv::getIdleDma(void)
{
	// Search DMA channels from lowest to highest index to find the first idle channel.
	while(1)
	{
		for(uint8_t ch = 0; ch < DMA_COUNT; ch++)
		{
			if(dmaChannelList[ch]->check())
				return dmaChannelList[ch];
		}
		// Relinquish CPU while waiting for any DMA channel to become free.
		thread::yield();
	}
}
#endif

/**
 * @details Aligns `addr` down to a 64-byte cache line boundary, issues a full-system Data Synchronization
 *          Barrier (`dsb sy`), and iterates across every 64-byte cache line covering `[addr, addr + size)`
 *          executing the AArch64 `dc cvac` (Clean Data Cache by Virtual Address to Point of Coherency)
 *          instruction. Returns immediately when `size == 0`.
 * @see Drv::invalidateDCache()
 * @see Drv::cleanInvalidateDCache()
 * @todo Consider appending a trailing `dsb sy` after the clean loop so callers do not need to issue one separately.
 * @bug None.
 */
void Drv::cleanDCache(void *addr, uint32_t size)
{
#if defined(YSS__CORE_CA35_H_GENERIC)
	// Nothing to clean if the requested byte count is zero
	if (size == 0)
		return;

	// Align the starting address down to the 64-byte D-Cache line boundary
	const uintptr_t lineSize = 64;
	uintptr_t start = (uintptr_t)addr & ~(lineSize - 1);
	uintptr_t end = (uintptr_t)addr + size;

	// Ensure all prior memory writes complete before cleaning cache lines
	__asm__ volatile("dsb sy" : : : "memory");
	for (uintptr_t line = start; line < end; line += lineSize)
	{
		// Clean each cache line by virtual address to the Point of Coherency (PoC)
		__asm__ volatile("dc cvac, %0" : : "r"(line) : "memory");
	}
#endif
}

/**
 * @details Aligns `addr` down to a 64-byte cache line boundary, issues a `dsb sy`, invalidates each
 *          64-byte cache line covering `[addr, addr + size)` using the AArch64 `dc ivac` (Invalidate
 *          Data Cache by Virtual Address to Point of Coherency) instruction, and finishes with a
 *          trailing `dsb sy` so subsequent CPU reads observe memory written by DMA.
 * @see Drv::cleanDCache()
 * @see Drv::cleanInvalidateDCache()
 * @todo None.
 * @bug None.
 */
void Drv::invalidateDCache(void *addr, uint32_t size)
{
#if defined(YSS__CORE_CA35_H_GENERIC)

	// Nothing to invalidate if the requested byte count is zero
	if (size == 0)
		return;

	// Align the starting address down to the 64-byte D-Cache line boundary
	const uintptr_t lineSize = 64;
	uintptr_t start = (uintptr_t)addr & ~(lineSize - 1);
	uintptr_t end = (uintptr_t)addr + size;

	// Synchronize prior memory operations before invalidating cache lines
	__asm__ volatile("dsb sy" : : : "memory");
	for (uintptr_t line = start; line < end; line += lineSize)
	{
		// Invalidate each cache line by virtual address to the Point of Coherency (PoC)
		__asm__ volatile("dc ivac, %0" : : "r"(line) : "memory");
	}
	// Ensure all invalidations complete before any subsequent CPU loads
	__asm__ volatile("dsb sy" : : : "memory");
#endif
}

/**
 * @details Aligns `addr` down to a 64-byte cache line boundary, issues a `dsb sy`, cleans and invalidates
 *          every 64-byte cache line covering `[addr, addr + size)` using the AArch64 `dc civac`
 *          (Clean and Invalidate Data Cache by Virtual Address to Point of Coherency) instruction,
 *          and completes with a trailing `dsb sy`.
 * @see Drv::cleanDCache()
 * @see Drv::invalidateDCache()
 * @todo None.
 * @bug None.
 */
void Drv::cleanInvalidateDCache(void *addr, uint32_t size)
{
#if defined(YSS__CORE_CA35_H_GENERIC)
	// Nothing to clean and invalidate if the requested byte count is zero
	if (size == 0)
		return;

	// Align the starting address down to the 64-byte D-Cache line boundary
	const uintptr_t lineSize = 64;
	uintptr_t start = (uintptr_t)addr & ~(lineSize - 1);
	uintptr_t end = (uintptr_t)addr + size;

	// Synchronize prior memory accesses before cache maintenance
	__asm__ volatile("dsb sy" : : : "memory");
	for (uintptr_t line = start; line < end; line += lineSize)
	{
		// Clean and invalidate each cache line by virtual address to the Point of Coherency (PoC)
		__asm__ volatile("dc civac, %0" : : "r"(line) : "memory");
	}
	// Ensure all clean-and-invalidate operations finish before continuing
	__asm__ volatile("dsb sy" : : : "memory");
#endif
}
