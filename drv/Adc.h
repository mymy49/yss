/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more
 * details.
 */

#ifndef YSS_DRV_ADC__H_
#define YSS_DRV_ADC__H_

#include "Drv.h"
#include <yss/error.h>

#include <drv/Drv.h>
#include <yss/error.h>

/**
 * @file Adc.h
 * @brief ADC (Analog-to-Digital Converter) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Adc
 * @brief Abstract base driver class for ADC (Analog-to-Digital Converter) peripherals.
 *
 * Inherits from `Drv` and manages multi-channel analog-to-digital conversions by
 * time-sharing a single ADC peripheral across registered input channels via interrupts.
 * Each channel can be configured independently with a qualitative Low Pass Filter (LPF)
 * level and a virtual output resolution bit depth (12-bit through 16-bit).
 *
 * ### Initialization Flow
 * 1. Configure the target GPIO pins as analog inputs using `Gpio::setAsAnalog()`.
 * 2. Supply clock to the ADC peripheral using `enableClock()`.
 * 3. Initialize the ADC driver and allocate channel slots using `initialize()`.
 * 4. Register each input channel with `add()`.
 * 5. Enable the peripheral interrupt using `enableInterrupt()`.
 * 6. Start continuous conversion using `convert(true)`.
 *
 * ### Usage Example
 * @code
 * gpioA.setAsAnalog(4); // Configure GPIOA pin 4 as analog input
 *
 * adc1.enableClock();
 * adc1.initialize(1); // Allocate 1 ADC channel slot
 *
 * // Register channel 4 with LPF level 10 and 12-bit resolution
 * adc1.add(define::gpio::analog::PA4_ADC_IN4, Adc::LPF_LV10, Adc::RES_BIT12);
 *
 * adc1.enableInterrupt();
 * adc1.convert(true); // Start converting
 *
 * // Later, read the converted result for registered index 0
 * int32_t result = adc1.getResult(0);
 * @endcode
 *
 * @note Because the ISR rotates sequentially through registered channels after each
 *       conversion, the effective sampling period of each channel equals the sum of
 *       conversion times of all registered channels. For latency-sensitive inputs,
 *       assign them to a dedicated ADC instance.
 * @note The LPF level is qualitative rather than frequency-calibrated to minimize
 *       ISR CPU overhead. When LPF is active, the filtered accumulator can provide
 *       an interpolated virtual resolution higher than the physical ADC resolution.
 * @author Yoon-Ki Hong
 */
class Adc : public Drv {
public:
  /**
   * @enum lpfLv_t
   * @brief Qualitative Low Pass Filter (LPF) levels for ADC channels.
   * @note Higher levels provide stronger smoothing at the cost of slower step response.
   */
  typedef enum {
    LPF_LV0 = 0, ///< LPF Level 0 (Filter disabled or minimum filtering)
    LPF_LV1,     ///< LPF Level 1
    LPF_LV2,     ///< LPF Level 2
    LPF_LV3,     ///< LPF Level 3
    LPF_LV4,     ///< LPF Level 4
    LPF_LV5,     ///< LPF Level 5
    LPF_LV6,     ///< LPF Level 6
    LPF_LV7,     ///< LPF Level 7
    LPF_LV8,     ///< LPF Level 8
    LPF_LV9,     ///< LPF Level 9
    LPF_LV10,    ///< LPF Level 10
    LPF_LV11,    ///< LPF Level 11
    LPF_LV12,    ///< LPF Level 12
    LPF_LV13,    ///< LPF Level 13
    LPF_LV14,    ///< LPF Level 14
    LPF_LV15,    ///< LPF Level 15
    LPF_LV16,    ///< LPF Level 16
    LPF_LV17,    ///< LPF Level 17
    LPF_LV18,    ///< LPF Level 18
    LPF_LV19,    ///< LPF Level 19
    LPF_LV20     ///< LPF Level 20
  } lpfLv_t;

  /**
   * @enum bit_t
   * @brief Virtual ADC output resolution bit depths (encoded as right-shift counts).
   * @note Virtual resolution can exceed physical ADC resolution when LPF is enabled.
   */
  typedef enum {
    RES_BIT12 = 19, ///< 12-bit resolution (right-shift by 19)
    RES_BIT13 = 18, ///< 13-bit resolution (right-shift by 18)
    RES_BIT14 = 17, ///< 14-bit resolution (right-shift by 17)
    RES_BIT15 = 16, ///< 15-bit resolution (right-shift by 16)
    RES_BIT16 = 15, ///< 16-bit resolution (right-shift by 15)
  } bit_t;

  /**
   * @struct channel_t
   * @brief Runtime state and configuration for a single registered ADC channel.
   */
  typedef struct {
    int32_t result;   ///< Accumulated and filtered raw ADC conversion value.
    lpfLv_t lpfLevel; ///< Low Pass Filter level applied to this channel.
    bit_t bit;        ///< Output resolution shift configuration for this channel.
  } channel_t;

  /**
   * @brief Initializes the ADC device and allocates internal channel storage.
   * @param[in] numOfChannel Number of ADC channels to operate (allocated from heap).
   * @return `error_t::ERROR_NONE` on success, or an error code on failure.
   * @note This call prepares internal driver state and memory; conversions do not
   *       begin until `convert(true)` is invoked.
   */
  virtual error_t initialize(uint8_t numOfChannel) = 0;

  /**
   * @brief Registers a hardware ADC input channel with its filter and resolution settings.
   * @param[in] ch Hardware ADC channel number to register.
   * @param[in] lpflv Low Pass Filter level for the channel.
   * @param[in] bit Virtual output resolution bit depth for the channel.
   * @return `error_t::ERROR_NONE` on success, or an error code if full or invalid.
   * @pre `initialize()` must have been called to allocate channel slots.
   */
  virtual error_t add(uint8_t ch, lpfLv_t lpflv, bit_t bit) = 0;

  /**
   * @brief Starts or stops continuous ADC conversions.
   * @param[in] en True to start conversions, false to stop them.
   * @return `error_t::ERROR_NONE` on success, or an error code on failure.
   */
  virtual error_t convert(bool en) = 0;

  /**
   * @brief Gets the scaled conversion result of a registered channel by registration index.
   * @param[in] index Registration index of the channel (`0` to `mChCount - 1`).
   * @return Scaled ADC conversion result, or `-1` if `index` is out of range.
   */
  int32_t getResult(uint8_t index);

  /**
   * @brief Constructs an Adc driver instance.
   * @param[in] drvSetup Base `Drv` hardware setup configuration.
   */
  Adc(const Drv::setup_t drvSetup);

protected:
  channel_t *mChannel; ///< Pointer to the dynamically allocated array of registered channels.
  uint8_t
      mConvertingIndex; ///< Index of the channel currently undergoing conversion.
  uint8_t mChCount;     ///< Number of currently registered channels.
  uint8_t mMaxChCount;  ///< Maximum number of channels allocated during initialization.

  /**
   * @brief Dynamically allocates memory for the channel configuration array.
   * @param[in] numOfCh Number of channel entries to allocate.
   * @return `error_t::ERROR_NONE` on success, or `error_t::MALLOC_FAILED` if allocation fails.
   */
  error_t malloc(uint8_t numOfCh);
};

#endif
