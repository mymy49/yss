/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Rtc.h
 * @brief Real-Time Clock (RTC) driver class header file.
 * @note Currently conditionally disabled via `#if false`; `YSS_DRV_RTC_UNSUPPORTED` is defined.
 * @author Yoon-Ki Hong
 */

#ifndef YSS_DRV_RTC__H_
#define YSS_DRV_RTC__H_

#include <drv/mcu.h> ///< MCU target selection and macro definitions

#if false

typedef volatile uint32_t		YSS_RTC_Peri; ///< Hardware RTC peripheral register type

#else

#define YSS_DRV_RTC_UNSUPPORTED ///< Defined when the RTC driver is not enabled for the current build

#endif

#ifndef YSS_DRV_RTC_UNSUPPORTED

#include "Drv.h"              ///< Base driver class (clock, NVIC, reset management)

/**
 * @class Rtc
 * @brief Driver class for on-chip Real-Time Clock (RTC) and calendar peripherals.
 *
 * Inherits from `Drv` and provides low-power timekeeping through either a 32-bit
 * free-running counter or hardware BCD calendar registers (year, month, day, weekday,
 * hour, minute, second, sub-second) backed by LSE/LSI oscillators on supported STM32
 * targets (F4/F7/G4/L0). Hardware write-protection is managed internally via `unprotect()`
 * and `protect()`.
 *
 * ### Calendar Read Example (when enabled)
 * @code
 * rtc.init(RTC_LSE, 32768); // Use 32.768 kHz LSE crystal
 *
 * uint8_t year  = rtc.getYear();
 * uint8_t month = rtc.getMonth();
 * uint8_t day   = rtc.getDay();
 * uint8_t hour  = rtc.getHour();
 * uint8_t min   = rtc.getMin();
 * uint8_t sec   = rtc.getSec();
 * @endcode
 *
 * @author Yoon-Ki Hong
 */
class Rtc : public Drv
{
	YSS_RTC_Peri *mPeri; ///< Pointer to the hardware RTC peripheral register block.

	/**
	 * @brief Removes hardware write protection from the RTC registers before write access.
	 */
	void unprotect(void);

	/**
	 * @brief Re-applies hardware write protection to the RTC registers after write access.
	 */
	void protect(void);

  public:
	/**
	 * @brief Constructs an Rtc driver instance.
	 * @param[in] peri Pointer to the hardware RTC peripheral register block.
	 * @param[in] clockFunc Callback to enable or disable the RTC peripheral clock.
	 * @param[in] nvicFunc Callback to enable or disable the RTC NVIC interrupt.
	 * @param[in] resetFunc Callback to reset the RTC peripheral hardware.
	 */
	Rtc(YSS_RTC_Peri *peri, void (*clockFunc)(bool en), void (*nvicFunc)(bool en), void (*resetFunc)(void));

	/**
	 * @brief Initializes and starts the RTC peripheral with the selected clock source.
	 * @param[in] src Target-specific RTC clock source selector (e.g., LSE or LSI).
	 * @param[in] freq Frequency of the selected clock source in Hz (e.g., 32768).
	 * @param[in] lseDrive LSE oscillator drive strength (0 = lowest, 3 = highest; default: 0).
	 * @return True on success, false on initialization failure.
	 * @pre Must be called before reading or writing calendar/counter values.
	 */
	bool init(uint8_t src, uint32_t freq, uint8_t lseDrive = 0);

	/**
	 * @brief Refreshes internally cached or shadowed calendar register values from hardware.
	 * @note Call before polling calendar fields on targets that use shadow registers.
	 */
	void refresh(void);

	/**
	 * @brief Gets the current 32-bit RTC free-running counter value.
	 * @return Current 32-bit counter value.
	 */
	uint32_t getCounter(void);

	/**
	 * @brief Sets the 32-bit RTC free-running counter value.
	 * @param[in] cnt Target counter value.
	 * @return True on success, false on failure.
	 */
	bool setCounter(uint32_t cnt);

#if defined(STM32F7) || defined(STM32F4) || defined(STM32L0) || defined(STM32G4)
	/**
	 * @brief Gets the current two-digit year from the RTC calendar (0–99).
	 * @return Two-digit year value (e.g., 24 for 2024).
	 */
	uint8_t getYear(void);

	/**
	 * @brief Sets the two-digit year in the RTC calendar.
	 * @param[in] year Two-digit year value (0–99).
	 * @return True on success, false on failure.
	 */
	bool setYear(uint8_t year);

	/**
	 * @brief Gets the current month from the RTC calendar (1–12).
	 * @return Month value (1–12).
	 */
	uint8_t getMonth(void);

	/**
	 * @brief Sets the month in the RTC calendar.
	 * @param[in] month Month value (1–12).
	 * @return True on success, false on failure.
	 */
	bool setMonth(uint8_t month);

	/**
	 * @brief Gets the current day of the month from the RTC calendar (1–31).
	 * @return Day-of-month value (1–31).
	 */
	uint8_t getDay(void);

	/**
	 * @brief Sets the day of the month in the RTC calendar.
	 * @param[in] day Day-of-month value (1–31).
	 * @return True on success, false on failure.
	 */
	bool setDay(uint8_t day);

	/**
	 * @brief Gets the current weekday from the RTC calendar.
	 * @return Weekday value (1 = Monday .. 7 = Sunday, hardware-dependent).
	 */
	uint8_t getWeekDay(void);

	/**
	 * @brief Sets the weekday in the RTC calendar.
	 * @param[in] weekDay Weekday value.
	 * @return True on success, false on failure.
	 */
	bool setWeekDay(uint8_t weekDay);

	/**
	 * @brief Gets the current hour from the RTC calendar (0–23).
	 * @return Hour value in 24-hour format.
	 */
	uint8_t getHour(void);

	/**
	 * @brief Sets the hour in the RTC calendar.
	 * @param[in] hour Hour value (0–23).
	 * @return True on success, false on failure.
	 */
	bool setHour(uint8_t hour);

	/**
	 * @brief Gets the current minute from the RTC calendar (0–59).
	 * @return Minute value (0–59).
	 */
	uint8_t getMin(void);

	/**
	 * @brief Sets the minute in the RTC calendar.
	 * @param[in] min Minute value (0–59).
	 * @return True on success, false on failure.
	 */
	bool setMin(uint8_t min);

	/**
	 * @brief Gets the current second from the RTC calendar (0–59).
	 * @return Second value (0–59).
	 */
	uint8_t getSec(void);

	/**
	 * @brief Sets the second in the RTC calendar.
	 * @param[in] min Second value (0–59).
	 * @return True on success, false on failure.
	 */
	bool setSec(uint8_t min);

	/**
	 * @brief Gets the raw sub-second countdown register value from the RTC.
	 * @return Raw sub-second register value (resolution depends on RTC prescaler).
	 */
	uint16_t getSubsec(void);
#endif
};

#endif

#endif

