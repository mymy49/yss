/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// Default CMSIS startup hooks and weak MCU support package (MSP) callbacks.

#include <config.h>
#include <yss.h>

void initializeSystem(void);
void initializeSystem1(void);

void initializeSdram(void);

void initializeLheap(void);
void initializeCheap(void);

extern "C"
{
/**
 * @details Early CMSIS reset hook invoked by startup assembly before C/C++ runtime
 *          initialization (`main()`). On multi-core targets, resets the system if entered
 *          unexpectedly from an active exception context. Calls the MCU-specific
 *          `initializeSystem()` clock/bus setup, followed by optional external SDRAM
 *          configuration (`initializeSdram()` + `initializeLheap()`) and CCM heap clearing.
 * @see initializeSystem(), initializeLheap(), initializeCheap()
 */
#if defined(CPU_MIMXRT1011DAE5A)
	void SystemInitHook(void)
#else
	void SystemInit(void)
#endif
	{
#if defined(YSS__MULTI_CORE)
		// Trigger a clean reset if SystemInit is entered while an exception (IPSR > 1) is active.
		if ((__get_xPSR() & 0x01FF) > 1) 
			NVIC_SystemReset();
#endif

		// Initialize the MCU system clocks and core power/flash settings via target MSP code.
#if !defined(__MCU_SMALL_SRAM_NO_SCHEDULE) && !defined(ERROR_MCU_NOT_ABLE)
		initializeSystem();
#endif

#if YSS_L_HEAP_USE == true
		// Invoke board-specific SDRAM controller initialization.
		initializeSdram();

		// Clear SDRAM local heap metadata before any early allocations occur.
		initializeLheap();
#endif
#if YSS_C_HEAP_USE == true
		// Clear Core Coupled Memory (CCM) heap metadata before any early allocations occur.
		yss::initializeCheap();
#endif
	}

#if YSS__CORE_COUNT >= 2
	/**
	 * @details Secondary-core early startup hook delegating to MCU-specific `initializeSystem1()`.
	 */
	void SystemInit1()
	{
		initializeSystem1();
	}
#endif

	/**
	 * @details Default weak CMSIS `SystemCoreClockUpdate()` stub; target MSPs may override if needed.
	 */
	void __attribute__((weak)) SystemCoreClockUpdate(void)
	{

	}
}

#if YSS_L_HEAP_USE == true
/**
 * @details Default weak SDRAM initialization hook; override in board support code when using `YSS_L_HEAP_USE`.
 */
void __attribute__((weak)) initializeSdram(void)
{
}
#endif

/**
 * @details Default weak DMA initialization hook; target MSPs may override to configure custom DMA setup.
 */
void __attribute__((weak)) initDma(void)
{
}
