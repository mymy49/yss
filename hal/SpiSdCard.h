/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file SpiSdCard.h
 * @brief SPI-mode SDHC/SDXC card mass-storage HAL driver header.
 * @author Yoon-Ki Hong
 * @date 2026-12-20
 */

#ifndef YSS_MODULE_SPI_SD_CARD__H_
#define YSS_MODULE_SPI_SD_CARD__H_

#include <yss/error.h>
#include <drv/Gpio.h>
#include <drv/Spi.h>
#include <yss/Mutex.h>
#include <hal/MassStorage.h>

/**
 * @class SpiSdCard
 * @brief HAL driver for accessing SDHC/SDXC memory cards over an SPI bus.
 * @details Inherits from `Drv` (for peripheral driver base functionality) and
 *          `MassStorage` (to provide a standard 512-byte block device interface
 *          compatible with yss file systems such as `Fat32`).
 *          Performs SPI-mode initialization (CMD0, CMD8, ACMD41, CMD58, CMD9)
 *          at 200 kHz and switches to 10 MHz for normal block transfers (CMD17).
 *
 * @code
 * // Example usage in board initialization (bsp.cpp):
 * SpiSdCard sdcard;
 * Fat32 fat32(sdcard);
 * Directory dir(fat32);
 *
 * SpiSdCard::config_t sdcardConfig =
 * {
 *     spi0,
 *     {&gpioC, 2},
 *     SpiSdCard::VOLTAGE_3p3V
 * };
 *
 * sdcard.initialize(sdcardConfig);
 * if(sdcard.connect() == error_t::ERROR_NONE)
 * {
 *     dir.initialize();
 * }
 * @endcode
 *
 * @author Yoon-Ki Hong
 * @date 2026-12-20
 */
class SpiSdCard : public Drv, public MassStorage
{
public :
	/**
	 * @brief Operating supply voltage levels mapped to OCR voltage window bits (bit 15..22).
	 */
	enum supplyVoltage_t
	{
		VOLTAGE_2p7V,	///< 2.7 V to 2.8 V supply range.
		VOLTAGE_2p8V,	///< 2.8 V to 2.9 V supply range.
		VOLTAGE_2p9V,	///< 2.9 V to 3.0 V supply range.
		VOLTAGE_3p0V,	///< 3.0 V to 3.1 V supply range.
		VOLTAGE_3p1V,	///< 3.1 V to 3.2 V supply range.
		VOLTAGE_3p2V,	///< 3.2 V to 3.3 V supply range.
		VOLTAGE_3p3V,	///< 3.3 V to 3.4 V supply range.
		VOLTAGE_3p4V	///< 3.4 V to 3.5 V supply range.
	};

	/**
	 * @brief Hardware configuration structure for initializing `SpiSdCard`.
	 */
	struct config_t
	{
		Spi &spi;					///< Reference to the SPI bus peripheral shared with or dedicated to the SD card.
		pin_t cs;					///< GPIO port and pin used as active-LOW Chip Select (CS).
		supplyVoltage_t voltage;	///< Host supply voltage level used to verify card OCR compatibility.
	};

	/**
	 * @brief Constructs a `SpiSdCard` instance with default disconnected state.
	 * @param[in] none
	 * @return none
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning none
	 * @note Sets `mIdleFlag = true`, `mConnectingFlag = false`, and `mBlockCount = 0`.
	 * @pre none
	 * @post Driver instance is ready for `initialize()`.
	 * @deprecated none
	 */
	SpiSdCard();

	/**
	 * @brief Executes the SPI-mode SD card initialization and identification sequence.
	 * @param[in] none
	 * @return error_t `ERROR_NONE` if an SDHC/SDXC card is initialized; otherwise an error code.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Only SDHC/SDXC (CSD v2.0) cards are currently supported; SDSC cards return `SDSC_NOT_SUPPORTED`.
	 * @note Sends 74+ dummy clocks, CMD0, CMD8, ACMD41, CMD58, and CMD9 at 200 kHz before enabling 10 MHz normal speed.
	 * @pre `initialize()` must have been called and the SPI peripheral must be initialized and enabled.
	 * @post On success, `mConnectingFlag` is set to true and `mBlockCount` holds the total 512-byte sector count.
	 * @deprecated none
	 */
	error_t connect();

	/**
	 * @brief Binds the SPI peripheral, Chip Select pin, and host supply voltage to this driver.
	 * @param[in] config Hardware configuration structure containing SPI reference, CS pin, and voltage.
	 * @return error_t Always returns `ERROR_NONE`.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning The CS GPIO pin must already be configured as an output before calling this function.
	 * @note Deasserts the CS pin (HIGH) to leave the SD card unselected.
	 * @pre SPI peripheral and CS GPIO pin must be configured.
	 * @post Driver stores hardware references and is ready for `connect()`.
	 * @deprecated none
	 */
	error_t initialize(config_t config);

	/**
	 * @brief Returns the fixed block (sector) size of the SD card in bytes.
	 * @param[in] none
	 * @return uint32_t Block size in bytes (always 512).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning none
	 * @note Overrides `MassStorage::getBlockSize()`.
	 * @pre none
	 * @post none
	 * @deprecated none
	 */
	uint32_t getBlockSize() override;

	/**
	 * @brief Returns the total number of 512-byte blocks reported by the connected SD card.
	 * @param[in] none
	 * @return uint32_t Total block count parsed from CSD v2.0 (`(C_SIZE + 1) * 1024`).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Returns 0 if `connect()` has not succeeded.
	 * @note Overrides `MassStorage::getNumOfBlock()`.
	 * @pre `connect()` must have succeeded to obtain a valid block count.
	 * @post none
	 * @deprecated none
	 */
	uint32_t getNumOfBlock() override;

	/**
	 * @brief Writes a single 512-byte block to the specified logical block address.
	 * @param[in] block Logical block (sector) index to write.
	 * @param[in] src Pointer to the 512-byte source buffer.
	 * @return error_t `ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Currently a stub returning `ERROR_NONE` without writing to the card.
	 * @note Overrides `MassStorage::write()`.
	 * @pre `connect()` must have succeeded.
	 * @post none
	 * @deprecated none
	 */
	error_t write(uint32_t block, void *src) override;

	/**
	 * @brief Reads a single 512-byte block from the specified logical block address via CMD17.
	 * @param[in] block Logical block (sector) index to read (block addressing for SDHC/SDXC).
	 * @param[out] des Pointer to the destination buffer (at least 512 bytes).
	 * @return error_t `ERROR_NONE` on success, otherwise an error code (`CMD_TIMEOUT`, `DATA_TIMEOUT`, or R1 error).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning `des` must point to a writable buffer of at least 512 bytes.
	 * @note Overrides `MassStorage::read()`.
	 * @pre `connect()` must have succeeded.
	 * @post Destination buffer `des` contains the 512-byte sector payload on success.
	 * @deprecated none
	 */
	error_t read(uint32_t block, void *des) override;

	/**
	 * @brief Reports whether an SD card is currently connected and initialized.
	 * @param[in] none
	 * @return bool True if `connect()` succeeded, false otherwise.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Does not poll physical card-detect pins; reflects internal connection state.
	 * @note Overrides `MassStorage::isConnected()`.
	 * @pre none
	 * @post none
	 * @deprecated none
	 */
	bool isConnected() override;

#if 0
	/**
	 * @brief Checks whether a card is physically detected in the slot.
	 *
	 * @details
	 * Reads the card detect GPIO pin (configured by `setDetectPin()`) and
	 * returns true if a card is present. If no detect pin is configured,
	 * this function always returns true.
	 *
	 * @return bool True if a card is detected, false otherwise.
	 */
	bool isDetected(void);

	/**
	 * @brief Configures the card detect GPIO pin and its active polarity.
	 *
	 * @param[in] pin             GPIO pin identifier used for card detection.
	 * @param[in] detectPolarity  If true, card is present when the pin is High;
	 *                            if false, card is present when the pin is Low.
	 */
	void setDetectPin(pin_t pin, bool detectPolarity = false);



	/**
	 * @brief Disconnects the card and powers down the SDMMC peripheral.
	 *
	 * @return error_t Returns ERROR_NONE on success.
	 */
	error_t disconnect(void);

	/**
	 * @brief Sets the supply voltage level for the SDMMC interface.
	 *
	 * @details
	 * Informs the driver of the actual SDMMC interface supply voltage (in volts).
	 * This is used to select the appropriate OCR voltage window during
	 * card initialization (e.g. 3.3 V for standard SD, 1.8 V for UHS-I).
	 *
	 * @param[in] vcc Supply voltage in volts (e.g. 3.3f).
	 */
	void setVcc(float vcc);


#endif
protected:
	/**
	 * @brief SPI-mode SD command response format types.
	 */
	enum resp_t : uint8_t
	{
		RESP_R1,	///< 1-byte standard R1 response.
		RESP_R5,	///< 5-byte response (R1 + 4-byte payload, used for CMD58 OCR).
		RESP_R7,	///< 5-byte response (R1 + 4-byte interface condition, used for CMD8).
	};

	/**
	 * @brief Standard SD command indices (0..63).
	 */
	enum cmd_t : uint8_t
	{
		CMD0_GO_IDLE_STATE = 0,
		CMD1_SEND_OP_COND,
		CMD2_ALL_SEND_CID,
		CMD3_SET_RELATIVE_ADDR,
		CMD4_SET_DSR,
		CMD5_SD_APP_OP_COND,
		CMD6_SWITCH,
		CMD7_SELECT_DESELECT_CARD,
		CMD8_SEND_IF_COND,
		CMD9_SEND_CSD,
		CMD10_SEND_CID,
		CMD12_STOP_TRANSMISSION = 12,
		CMD13_SEND_STATUS,
		CMD16_SET_BLOCKLEN = 16,
		CMD17_READ_SINGLE_BLOCK,
		CMD18_READ_MULTIPLE_BLOCK,
		CMD23_SET_BLOCK_COUNT = 23,
		CMD24_WRITE_BLOCK,
		CMD25_WRITE_MULTIPLE_BLOCK,
		CMD32_ERASE_WR_BLK_START = 32,
		CMD33_ERASE_WR_BLK_END,
		CMD38_ERASE = 38,
		CMD52_IO_RW_DIRECT = 52,
		CMD53_IO_RW_EXTENDED,
		CMD55_APP_CMD = 55,
		CMD58_READ_OCR = 58,
		CMD59_CRC_ON_OFF
	};

	/**
	 * @brief Application-specific SD command indices (preceded by CMD55).
	 */
	typedef enum
	{
		ACMD6_SET_BUS_WIDTH = 6,
		ACMD13_SD_STATUS = 13,
		ACMD23_SET_WR_BLK_ERASE_COUNT = 23,
		ACMD41_SD_APP_OP_COND = 41,
		ACMD51_SEND_SCR = 51
	}acmd_t;

	static const Spi::specification_t mInitSpec;	///< Low-speed SPI specification (200 kHz, Mode 0) used during card initialization.
	static const Spi::specification_t mNormalSpec;	///< Normal-speed SPI specification (10 MHz, Mode 0) used after initialization.
	uint8_t mResp[5];								///< Buffer holding the most recent R1/R3/R7 response bytes.
	Spi *mDev;										///< Pointer to the underlying SPI peripheral driver.
	pin_t mCs;										///< Chip Select (CS) GPIO pin descriptor.
	bool mConnectingFlag;							///< True when the card has completed initialization and switched to normal clock speed.
	bool mIdleFlag;									///< Reflects the In-Idle-State bit (bit 0) of the latest R1 response.
	supplyVoltage_t mSupplyVoltage;					///< Configured host supply voltage level.
	uint32_t mBlockCount;							///< Total number of 512-byte logical blocks on the connected card.

	/**
	 * @brief Transmits a standard 6-byte SD command frame and receives its response.
	 * @param[in] cmd Standard SD command index (`cmd_t`).
	 * @param[in] arg 32-bit big-endian command argument.
	 * @param[in] resp Expected response type (`RESP_R1`, `RESP_R5`, or `RESP_R7`).
	 * @return error_t `ERROR_NONE` on success, `CMD_TIMEOUT` on timeout, or decoded R1 error code.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Acquires and releases the SPI bus lock internally via `select()`/`deselect()`.
	 * @note Stores received response bytes in `mResp[]` and updates `mIdleFlag`.
	 * @pre `initialize()` must have been called.
	 * @post CS pin is deasserted (HIGH) and the SPI bus is unlocked.
	 * @deprecated none
	 */
	error_t transmit(cmd_t cmd, uint32_t arg, resp_t resp);

	/**
	 * @brief Transmits an application-specific SD command (CMD55 followed by ACMD).
	 * @param[in] acmd Application-specific command index (`acmd_t`).
	 * @param[in] arg 32-bit command argument for the ACMD.
	 * @param[in] resp Expected response type for the ACMD.
	 * @return error_t `ERROR_NONE` on success, otherwise the error from CMD55 or ACMD.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning none
	 * @note Sends `CMD55_APP_CMD` with argument 0 before sending the target ACMD.
	 * @pre `initialize()` must have been called.
	 * @post CS pin is deasserted (HIGH) and the SPI bus is unlocked.
	 * @deprecated none
	 */
	error_t transmit(acmd_t acmd, uint32_t arg, resp_t resp);

	/**
	 * @brief Computes the 7-bit CRC (polynomial x^7 + x^3 + 1) for an SD command frame.
	 * @param[in] data Pointer to the 5-byte command header and argument buffer.
	 * @param[in] len Number of bytes to include in the CRC calculation (typically 5).
	 * @return uint8_t Unshifted 7-bit CRC value (bits 6..0).
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Caller must shift left by 1 and set bit 0 (`(crc << 1) | 0x01`) for the frame stop bit.
	 * @note Required for CMD0 and CMD8 in SPI mode even when CRC checking is disabled.
	 * @pre `data` must point to at least `len` valid bytes.
	 * @post none
	 * @deprecated none
	 */
	uint8_t calculateCrc7(const uint8_t *data, uint8_t len);

	/**
	 * @brief Sends 160 dummy clock cycles (20 bytes of `0xFF`) with CS HIGH for card power-up.
	 * @param[in] none
	 * @return error_t Always returns `ERROR_NONE`.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Switches the SPI bus to `mInitSpec` (200 kHz) during the dummy clock sequence.
	 * @note Exceeds the SD specification minimum of 74 clock cycles required before CMD0.
	 * @pre `initialize()` must have been called.
	 * @post SPI bus is unlocked with CS remaining HIGH.
	 * @deprecated none
	 */
	error_t transmitDummyClock();

	/**
	 * @brief Sends a data-read command (such as CMD9 or CMD17) and receives the following data block.
	 * @param[in] cmd SD read command index (`CMD9_SEND_CSD`, `CMD17_READ_SINGLE_BLOCK`, etc.).
	 * @param[in] arg 32-bit command argument (block address for CMD17, 0 for CMD9).
	 * @param[out] des Pointer to the destination buffer for received payload bytes.
	 * @param[in] size Number of payload bytes to receive (16 for CSD, 512 for a data sector).
	 * @return error_t `ERROR_NONE` on success, `CMD_TIMEOUT` or `DATA_TIMEOUT` on timeout, or R1 error code.
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Keeps CS LOW between R1 and the `0xFE` data start token, then consumes 2 CRC16 bytes.
	 * @note Pre-fills `des` with `0xFF` so MOSI stays HIGH during `mDev->exchange(des, size)`.
	 * @pre `initialize()` must have been called and `des` must be at least `size` bytes long.
	 * @post CS pin is deasserted (HIGH) and the SPI bus is unlocked.
	 * @deprecated none
	 */
	error_t receive(cmd_t cmd, uint32_t arg, void* des, uint16_t size);

	/**
	 * @brief Locks the SPI bus, applies the active clock specification, and asserts CS LOW.
	 * @param[in] none
	 * @return none
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Must always be paired with `deselect()` to avoid SPI mutex deadlock.
	 * @note Selects `mNormalSpec` (10 MHz) when `mConnectingFlag` is true, otherwise `mInitSpec` (200 kHz).
	 * @pre `initialize()` must have been called.
	 * @post SPI mutex is locked and CS is driven LOW.
	 * @deprecated none
	 */
	void select();

	/**
	 * @brief Deasserts CS HIGH, clocks out 8 trailing dummy bits (`0xFF`), and unlocks the SPI bus.
	 * @param[in] none
	 * @return none
	 * @author Yoon-Ki Hong
	 * @date 2026-12-20
	 * @warning Must only be called after a matching `select()`.
	 * @note The trailing `0xFF` byte ensures the SD card releases MISO to high-impedance for shared SPI buses.
	 * @pre `select()` must have been called.
	 * @post CS is driven HIGH and the SPI mutex is unlocked.
	 * @deprecated none
	 */
	void deselect();

private :
	
};

#endif

