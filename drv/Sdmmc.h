/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#ifndef YSS_DRV_SDMMC__H_
#define YSS_DRV_SDMMC__H_

#include "Drv.h"
#include <yss/error.h>
#include <util/ElapsedTime.h>
#include <drv/Gpio.h>
#include <hal/MassStorage.h>

/**
 * @file Sdmmc.h
 * @brief SD/MMC host controller base driver class header file.
 * @author Yoon-Ki Hong
 */

/**
 * @class Sdmmc
 * @brief Abstract base driver class for SD/MMC host controller peripherals.
 *
 * Inherits from both `Drv` (clock/interrupt/mutex management) and `MassStorage` (block
 * device abstraction), implementing the generic SD protocol state machine (power-on 74 clocks,
 * CMD0 reset, CMD8 interface condition, ACMD41 OCR polling, CMD2/CMD3/CMD9/CMD10/CMD7 card
 * identification and selection, and CMD17/CMD24 512-byte single-block read/write) on top of
 * target-specific virtual primitives.
 *
 * Once connected, an `Sdmmc` instance can be mounted directly by a `FileSystem` (such as
 * `Fat32`) or accessed via `read()` and `write()`.
 *
 * ### Initialization & Block I/O Example
 * @code
 * gpioC.setAsAltFunc(8,  Gpio::PC8_SDMMC1_D0);
 * gpioC.setAsAltFunc(9,  Gpio::PC9_SDMMC1_D1);
 * gpioC.setAsAltFunc(10, Gpio::PC10_SDMMC1_D2);
 * gpioC.setAsAltFunc(11, Gpio::PC11_SDMMC1_D3);
 * gpioC.setAsAltFunc(12, Gpio::PC12_SDMMC1_CK);
 * gpioD.setAsAltFunc(2,  Gpio::PD2_SDMMC1_CMD);
 *
 * sdmmc.setDetectPin(pin::gpio::GPIOC_13, true);
 * sdmmc.enableClock();
 * sdmmc.initialize();
 *
 * if (sdmmc.connect() == error_t::ERROR_NONE)
 * {
 *     uint8_t buffer[512];
 *     if (sdmmc.read(100, buffer) == error_t::ERROR_NONE)
 *     {
 *         sdmmc.write(100, buffer);
 *     }
 * }
 * @endcode
 *
 * @author Yoon-Ki Hong
 */
class Sdmmc : public Drv, public MassStorage
{
public :
	/**
	 * @enum blockSize_t
	 * @brief Power-of-two SD/MMC hardware data block size encodings (`2^n` bytes).
	 */
	typedef enum
	{
		BLOCK_1_BYTE = 0,      ///< 1-byte block
		BLOCK_2_BYTES = 1,     ///< 2-byte block
		BLOCK_4_BYTES = 2,     ///< 4-byte block
		BLOCK_8_BYTES = 3,     ///< 8-byte block
		BLOCK_16_BYTES = 4,    ///< 16-byte block
		BLOCK_32_BYTES = 5,    ///< 32-byte block
		BLOCK_64_BYTES = 6,    ///< 64-byte block
		BLOCK_128_BYTES = 7,   ///< 128-byte block
		BLOCK_256_BYTES = 8,   ///< 256-byte block
		BLOCK_512_BYTES = 9,   ///< 512-byte block (standard SD sector size)
		BLOCK_1024_BYTES = 10, ///< 1024-byte block
		BLOCK_2048_BYTES = 11, ///< 2048-byte block
		BLOCK_4096_BYTES = 12, ///< 4096-byte block
		BLOCK_8192_BYTES = 13, ///< 8192-byte block
		BLOCK_16384_BYTES = 14,///< 16384-byte block
	}blockSize_t;

	/**
	 * @enum busWidth_t
	 * @brief SD/MMC data bus width configurations.
	 */
	typedef enum
	{
		BUS_WIDTH_1BIT = 0, ///< 1-bit data bus (D0 only; required during card initialization)
		BUS_WIDTH_4BIT = 1, ///< 4-bit data bus (D0–D3)
		BUS_WIDTH_8BIT = 2, ///< 8-bit data bus (D0–D7; MMC/eMMC)
	}busWidth_t;

	/**
	 * @enum response_t
	 * @brief SD/MMC command response formats expected from the card.
	 */
	typedef enum
	{
		RESPONSE_NO_R = 0, ///< No response expected from the card.
		RESPONSE_R1,       ///< R1: 48-bit normal response containing the 32-bit card status register.
		RESPONSE_R1b,      ///< R1b: 48-bit response with optional busy signaling on DAT0.
		RESPONSE_R2,       ///< R2: 136-bit long response containing the CID or CSD register.
		RESPONSE_R3,       ///< R3: 48-bit response containing the 32-bit OCR register (ACMD41).
		RESPONSE_R6,       ///< R6: 48-bit published RCA (Relative Card Address) response (CMD3).
		RESPONSE_R7,       ///< R7: 48-bit interface condition response (CMD8 voltage check).
	}response_t;

	/**
	 * @enum cmd_t
	 * @brief Standard SD/MMC command index values (`CMD0`–`CMD59`).
	 */
	typedef enum
	{
		CMD0_GO_IDLE_STATE = 0,        ///< CMD0: Reset all cards to idle state
		CMD1_SEND_OP_COND,             ///< CMD1: Send host capacity/operating condition (MMC)
		CMD2_ALL_SEND_CID,             ///< CMD2: Ask card to send 128-bit CID
		CMD3_SET_RELATIVE_ADDR,        ///< CMD3: Publish/assign Relative Card Address (RCA)
		CMD4_SET_DSR,                  ///< CMD4: Program Driver Stage Register (DSR)
		CMD5_SD_APP_OP_COND,           ///< CMD5: SDIO operating condition inquiry
		CMD6_SWITCH,                   ///< CMD6: Switch function / bus speed mode
		CMD7_SELECT_DESELECT_CARD,     ///< CMD7: Toggle card between stand-by and transfer states
		CMD8_SEND_IF_COND,             ///< CMD8: Send SD interface condition (voltage + check pattern)
		CMD9_SEND_CSD,                 ///< CMD9: Read Card-Specific Data (CSD) register
		CMD10_SEND_CID,                ///< CMD10: Read Card Identification (CID) register
		CMD12_STOP_TRANSMISSION = 12,  ///< CMD12: Force card to stop multi-block transmission
		CMD13_SEND_STATUS,             ///< CMD13: Read 32-bit card status register
		CMD16_SET_BLOCKLEN = 16,       ///< CMD16: Set block length for SDSC cards
		CMD17_READ_SINGLE_BLOCK,       ///< CMD17: Read a single data block
		CMD18_READ_MULTIPLE_BLOCK,     ///< CMD18: Continuously read data blocks until CMD12
		CMD23_SET_BLOCK_COUNT = 23,    ///< CMD23: Specify block count for multi-block transfer
		CMD24_WRITE_BLOCK,             ///< CMD24: Write a single data block
		CMD25_WRITE_MULTIPLE_BLOCK,    ///< CMD25: Continuously write data blocks until CMD12
		CMD32_ERASE_WR_BLK_START = 32, ///< CMD32: Set first write block address for erase
		CMD33_ERASE_WR_BLK_END,        ///< CMD33: Set last write block address for erase
		CMD38_ERASE = 38,              ///< CMD38: Erase all previously selected write blocks
		CMD52_IO_RW_DIRECT = 52,       ///< CMD52: SDIO direct register read/write
		CMD53_IO_RW_EXTENDED,          ///< CMD53: SDIO extended block/byte read/write
		CMD55_APP_CMD = 55,            ///< CMD55: Indicate that the next command is an ACMD
		CMD58_READ_OCR = 58,           ///< CMD58: Read OCR register
		CMD59_CRC_ON_OFF               ///< CMD59: Turn CRC option on or off
	}cmd_t;

	/**
	 * @enum acmd_t
	 * @brief Application-specific SD command index values preceded by `CMD55`.
	 */
	typedef enum
	{
		ACMD6_SET_BUS_WIDTH = 6,               ///< ACMD6: Configure 1-bit or 4-bit data bus width
		ACMD13_SD_STATUS = 13,                 ///< ACMD13: Read 512-bit SD status
		ACMD23_SET_WR_BLK_ERASE_COUNT = 23,    ///< ACMD23: Pre-erase block count before multi-block write
		ACMD41_SD_APP_OP_COND = 41,            ///< ACMD41: Send host capacity support & read OCR
		ACMD51_SEND_SCR = 51                   ///< ACMD51: Read 64-bit SD Configuration Register (SCR)
	}acmd_t;

	/**
	 * @brief Constructs an Sdmmc base driver instance and registers its card-detect trigger.
	 * @param[in] drvConfig Reference to the base `Drv` hardware setup configuration.
	 */
	Sdmmc(const Drv::setup_t &drvConfig);

	/**
	 * @brief Checks whether a card is physically detected via the configured card-detect pin.
	 * @return True if the detect pin matches `mDetectPolarity`, false if absent or no detect pin is configured.
	 */
	bool isDetected(void);

	/**
	 * @brief Configures the card-detect GPIO pin, its active polarity, and hot-plug interrupt trigger.
	 * @param[in] pin GPIO port and pin index wired to the card-detect switch.
	 * @param[in] detectPolarity Active logic level indicating card presence (false = active Low, true = active High).
	 */
	void setDetectPin(pin_t pin, bool detectPolarity = false);

	/**
	 * @brief Checks whether an SD card has completed initialization and is currently connected.
	 * @return True if connected and ready for block I/O, false otherwise.
	 */
	bool isConnected(void);

	/**
	 * @brief Executes the full SD card power-on, identification, and selection sequence.
	 * @return `error_t::ERROR_NONE` on success, `error_t::ALREADY_OPENED` if already connected, or an error code.
	 */
	error_t connect(void);

	/**
	 * @brief Disconnects the card, stops the SDIO clock, and disables slot power.
	 * @return `error_t::ERROR_NONE` on success, or `error_t::ALREADY_CLOSED` if not connected.
	 */
	error_t disconnect(void);

	/**
	 * @brief Sets the SD slot supply voltage used to construct the ACMD41 OCR voltage mask.
	 * @param[in] vcc Interface supply voltage in volts (default: 3.3 V).
	 */
	void setVcc(float vcc);

	/**
	 * @brief Gets the logical block (sector) size of the connected card.
	 * @return Block size in bytes (512 bytes for SDHC/SDXC cards).
	 */
	virtual uint32_t getBlockSize(void);

	/**
	 * @brief Gets the total number of logical blocks (sectors) on the connected card.
	 * @return Total number of blocks (`capacity = getNumOfBlock() * getBlockSize()`).
	 */
	virtual uint32_t getNumOfBlock(void);

	/**
	 * @brief Writes a single 512-byte block to the specified logical block address via CMD24.
	 * @param[in] block Target block (sector) index.
	 * @param[in] src Pointer to the 512-byte source buffer.
	 * @return `error_t::ERROR_NONE` on success, `error_t::NOT_CONNECTED` if disconnected, or a transfer error.
	 */
	virtual error_t write(uint32_t block, void *src); 

	/**
	 * @brief Reads a single 512-byte block from the specified logical block address via CMD17.
	 * @param[in] block Target block (sector) index.
	 * @param[out] des Pointer to the 512-byte destination buffer.
	 * @return `error_t::ERROR_NONE` on success, `error_t::NOT_CONNECTED` if disconnected, or a transfer error.
	 */
	virtual error_t read(uint32_t block, void *des);

protected:
	uint32_t mRca, mMaxBlockAddr, mReadBlockLen; ///< Card RCA, total block count, and sector byte length.
	uint8_t mLastResponseCmd;                    ///< Command index captured from the most recent card response.

	/**
	 * @brief Generates at least 74 initial SD clock cycles after card power-up.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	virtual error_t sendPowerOn74Clock(void) = 0;
	
	/**
	 * @brief Transmits an SD command with argument and waits for the expected response format.
	 * @param[in] cmd SD command index.
	 * @param[in] arg 32-bit command argument.
	 * @param[in] responseType Expected response format (`response_t`).
	 * @return `error_t::ERROR_NONE` on success, or a command/CRC/timeout error.
	 */
	virtual error_t sendCmd(cmd_t cmd, uint32_t arg, response_t responseType) = 0;

	/**
	 * @brief Reads the 32-bit payload of the last short (48-bit) SD response.
	 * @return 32-bit response register value.
	 */
	virtual uint32_t getShortResponse(void) = 0;

	/**
	 * @brief Reads the 128-bit payload of the last long (136-bit R2) SD response.
	 * @param[out] des Pointer to a 16-byte buffer receiving the CID/CSD payload.
	 */
	virtual void getLongResponse(void *des) = 0;

	/**
	 * @brief Configures the SD bus clock frequency.
	 * @param[in] frequency Desired SD clock frequency in Hz.
	 */
	virtual void setClockFrequency(int32_t  frequency) = 0;

	/**
	 * @brief Enables or disables the SDIO bus clock output.
	 * @param[in] en True to enable clock output, false to gate it off.
	 */
	virtual void setSdioClockEn(bool en) = 0;

	/**
	 * @brief Enables or disables SD slot power / controller power state.
	 * @param[in] en True to power on, false to power off (default: true).
	 */
	virtual void enablePower(bool en = true) = 0;

	/**
	 * @brief Arms hardware/DMA reception for an upcoming block read transfer.
	 * @param[out] des Pointer to the destination buffer.
	 * @param[in] length Number of bytes to receive.
	 */
	virtual void readyRead(void *des, uint16_t length) = 0;

	/**
	 * @brief Aborts/cleans up an armed read transfer when CMD17 fails.
	 */
	virtual void stopReadyRead(void) = 0;

	/**
	 * @brief Arms hardware/DMA transmission for an upcoming block write transfer.
	 * @param[in] src Pointer to the source data buffer.
	 * @param[in] length Number of bytes to transmit.
	 */
	virtual void readyWrite(void *src, uint16_t length) = 0;

	/**
	 * @brief Configures the hardware data block length register.
	 * @param[in] blockSize Block size in bytes (typically 512).
	 */
	virtual void setDataBlockSize(uint16_t blockSize) = 0;

	/**
	 * @brief Waits until the armed block read transfer completes or errors.
	 * @return `error_t::ERROR_NONE` on success, or a transfer/CRC/timeout error.
	 */
	virtual error_t waitUntilReadComplete(void) = 0;

	/**
	 * @brief Waits until the armed block write transfer completes or errors.
	 * @return `error_t::ERROR_NONE` on success, or a transfer/CRC/timeout error.
	 */
	virtual error_t waitUntilWriteComplete(void) = 0;

	/**
	 * @brief Configures the host controller data bus width (1-bit, 4-bit, or 8-bit).
	 * @param[in] width Target bus width (`busWidth_t`).
	 * @return True if supported and applied, false otherwise.
	 */
	virtual bool setBusWidth(busWidth_t width) = 0;

private :
	/**
	 * @struct cardStatus_t
	 * @brief Bitfield layout of the 32-bit SD R1 Card Status register.
	 */
	typedef struct
	{
		uint32_t reserved1 : 3;			///< Bits 0..2: Reserved
		uint32_t akeSeqError : 1;		///< Bit 3: Authentication sequence error
		uint32_t reserved2 : 1;			///< Bit 4: Reserved
		uint32_t appCmd : 1;			///< Bit 5: Card expects an ACMD next
		uint32_t fxEvent : 1;			///< Bit 6: Extension function event
		uint32_t reserved3 : 1;			///< Bit 7: Reserved
		uint32_t readyForData : 1;		///< Bit 8: Buffer empty signaling on bus
		uint32_t currentState : 4;		///< Bits 9..12: Current card state machine state
		uint32_t eraseReset : 1;		///< Bit 13: Erase sequence cleared before execution
		uint32_t cardEccDisabled : 1;	///< Bit 14: Command executed without internal ECC
		uint32_t wpEraseSkip : 1;		///< Bit 15: Partial address space erased due to write-protect
		uint32_t csdOverwrite : 1;		///< Bit 16: CSD overwrite error
		uint32_t reserved4 : 2;			///< Bits 17..18: Reserved
		uint32_t error_t : 1;			///< Bit 19: General or unknown error
		uint32_t ccError : 1;			///< Bit 20: Internal card controller error
		uint32_t cardEccFaield : 1;		///< Bit 21: Card internal ECC failed
		uint32_t illegalCommand: 1;		///< Bit 22: Command not legal for current card state
		uint32_t comCrcError : 1;		///< Bit 23: CRC check of previous command failed
		uint32_t lockUnlockFailed : 1;	///< Bit 24: Sequence or password error in lock/unlock command
		uint32_t cardIsLocked : 1;		///< Bit 25: Card is locked by the host
		uint32_t wpViolation : 1;		///< Bit 26: Attempted write to a write-protected block
		uint32_t eraseParm : 1;			///< Bit 27: Invalid selection of write-blocks for erase
		uint32_t eraseSeqError : 1;		///< Bit 28: Error in sequence of erase commands
		uint32_t blockLenError : 1;		///< Bit 29: Transferred block length not allowed
		uint32_t addressError : 1;		///< Bit 30: Misaligned address
		uint32_t outOfRange : 1;		///< Bit 31: Command argument out of allowed range
	}cardStatus_t;

	/**
	 * @struct ocrRegister_t
	 * @brief Bitfield layout of the SD Operating Conditions Register (OCR).
	 */
	typedef struct
	{
		uint32_t reserved1 : 15;				///< Bits 0..14: Reserved
		uint32_t voltage_2_7v_2_8v : 1;			///< Bit 15: 2.7–2.8 V support
		uint32_t voltage_2_8v_2_9v : 1;			///< Bit 16: 2.8–2.9 V support
		uint32_t voltage_2_9v_3_0v : 1;			///< Bit 17: 2.9–3.0 V support
		uint32_t voltage_3_0v_3_1v : 1;			///< Bit 18: 3.0–3.1 V support
		uint32_t voltage_3_1v_3_2v : 1;			///< Bit 19: 3.1–3.2 V support
		uint32_t voltage_3_2v_3_3v : 1;			///< Bit 20: 3.2–3.3 V support
		uint32_t voltage_3_3v_3_4v : 4;			///< Bit 21: 3.3–3.4 V support (declared 4 bits wide)
		uint32_t voltage_3_4v_3_5v : 1;			///< Bit 22: 3.4–3.5 V support
		uint32_t voltage_3_5v_3_6v : 1;			///< Bit 23: 3.5–3.6 V support
		uint32_t swichingTo_1_8vAccepted : 1;	///< Bit 24: S18A — 1.8 V switching accepted
		uint32_t reserved2 : 2;					///< Bits 25..26: Reserved
		uint32_t over2TbSupportStatus : 1;		///< Bit 27: Over 2 TB support status (CO2T)
		uint32_t reserved3 : 1;					///< Bit 28: Reserved
		uint32_t uhs2CardStatus : 1;			///< Bit 29: UHS-II card status
		uint32_t cardPapacityStatus : 1;		///< Bit 30: Card Capacity Status (CCS: 0=SDSC, 1=SDHC/SDXC)
		uint32_t cardPowerUpStatus : 1;			///< Bit 31: Card power-up status (busy=0, ready=1)
	}ocrRegister_t;

	ElapsedTime mLastWriteTime, mLastReadTime;   ///< Timers enforcing inter-operation settling delays.
	bool mConnectedFlag, mHcsFlag, mDetectPolarity; ///< Connection state, high-capacity flag, and CD pin polarity.
	float mVcc;                                  ///< Configured SD supply voltage in volts.
	triggerId_t mTriggerId;                      ///< Scheduler trigger ID for debounced hot-plug detection.
	pin_t mDetectPin;                            ///< GPIO pin configured for card presence detection.

	/**
	 * @brief Sends CMD55 followed by the specified application-specific command (ACMD).
	 * @param[in] cmd Application command index (`acmd_t`).
	 * @param[in] arg 32-bit command argument.
	 * @param[in] responseType Expected response format (`response_t`).
	 * @return `error_t::ERROR_NONE` on success, `error_t::NOT_READY` if APP_CMD rejected, or a command error.
	 */
	error_t sendAcmd(acmd_t cmd, uint32_t arg, response_t responseType);

	/**
	 * @brief Queries the 32-bit card status register via CMD13.
	 * @return Decoded `cardStatus_t` (all bits set to 1 on communication error).
	 */
	cardStatus_t getCardStatus(void);

	/**
	 * @brief Selects (`en = true`) or deselects (`en = false`) the card via CMD7.
	 * @param[in] en True to select the card using `mRca`, false to deselect with RCA 0.
	 * @return `error_t::ERROR_NONE` on success, or an error code on failure.
	 */
	error_t select(bool en);
};

#endif

