/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

// Core system initialization logic for YSS OS.

#include <yss.h>
#include <config.h>
#include <yss/malloc.h>
#include <yss/event.h>
#include <instance.h>
#include <yss/hmalloc.h>
#include <drv/peripherals.h>
#include <string.h>
#include <yss/debug.h>

// Address layout constants for clearing the SDRAM L-heap cluster bitmap and metadata table.
#define YSS_L_HEAP_TOTAL_CLUSTER_SIZE		(YSS_L_HEAP_SIZE / YSS_L_HEAP_CLUSTER_SIZE / 32)
#define YSS_L_HEAP_CLUSTER_BASE_ADDR		(YSS_SDRAM_ADDR)
#define YSS_L_HEAP_TABLE_BASE_ADDR			(YSS_L_HEAP_CLUSTER_BASE_ADDR + YSS_L_HEAP_TOTAL_CLUSTER_SIZE * sizeof(int32_t))
#define YSS_L_HEAP_BASE_ADDR				(YSS_L_HEAP_TABLE_BASE_ADDR + YSS_L_MAX_NUM_OF_MALLOC * 12)

void initializeDma(void);

void initializeDmaCopy(void);

void initializeSystemTime(void);

void initializeDelayTimer(void);

void initializeMultiCore(void);

void enable_simple_mmu_cache();

void initializeScheduler();

/**
 * @details Zero-initializes the SDRAM local heap (L-heap) cluster bitmap and allocation table
 *          region between `YSS_SDRAM_ADDR` and `YSS_L_HEAP_BASE_ADDR` when `YSS_L_HEAP_USE` is true.
 * @see lmalloc(), SystemInit()
 */
void initializeLheap(void)
{
#if YSS_L_HEAP_USE == true
	uint32_t *sdram = (uint32_t *)YSS_SDRAM_ADDR;
	
	// Zero the SDRAM local heap metadata area (bitmap + table) so allocator state starts clean.
	memset(sdram, 0x00, YSS_L_HEAP_BASE_ADDR - YSS_SDRAM_ADDR);
#endif
}

/**
 * @details Zero-initializes the Core Coupled Memory (CCM) heap metadata region from
 *          `CCMDATARAM_BASE` up to `YSS_C_HEAP_BASE_ADDR` when `YSS_C_HEAP_USE` is enabled.
 * @see cmalloc(), SystemInit()
 */
void initializeCheap(void)
{
#if YSS_C_HEAP_USE == true && defined(CCMDATARAM_BASE)
	uint32_t *ccm = (uint32_t *)CCMDATARAM_BASE;

	// Clear the CCM RAM heap metadata words so the allocator starts from a clean state.
	while ((uint32_t)ccm < YSS_C_HEAP_BASE_ADDR)
		*ccm++ = 0;
#endif
}

/**
 * @details Brings up all core YSS OS runtime services in startup order:
 *          1. Initializes the system microsecond/millisecond runtime timer, per-core scheduler
 *             sleep threads (initializeScheduler()), and optional hardware delay timer.
 *          2. Initializes the global mutex subsystem and configures the preemptive scheduler tick
 *             (PendSV at lowest priority + SysTick on Cortex-M, or Secure Physical Timer + SGI0 on Cortex-A35).
 *          3. Initializes DMA channels and DMA-based memory copy helpers if supported.
 *          4. Initializes DMA2D, GUI pointer event queue, and EXTI / GPIO port interrupts if enabled.
 *          5. Starts secondary cores on multi-core targets and globally enables processor IRQs.
 * @see yss.h, initializeScheduler(), Mutex::initializeMutex(), SysTick_Handler(), PendSV_Handler()
 */
void initializeYss(void)
{
#if !defined(YSS_DRV_TIMER_UNSUPPORTED) || defined(YSS__RUNTIME_SUPPORT)
	// Start the free-running hardware runtime timer used by runtime::getUsec()/getMsec().
	initializeSystemTime();
#endif

	// Allocate and initialize each core's dedicated idle/sleep thread before enabling scheduler ticks.
	initializeScheduler();

#if defined YSS_DELAY_TIMER
	// Configure the dedicated one-shot hardware timer backing sleeping thread::delayUs().
	initializeDelayTimer();
#endif

	// Mark the global mutex subsystem as initialized before threads contend on driver locks.
	Mutex mutex;
	mutex.initializeMutex();

	// Configure the architecture-specific scheduler tick and context-switch interrupts.
#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
	// Assign lowest priority (15) to PendSV so context switches never preempt peripheral ISRs.
    __setInterruptPriority(PendSV_IRQn, 15);
	SysTick_Config(THREAD_GIVEN_CLOCK);
#elif defined(YSS__CORE_CA35_H_GENERIC)
	// Mask physical timers before programming the Cortex-A35 Secure Physical Timer period.
	__disableInterrupt(NonSecPhysicalTimer_IRQn);
	__disableInterrupt(SecPhysicalTimer_IRQn);

	uint32_t clk = raw_read_cntfrq_el0();
 
	// Program initial countdown value and enable the secure physical timer.
	raw_write_cntps_tval_el1(clk / THREAD_GIVEN_CLOCK);
	__ISB();
	
	raw_write_cntps_ctl_el1(1);
	__ISB();

	// Enable the timer interrupt and SGI0 (used for software-triggered context switches).
	__setInterruptPriority(SecPhysicalTimer_IRQn, 0x10); 
	__enableInterrupt(SecPhysicalTimer_IRQn);
	
    GIC_SetPriority(SGI0_IRQn, 0x10);
    GIC_EnableIRQ(SGI0_IRQn);
	GIC_SetGroup(SGI0_IRQn, 0);
#endif

	// Initialize system DMA channels and optional DMA memory-copy helper.
#if !defined(YSS_DRV_DMA_UNSUPPORTED)
	initializeDma();

#if defined(YSS__DMA_ALLOCATION)
	initializeDmaCopy();
#endif
#endif

	// Initialize 2D graphics accelerator if GUI and DMA2D are enabled.
#if USE_GUI == true && !defined(YSS_DRV_DMA2D_UNSUPPORTED) && defined(DMA2D_ENABLE)
	dma2d.enableClock(true);
	dma2d.initialize();
	dma2d.__enableInterrupt(true);
#endif

	// Initialize GUI touchscreen/pointer event queue when configured.
#if defined(DMA2D) && USE_GUI && YSS_L_HEAP_USE && USE_EVENT && !defined(YSS_DRV_DMA2D_UNSUPPORTED)
	event::init();
#endif

	// Enable external interrupt controller or per-port GPIO interrupts depending on MCU family.
#if defined(EXTI)
	exti.enableClock(true);
	exti.__enableInterrupt(true);
#elif defined(__M46x_SUBFAMILY)
#if defined(PA) && defined(PA_EXIST)
	gpioA.enableInterrupt();
#endif
#if defined(PB) && defined(PB_EXIST)
	gpioB.enableInterrupt();
#endif
#if defined(PC) && defined(PC_EXIST)
	gpioC.enableInterrupt();
#endif
#if defined(PD) && defined(PD_EXIST)
	gpioD.enableInterrupt();
#endif
#if defined(PE) && defined(PE_EXIST)
	gpioE.enableInterrupt();
#endif
#if defined(PF) && defined(PF_EXIST)
	gpioF.enableInterrupt();
#endif
#if defined(PG) && defined(PG_EXIST)
	gpioG.enableInterrupt();
#endif
#if defined(PH) && defined(PH_EXIST)
	gpioH.enableInterrupt();
#endif
#if defined(PI) && defined(PI_EXIST)
	gpioI.enableInterrupt();
#endif
#if defined(PJ) && defined(PJ_EXIST)
	gpioJ.enableInterrupt();
#endif
#endif

#if YSS__CORE_COUNT > 1
	// Bring up secondary processor cores on multi-core MCUs.
	initializeMultiCore();
#endif

	// Globally unmask interrupts now that core OS subsystems are ready.
	__enable_irq();
}

