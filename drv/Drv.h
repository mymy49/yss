/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV__H_
#define YSS_DRV__H_

#include <yss/Mutex.h>
#include <drv/mcu.h>

class Dma;

/**
 * @file Drv.h
 * @brief Base peripheral driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Drv
 * @brief Base class for all hardware peripheral drivers in yss OS.
 *
 * Inherits from `Mutex` to provide thread-safe locking (`lock()` / `unlock()`) for
 * derived peripheral drivers. Supplies a uniform interface for peripheral clock gating,
 * interrupt controller enabling, hardware peripheral reset, clock frequency querying,
 * optional DMA channel acquisition, and ARMv8-A data cache maintenance.
 *
 * Derived peripheral driver classes pass platform-specific control callbacks via
 * `Drv::setup_t` at construction time, decoupling generic driver logic from MCU-specific
 * clock/reset/interrupt registers.
 *
 * @author Yoon-Ki Hong
 */
class Drv : public Mutex
{
  public:
	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for base driver initialization.
	 *
	 * Holds platform-specific callbacks that replace the legacy individual-pointer
	 * constructor interface.
	 */
	struct setup_t
	{
		void (*clockFunc)(bool en);        ///< Function pointer to enable or disable the peripheral clock.
		void (*nvicFunc)(bool en);         ///< Function pointer to enable or disable the peripheral interrupt.
		void (*resetFunc)(void);           ///< Function pointer to assert/release a peripheral hardware reset.
		uint32_t (*getClockFunc)(void);    ///< Function pointer to retrieve the current peripheral clock frequency in Hz.
	};

	/**
	 * @brief Enables or disables the clock of the peripheral.
	 * @param[in] en True to enable the clock, false to disable it.
	 * @note Has no effect if no clock callback was registered during construction.
	 */
	void enableClock(bool en = true);

	/**
	 * @brief Enables or disables the interrupt of the peripheral in the interrupt controller.
	 * @param[in] en True to enable the interrupt, false to disable it.
	 * @note Has no effect if no interrupt callback was registered during construction.
	 */
	void enableInterrupt(bool en = true);

	/**
	 * @brief Resets the peripheral hardware.
	 * @note Has no effect if no reset callback was registered during construction.
	 */
	void reset(void);

	/**
	 * @brief Gets the current operating clock frequency of the peripheral.
	 * @return Current peripheral clock frequency in Hz, or 0 if no clock-query callback is registered.
	 */
	uint32_t getClockFrequency(void);

#if defined(YSS__UART_RX_DMA)
	/**
	 * @brief Gets a high-priority DMA channel for exclusive occupancy by this driver.
	 * @return Pointer to the acquired `Dma` channel instance.
	 * @note Blocks by yielding the current thread until a DMA channel becomes available.
	 */
	Dma* getOccupancyDma(void);

	/**
	 * @brief Gets the first available idle DMA channel for this driver.
	 * @return Pointer to an idle `Dma` channel instance.
	 * @note Blocks by yielding the current thread until a DMA channel becomes available.
	 */
	Dma* getIdleDma(void);
#endif
	
	// The following functions are system functions and must not be called by the user application.
	
	/**
	 * @brief Legacy constructor for Drv using individual callback function pointers.
	 * @param[in] clockFunc Callback to enable or disable the peripheral clock.
	 * @param[in] nvicFunc Callback to enable or disable the peripheral interrupt.
	 * @param[in] resetFunc Optional callback to reset the peripheral hardware (default: 0).
	 * @deprecated Prefer `Drv(const setup_t &setup)` so the clock-query callback is also initialized.
	 */
	Drv(void (*clockFunc)(bool en), void (*nvicFunc)(bool en), void (*resetFunc)(void) = 0);

	/**
	 * @brief Constructs a Drv instance from a setup_t configuration structure.
	 * @param[in] setup Reference to the hardware callback setup structure.
	 */
	Drv(const setup_t &setup);

	/**
	 * @brief Default constructor for Drv, initializing all callbacks to null.
	 */
	Drv(void);

	/**
	 * @brief Cleans the data cache (D-Cache) for the specified memory range.
	 *
	 * @param[in] addr Starting address of the memory region to clean.
	 * @param[in] size Size of the memory region in bytes.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning This function targets 64-byte cache lines on ARMv8-A (e.g., Cortex-A35) architectures
	 *          and executes inline AArch64 `dc cvac` instructions.
	 * @note Call this before starting a Memory-to-Peripheral DMA transfer so that dirty cache lines
	 *       are written back to main memory (Point of Coherency).
	 * @pre addr must point to a valid cacheable memory region when size > 0.
	 * @post All 64-byte cache lines covering `[addr, addr + size)` are cleaned to the Point of Coherency.
	 * @deprecated None.
	 */
	static void cleanDCache(void *addr, uint32_t size);

	/**
	 * @brief Invalidates the data cache (D-Cache) for the specified memory range.
	 *
	 * @param[in] addr Starting address of the memory region to invalidate.
	 * @param[in] size Size of the memory region in bytes.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning Any dirty data residing in the same 64-byte cache lines as `[addr, addr + size)` will be
	 *          discarded without being written back to main memory. Ensure buffers are cache-line aligned
	 *          or use `cleanInvalidateDCache()` when sharing cache lines.
	 * @note Call this after a Peripheral-to-Memory DMA transfer completes so subsequent CPU reads
	 *       fetch the updated data from main memory rather than stale cache entries.
	 * @pre addr must point to a valid cacheable memory region when size > 0.
	 * @post All 64-byte cache lines covering `[addr, addr + size)` are invalidated to the Point of Coherency.
	 * @deprecated None.
	 */
	static void invalidateDCache(void *addr, uint32_t size);

	/**
	 * @brief Cleans and invalidates the data cache (D-Cache) for the specified memory range.
	 *
	 * @param[in] addr Starting address of the memory region to clean and invalidate.
	 * @param[in] size Size of the memory region in bytes.
	 * @return None.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-02
	 * @warning This function targets 64-byte cache lines on ARMv8-A (e.g., Cortex-A35) architectures
	 *          and executes inline AArch64 `dc civac` instructions.
	 * @note Useful before bidirectional or receive DMA operations on buffers that may contain
	 *       dirty cache lines or share cache lines with adjacent variables.
	 * @pre addr must point to a valid cacheable memory region when size > 0.
	 * @post All 64-byte cache lines covering `[addr, addr + size)` are written back and invalidated.
	 * @deprecated None.
	 */
	static void cleanInvalidateDCache(void *addr, uint32_t size);

protected :

private :
	void (*mClockFunc)(bool en);     ///< Function pointer to control peripheral clock.
	void (*mNvicFunc)(bool en);      ///< Function pointer to control NVIC interrupts.
	void (*mResetFunc)(void);        ///< Function pointer to reset peripheral.
	uint32_t (*mGetClockFunc)(void); ///< Function pointer to retrieve peripheral clock frequency.
};

#endif

