/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more
 * details.
 */

#ifndef YSS_DRV_SPI__H_
#define YSS_DRV_SPI__H_

#include "Drv.h"
#include <yss/error.h>

/**
 * @file Spi.h
 * @brief Serial Peripheral Interface (SPI) base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Spi
 * @brief Abstract base driver class for Serial Peripheral Interface (SPI) peripherals.
 *
 * Inherits from `Drv` (including `Mutex` locking) and defines the portable interface for
 * master/slave SPI initialization, per-device bus specification switching (CPOL/CPHA mode,
 * max clock frequency, 4-bit to 32-bit word width), single-word and block transmission
 * (`transmit()`), and full-duplex exchange (`exchange()`). On supported platforms (e.g.,
 * Nuvoton), block transfers automatically leverage PDMA while yielding the calling thread.
 *
 * ### Initialization & Transaction Example
 * @code
 * gpioA.setAsAltFunc(5, Gpio::PA5_SPI1_SCK);
 * gpioA.setAsAltFunc(6, Gpio::PA6_SPI1_MISO);
 * gpioA.setAsAltFunc(7, Gpio::PA7_SPI1_MOSI);
 *
 * spi1.enableClock();
 * const Spi::config_t spiConfig = { Spi::MODE_MAIN };
 * spi1.initialize(spiConfig);
 * spi1.enableInterrupt();
 *
 * static const Spi::specification_t spec = {
 *     Spi::CLOCK_MODE_MODE0, // CPOL=0, CPHA=0
 *     10000000,              // 10 MHz max clock
 *     Spi::BIT_BIT8          // 8-bit data frame
 * };
 *
 * spi1.lock();
 * spi1.setSpecification(spec);
 * gpioA.setOutput(4, false);           // Assert CS Low
 * uint8_t rx = spi1.exchange(0x55);    // Full-duplex single-byte exchange
 * gpioA.setOutput(4, true);            // Deassert CS High
 * spi1.unlock();
 * @endcode
 *
 * @note Pass a static or persistent `specification_t` instance to `setSpecification()` so
 *       derived drivers can cache `mLastSpec` by pointer and skip redundant register updates.
 * @author Yoon-Ki Hong
 */
class Spi : public Drv {
public:
  /**
   * @enum mode_t
   * @brief SPI operating role (master or slave).
   */
  typedef enum {
    MODE_MAIN = 0, ///< Master (main) mode: drives the serial clock (SCK).
    MODE_SUB,      ///< Slave (sub) mode: receives the serial clock from an external master.
  } mode_t;

  /**
   * @enum clockMode_t
   * @brief SPI clock polarity (CPOL) and phase (CPHA) modes.
   */
  typedef enum {
    CLOCK_MODE_MODE0 = 0, ///< CPOL=0, CPHA=0 (idle Low, sample on leading/rising edge)
    CLOCK_MODE_MODE1,     ///< CPOL=0, CPHA=1 (idle Low, sample on trailing/falling edge)
    CLOCK_MODE_MODE2,     ///< CPOL=1, CPHA=0 (idle High, sample on leading/falling edge)
    CLOCK_MODE_MODE3,     ///< CPOL=1, CPHA=1 (idle High, sample on trailing/rising edge)
  } clockMode_t;

  /**
   * @enum bit_t
   * @brief SPI transfer frame word width (4-bit to 32-bit, subject to target hardware limits).
   */
  typedef enum {
    BIT_BIT4  = 0,  ///< 4-bit transfer width
    BIT_BIT5,       ///< 5-bit transfer width
    BIT_BIT6,       ///< 6-bit transfer width
    BIT_BIT7,       ///< 7-bit transfer width
    BIT_BIT8,       ///< 8-bit transfer width (most common)
    BIT_BIT9,       ///< 9-bit transfer width
    BIT_BIT10,      ///< 10-bit transfer width
    BIT_BIT11,      ///< 11-bit transfer width
    BIT_BIT12,      ///< 12-bit transfer width
    BIT_BIT13,      ///< 13-bit transfer width
    BIT_BIT14,      ///< 14-bit transfer width
    BIT_BIT15,      ///< 15-bit transfer width
    BIT_BIT16,      ///< 16-bit transfer width
    BIT_BIT17,      ///< 17-bit transfer width
    BIT_BIT18,      ///< 18-bit transfer width
    BIT_BIT19,      ///< 19-bit transfer width
    BIT_BIT20,      ///< 20-bit transfer width
    BIT_BIT21,      ///< 21-bit transfer width
    BIT_BIT22,      ///< 22-bit transfer width
    BIT_BIT23,      ///< 23-bit transfer width
    BIT_BIT24,      ///< 24-bit transfer width
    BIT_BIT25,      ///< 25-bit transfer width
    BIT_BIT26,      ///< 26-bit transfer width
    BIT_BIT27,      ///< 27-bit transfer width
    BIT_BIT28,      ///< 28-bit transfer width
    BIT_BIT29,      ///< 29-bit transfer width
    BIT_BIT30,      ///< 30-bit transfer width
    BIT_BIT31,      ///< 31-bit transfer width
    BIT_BIT32,      ///< 32-bit transfer width
  } bit_t;

  /**
   * @struct specification_t
   * @brief Per-device SPI bus timing, clock mode, and word width specification.
   * @note Reapply via `setSpecification()` when switching between slave devices sharing one bus.
   */
  typedef struct {
    clockMode_t mode;   ///< SPI clock polarity and phase mode (CPOL/CPHA).
    int32_t maxFreq;    ///< Maximum allowed SPI clock frequency in Hz.
    bit_t bit;          ///< Data word width (bits per SPI transfer frame).
  } specification_t;

  /**
   * @struct config_t
   * @brief One-time initialization configuration for the SPI peripheral.
   */
  typedef struct {
    mode_t mode; ///< SPI operating role (`MODE_MAIN` or `MODE_SUB`).
  } config_t;

	/**
	 * @brief Initializes the SPI peripheral in master or slave role.
	 * @param[in] config One-time SPI configuration parameters.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	virtual error_t initialize(config_t config) = 0;

  /**
   * @brief Applies the clock mode, maximum frequency, and word width specification.
   * @param[in] spec Persistent specification structure for the target slave device.
   * @return `error_t::ERROR_NONE` on success, or an error code on failure.
   * @pre Acquire bus ownership via `lock()` before switching specifications in multi-threaded code.
   */
  virtual error_t setSpecification(const specification_t &spec) = 0;

  /**
   * @brief Transmits a single data word and discards the simultaneously received word.
   * @param[in] data Word value to transmit.
   */
  virtual void transmit(uint32_t data) = 0;

  /**
   * @brief Transmits a contiguous block of data and discards received data.
   * @param[in] src Pointer to the source buffer to transmit.
   * @param[in] size Number of bytes (or transfer units) to transmit.
   * @param[in] timeout Maximum wait time in milliseconds (default: 1000 ms).
   * @return `error_t::ERROR_NONE` on success, or an error code on timeout/failure.
   */
  virtual error_t transmit(void *src, int32_t size, uint32_t timeout = 1000) = 0;

  /**
   * @brief Performs a full-duplex single-word SPI exchange.
   * @param[in] data Word value to transmit.
   * @return Word value received simultaneously from the slave.
   */
  virtual uint32_t exchange(uint32_t data) = 0;

  /**
   * @brief Performs an in-place full-duplex block SPI exchange.
   * @param[in,out] des Buffer providing TX bytes on entry and overwritten with RX bytes on return.
   * @param[in] size Number of bytes (or transfer units) to exchange.
   * @param[in] timeout Maximum wait time in milliseconds (default: 1000 ms).
   * @return `error_t::ERROR_NONE` on success, or an error code on timeout/failure.
   */
  virtual error_t exchange(void *des, int32_t size, uint32_t timeout = 1000) = 0;

  // The following are internal functions and do not need to be called by the
  // user application.

  /**
   * @brief Constructs an Spi base driver instance.
   * @param[in] drvSetup Base `Drv` hardware setup configuration.
   */
  Spi(const Drv::setup_t drvSetup);

protected:
  const specification_t *mLastSpec; ///< Pointer to the most recently applied `specification_t`.
  mode_t mMode;                     ///< Configured SPI operating role (`MODE_MAIN` or `MODE_SUB`).
};

#endif

// Initialization guide:
//		- Use Gpio::setAsAltFunc() to configure target pins for SPI function.
//		- Supply clock to the peripheral using enableClock().
//		- Call initialize() to configure the device role.
//		- Enable SPI interrupts using enableInterrupt().

// Transmit/Exchange guide:
//		- Call lock() to prevent concurrent access from other threads.
//		- Call setSpecification() to configure the transmission specs for the target device.
//		- Set the Chip Select (CS) pin of the target device to Low.
//		- Call transmit() or exchange() to transfer data.
//		- Set the Chip Select (CS) pin of the target device to High.
//		- Call unlock() to release ownership.
