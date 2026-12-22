/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_CAPTURE__H_
#define YSS_DRV_CAPTURE__H_

#include <drv/peripherals.h>

#if defined(STM32F7) || defined(GD32F1) || defined(STM32F1) || defined(STM32F4) 

typedef TIM_TypeDef			YSS_CAPTURE_Peri;

#else

#define YSS_DRV_CAPTURE_UNSUPPORTED
typedef volatile uint32_t	YSS_CAPTURE_Peri;

#endif

#include "Drv.h"

/**
 * @file Capture.h
 * @brief Input Capture driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Capture
 * @brief Abstract base driver class for hardware Input Capture peripherals.
 *
 * Inherits from `Drv` and measures elapsed timer counts between consecutive edges of an
 * input waveform. On MCUs where Input Capture shares a general-purpose timer (e.g., STM32
 * TIM1–TIM14), concrete channel subclasses (`CaptureCh1`–`CaptureCh4`) manage each channel
 * while sharing the timer overflow update counter.
 *
 * ### Initialization Flow
 * 1. Configure the capture input GPIO pin as an alternate function via `Gpio::setAsAltFunc()`.
 * 2. Supply clock to the timer peripheral via `enableClock()`.
 * 3. Configure the prescaler and edge polarity via `initialize()`.
 * 4. Register the edge-detection ISR callback via `setIsr()`.
 * 5. Start the timer counter via `start()`.
 * 6. Enable the peripheral interrupt via `enableInterrupt()`.
 *
 * @note In the registered ISR callback, `cnt` provides the delta count since the previous
 *       captured edge (suitable for pulse-width or period calculation) and `accCnt` provides
 *       the cumulative 64-bit count since capture started.
 * @author Yoon-Ki Hong
 */
class Capture : public Drv
{
public:
	/**
	 * @enum edge_t
	 * @brief Input edge polarity options for capture detection.
	 */
	typedef enum
	{
		EDGE_RISING = 0, ///< Capture on rising edges
		EDGE_FALLING     ///< Capture on falling edges
	}edge_t;
	
	/**
	 * @brief Initializes the Capture peripheral prescaler and detection edge.
	 * @param[in] psc Prescaler value dividing the timer source clock.
	 * @param[in] option Input edge polarity to detect (default: `EDGE_RISING`).
	 */
	void initialize(uint32_t psc, edge_t option = EDGE_RISING);
	
	/**
	 * @brief Starts the capture timer counter.
	 */
	void start(void);

	/**
	 * @brief Stops the capture timer counter.
	 */
	void stop(void);
	
	/**
	 * @brief Registers the Interrupt Service Routine (ISR) callback invoked on each captured edge.
	 * @param[in] isr Callback receiving `cnt` (delta ticks since previous edge) and
	 *                `accCnt` (cumulative 64-bit ticks since start).
	 * @warning Calling any function that triggers a context switch inside an ISR callback
	 *          is strictly prohibited. Refer to `yss.h` for ISR-safe API restrictions.
	 */
	virtual void setIsr(void (*isr)(uint32_t cnt, uint64_t accCnt)) = 0;

	// The following functions are system functions and must not be called by the user application.

	/**
	 * @brief Internal handler called from the hardware timer update (overflow) ISR.
	 * @warning System function — do not call directly from user application code.
	 * @note Increments `*mUpdateCnt` to extend the hardware timer counter into a 64-bit range.
	 */
	void isrUpdate(void);

	/**
	 * @brief Internal handler computing delta and accumulated counts for a capture event.
	 * @param[in] ccr Capture/Compare Register (CCR) value latched at the capture event.
	 * @param[in] update True if a timer overflow (update) event occurred simultaneously.
	 * @warning System function — do not call directly from user application code.
	 */
	void isrCapture(int32_t ccr, bool update);

	/**
	 * @brief Gets the effective counting frequency of the capture timer after prescaling.
	 * @return Effective timer frequency in Hz.
	 */
	uint32_t getSourceFrequency(void);

	/**
	 * @brief Target-specific internal capture handler reading the channel CCR register.
	 * @param[in] update True if a timer overflow (update) event occurred simultaneously.
	 * @warning System function — do not call directly from user application code.
	 */
	virtual void isrCapture(bool update) = 0;

	/**
	 * @struct setup_t
	 * @brief Hardware setup configuration structure for the Capture driver.
	 */
	typedef struct
	{
		YSS_CAPTURE_Peri *peri;   ///< Pointer to the hardware timer peripheral register block.
		uint64_t *updateCnt;      ///< Pointer to the shared 64-bit timer overflow counter.
	}setup_t;

	/**
	 * @brief Constructs a Capture base driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup Capture-specific peripheral and update counter configuration.
	 */
	Capture(const Drv::setup_t &drvSetup, const setup_t &setup);

protected:
	YSS_CAPTURE_Peri *mPeri;                     ///< Pointer to the hardware peripheral register block.
	void (*mIsr)(uint32_t cnt, uint64_t accCnt);  ///< Registered edge-capture ISR callback.
	uint64_t *mUpdateCnt;                        ///< Pointer to the shared overflow update counter.
	uint64_t mLastUpdateCnt;                     ///< Overflow counter snapshot from the previous capture event.
	uint32_t mLastCcr;                           ///< CCR snapshot from the previous capture event.

	/**
	 * @brief Configures channel-specific capture hardware registers.
	 * @param[in] option Channel edge selection option (`edge_t`).
	 */
	virtual void initializeChannel(uint8_t option) = 0;
};

/**
 * @class CaptureCh1
 * @brief Input Capture Channel 1 driver class.
 *
 * Concrete `Capture` subclass managing Channel 1 of a shared timer peripheral. Monitors
 * the CH1 input pin and dispatches captured delta and accumulated counts to its registered
 * ISR callback.
 *
 * @author Yoon-Ki Hong
 */
class CaptureCh1 : public Capture
{
public:
	/**
	 * @brief Constructs a CaptureCh1 driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup Capture-specific hardware setup configuration.
	 */
	CaptureCh1(const Drv::setup_t &drvSetup, const Capture::setup_t &setup);
	
	/**
	 * @brief Handles raw Channel 1 capture interrupts by reading CCR1.
	 * @param[in] update True if a timer update event coincided with the capture.
	 * @warning System function — do not call directly from user application code.
	 */
	void isrCapture(bool update);

	/**
	 * @brief Registers the ISR callback for Channel 1 capture events.
	 * @param[in] isr Callback invoked on each Channel 1 edge capture.
	 */
	void setIsr(void (*isr)(uint32_t cnt, uint64_t accCnt));

protected :
	/**
	 * @brief Initializes Channel 1 input capture hardware settings.
	 * @param[in] option Edge polarity option (`edge_t`).
	 */
  	virtual void initializeChannel(uint8_t option);
};

/**
 * @class CaptureCh2
 * @brief Input Capture Channel 2 driver class.
 *
 * Concrete `Capture` subclass managing Channel 2 of a shared timer peripheral. Monitors
 * the CH2 input pin while sharing the timer counter and prescaler with other channels
 * on the same timer instance.
 *
 * @author Yoon-Ki Hong
 */
class CaptureCh2 : public Capture
{
  public:
	/**
	 * @brief Constructs a CaptureCh2 driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup Capture-specific hardware setup configuration.
	 */
	CaptureCh2(const Drv::setup_t &drvSetup, const Capture::setup_t &setup);
	
	/**
	 * @brief Handles raw Channel 2 capture interrupts by reading CCR2.
	 * @param[in] update True if a timer update event coincided with the capture.
	 * @warning System function — do not call directly from user application code.
	 */
	void isrCapture(bool update);

	/**
	 * @brief Registers the ISR callback for Channel 2 capture events.
	 * @param[in] isr Callback invoked on each Channel 2 edge capture.
	 */
	void setIsr(void (*isr)(uint32_t cnt, uint64_t accCnt));

protected :
	/**
	 * @brief Initializes Channel 2 input capture hardware settings.
	 * @param[in] option Edge polarity option (`edge_t`).
	 */
  	virtual void initializeChannel(uint8_t option);
};

/**
 * @class CaptureCh3
 * @brief Input Capture Channel 3 driver class.
 *
 * Concrete `Capture` subclass managing Channel 3 of a shared timer peripheral. Monitors
 * the CH3 input pin while sharing the timer counter and prescaler with other channels
 * on the same timer instance.
 *
 * @author Yoon-Ki Hong
 */
class CaptureCh3 : public Capture
{
  public:
	/**
	 * @brief Constructs a CaptureCh3 driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup Capture-specific hardware setup configuration.
	 */
	CaptureCh3(const Drv::setup_t &drvSetup, const Capture::setup_t &setup);
	
	/**
	 * @brief Handles raw Channel 3 capture interrupts by reading CCR3.
	 * @param[in] update True if a timer update event coincided with the capture.
	 * @warning System function — do not call directly from user application code.
	 */
	void isrCapture(bool update);

	/**
	 * @brief Registers the ISR callback for Channel 3 capture events.
	 * @param[in] isr Callback invoked on each Channel 3 edge capture.
	 */
	void setIsr(void (*isr)(uint32_t cnt, uint64_t accCnt));

protected :
	/**
	 * @brief Initializes Channel 3 input capture hardware settings.
	 * @param[in] option Edge polarity option (`edge_t`).
	 */
  	virtual void initializeChannel(uint8_t option);
};

/**
 * @class CaptureCh4
 * @brief Input Capture Channel 4 driver class.
 *
 * Concrete `Capture` subclass managing Channel 4 of a shared timer peripheral. Monitors
 * the CH4 input pin while sharing the timer counter and prescaler with other channels
 * on the same timer instance.
 *
 * @author Yoon-Ki Hong
 */
class CaptureCh4 : public Capture
{
  public:
	/**
	 * @brief Constructs a CaptureCh4 driver instance.
	 * @param[in] drvSetup Base `Drv` hardware setup configuration.
	 * @param[in] setup Capture-specific hardware setup configuration.
	 */
	CaptureCh4(const Drv::setup_t &drvSetup, const Capture::setup_t &setup);
	
	/**
	 * @brief Handles raw Channel 4 capture interrupts by reading CCR4.
	 * @param[in] update True if a timer update event coincided with the capture.
	 * @warning System function — do not call directly from user application code.
	 */
	void isrCapture(bool update);

	/**
	 * @brief Registers the ISR callback for Channel 4 capture events.
	 * @param[in] isr Callback invoked on each Channel 4 edge capture.
	 */
	void setIsr(void (*isr)(uint32_t cnt, uint64_t accCnt));

protected :
	/**
	 * @brief Initializes Channel 4 input capture hardware settings.
	 * @param[in] option Edge polarity option (`edge_t`).
	 */
  	virtual void initializeChannel(uint8_t option);
};

#endif
