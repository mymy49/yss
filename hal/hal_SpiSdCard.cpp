/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file hal_SpiSdCard.cpp
 * @brief Implementation of the SPI-mode SDHC/SDXC card HAL driver (`SpiSdCard`).
 * @author Yoon-Ki Hong
 * @date 2026-12-20
 */

#include <hal/SpiSdCard.h>
#include <yss/debug.h>
#include <util/Timeout.h>
#include <string.h>

// SPI bus specification used during SD card initialization (200 kHz, Mode 0, 8-bit)
const Spi::specification_t SpiSdCard::mInitSpec =
{
	Spi::CLOCK_MODE_MODE0,	// uint8_t mode: SPI Mode 0 (CPOL = 0, CPHA = 0)
	200000,					// uint32_t maxFreq: 200 kHz (within 100~400 kHz init range)
	Spi::BIT_BIT8			// uint8_t bit: 8-bit word transfers
};

// SPI bus specification used after SD card initialization completes (10 MHz, Mode 0, 8-bit)
const Spi::specification_t SpiSdCard::mNormalSpec =
{
	Spi::CLOCK_MODE_MODE0,	// uint8_t mode: SPI Mode 0 (CPOL = 0, CPHA = 0)
	10000000,				// uint32_t maxFreq: 10 MHz data transfer clock
	Spi::BIT_BIT8			// uint8_t bit: 8-bit word transfers
};

// Empty Drv setup table (SpiSdCard delegates hardware clock/IRQ management to Spi)
const static Drv::setup_t gSpiSdCardSetup = 
{
	nullptr,
	nullptr,
	nullptr,
	nullptr
};

/**
 * @details Initializes the base `Drv` with an empty setup table and resets internal
 *          card state flags (`mIdleFlag`, `mConnectingFlag`) and block count (`mBlockCount`).
 * @see SpiSdCard::initialize, SpiSdCard::connect
 * @todo none
 * @bug none
 */
SpiSdCard::SpiSdCard() : Drv(gSpiSdCardSetup)
{
	mIdleFlag = true;
	mConnectingFlag = false;
	mBlockCount = 0;
}

/**
 * @details Stores the SPI bus pointer, Chip Select GPIO descriptor, and host supply voltage,
 *          then drives the CS line HIGH to keep the SD card deselected.
 * @see SpiSdCard::connect
 * @todo none
 * @bug none
 */
error_t SpiSdCard::initialize(config_t config)
{
	mDev = &config.spi;
	mCs = config.cs;
	mSupplyVoltage = config.voltage;

	// Deassert CS (HIGH) so the card does not respond before power-up clocks
	mCs.port->setOutput(mCs.pin, true);

	return error_t::ERROR_NONE;
}

/**
 * @details Returns the fixed 512-byte sector size required by SDHC/SDXC block addressing.
 * @see MassStorage::getBlockSize, SpiSdCard::getNumOfBlock
 * @todo none
 * @bug none
 */
uint32_t SpiSdCard::getBlockSize()
{
	return 512;
}

/**
 * @details Returns `mBlockCount`, which is computed from the CSD v2.0 `C_SIZE` field during `connect()`.
 * @see MassStorage::getNumOfBlock, SpiSdCard::connect
 * @todo none
 * @bug none
 */
uint32_t SpiSdCard::getNumOfBlock()
{
	return mBlockCount;
}

/**
 * @details Placeholder implementation for writing a single 512-byte block to the SD card.
 * @see MassStorage::write, SpiSdCard::read
 * @todo Implement CMD24 single-block write with data start token (`0xFE`), CRC16, data response token check, and busy wait.
 * @bug none
 */
error_t SpiSdCard::write(uint32_t block, void *src)
{
	return error_t::ERROR_NONE;
}

/**
 * @details Issues `CMD17_READ_SINGLE_BLOCK` with the logical block address and receives
 *          a 512-byte data payload into `des` via `receive()`.
 * @see MassStorage::read, SpiSdCard::receive
 * @todo none
 * @bug none
 */
error_t SpiSdCard::read(uint32_t block, void *des)
{
	return receive(CMD17_READ_SINGLE_BLOCK, block, des, 512);
}

/**
 * @details Returns `mConnectingFlag` indicating whether `connect()` has completed successfully.
 * @see MassStorage::isConnected, SpiSdCard::connect
 * @todo none
 * @bug none
 */
bool SpiSdCard::isConnected()
{
	return mConnectingFlag;
}

/**
 * @details Performs the full SPI-mode SDHC/SDXC initialization handshake:
 *          1. Waits 10 ms after power-up with CS HIGH and sends 160 dummy clock cycles (`transmitDummyClock()`).
 *          2. Sends CMD0 to enter SPI Idle state (`R1 == 0x01`).
 *          3. Sends CMD8 (`0x000001AA`) to verify SD v2.0+ compliance and 2.7~3.6 V voltage echo.
 *          4. Polls ACMD41 (`HCS = 1`) for up to 1000 ms until the Idle bit clears, then reads OCR via CMD58
 *             to verify card power-up status (bit 31) and high-capacity block addressing (CCS, bit 30).
 *          5. Verifies that the card OCR voltage window supports `mSupplyVoltage`.
 *          6. Reads the 16-byte CSD register via CMD9, checks for CSD v2.0 structure, calculates
 *             `mBlockCount = (C_SIZE + 1) * 1024`, and enables normal clock speed (`mConnectingFlag = true`).
 * @see SpiSdCard::transmitDummyClock, SpiSdCard::transmit, SpiSdCard::receive
 * @todo Support SDSC (CSD v1.0) cards if needed in the future.
 * @bug none
 */
error_t SpiSdCard::connect()
{
	error_t result;
	uint16_t voltage;
	Timeout timeout;
	uint8_t csd[16];
	uint32_t csize;

	// Reset connection state so select() uses low-speed mInitSpec during handshake
	mConnectingFlag = false;

	// Keep CS HIGH and wait 10 ms for card supply stabilization
	mCs.port->setOutput(mCs.pin, true);
	thread::delay(10);

	// Send 160 dummy clocks (>= 74 clocks required by SD spec) with CS HIGH
	transmitDummyClock();
	
	// Step 1: Send CMD0 (GO_IDLE_STATE) to switch the card into SPI mode
	result = transmit(CMD0_GO_IDLE_STATE, 0x0, RESP_R1);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

	// Verify the card entered Idle state (R1 == 0x01)
	if(mResp[0] != 0x01)
	{
		result = error_t::UNKNOWN;
		goto error_handler;
	}

	// Step 2: Send CMD8 (SEND_IF_COND) with VHS = 2.7~3.6 V (0x01) and check pattern 0xAA
	result = transmit(CMD8_SEND_IF_COND, 0x000001AA, RESP_R7);
	if(result != error_t::ERROR_NONE)
		goto error_handler;
	
	// Verify card remains idle and echoes back VHS (0x01) and check pattern (0xAA)
	if(!mIdleFlag || mResp[3] != 0x01 || mResp[4] != 0xAA)
	{
		result = error_t::SDCARD_NOT_ABLE;
		goto error_handler;
	}
	
	// Step 3: Poll ACMD41 (HCS = 1) and verify OCR via CMD58 (up to 3 outer attempts)
	for(uint32_t i = 0; i < 3; i++)
	{
		// Wait up to 1000 ms for internal card initialization to finish (Idle bit -> 0)
		timeout.reset(1000);
		do
		{
			if(timeout.isTimeout())
			{
				result = error_t::TIMEOUT;
				goto error_handler;
			}

			result = transmit(ACMD41_SD_APP_OP_COND, 0x40000000, RESP_R1);
			if(result != error_t::ERROR_NONE)
				goto error_handler;
		}while(mIdleFlag);

		// Read OCR register via CMD58 to check power-up busy bit (bit 31) and CCS bit (bit 30)
		result = transmit(CMD58_READ_OCR, 0x00000000, RESP_R5);
	 	if(result != error_t::ERROR_NONE)
			goto error_handler;

		// Check OCR bit 31 (Card Power Up Status): 0 means card is still busy
		if(~mResp[1] & 0x80)
			result = SDCARD_NOT_ABLE;

		// Check OCR bit 30 (CCS): 0 means SDSC (byte addressing), which is not supported
		if(~mResp[1] & 0x40)
		{
			result = SDSC_NOT_SUPPORTED;
			goto error_handler;
		}

		if(result == error_t::ERROR_NONE)
			break;
	}

	if(result != error_t::ERROR_NONE)
		goto error_handler;

	// Step 4: Extract OCR voltage window bits [23:15] and verify host supply voltage support
	voltage = mResp[3] >> 7;
	voltage |= (uint16_t)mResp[2] << 1;
	
	if(~voltage & (1 << mSupplyVoltage))
	{
		result = UNSUPPORTED_VOLATEGE;
		goto error_handler;
	}

	// Step 5: Read 16-byte CSD register via CMD9 to determine card capacity
	result = receive(CMD9_SEND_CSD, 0x00000000, csd, 16);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

	// Verify CSD_STRUCTURE (bits [127:126]) == 1 (CSD Version 2.0 for SDHC/SDXC)
	if((csd[0] >> 6) != 0x01)
	{
		result = error_t::UNSUPPORTED_MODE;
		goto error_handler;
	}

	// Extract 22-bit C_SIZE field (CSD[69:48]) and convert to 512-byte sector count
	csize = ((uint32_t)(csd[7] & 0x3F) << 16)
			   | ((uint32_t)csd[8] << 8)
			   | (uint32_t)csd[9];
	
	mBlockCount = (csize + 1) * 1024;

	// Mark card as connected so subsequent SPI transfers switch to mNormalSpec (10 MHz)
	mConnectingFlag = true;

error_handler:
	return result;
}

/**
 * @details Computes the 7-bit CRC using generator polynomial x^7 + x^3 + 1 (`0x09`).
 *          Internally aligns the remainder in the upper 7 bits of `crc` (polynomial shifted to `0x12`)
 *          and right-shifts by 1 before returning the 7-bit result.
 * @see SpiSdCard::transmit, SpiSdCard::receive
 * @todo none
 * @bug none
 */
uint8_t SpiSdCard::calculateCrc7(const uint8_t *data, uint8_t len)
{
	uint8_t crc = 0;
	for(uint8_t i = 0; i < len; i++)
	{
		// XOR next input byte into the running CRC register
		crc ^= data[i];
		for(uint8_t bit = 0; bit < 8; bit++)
		{
			// Shift left and XOR with shifted polynomial (0x09 << 1 = 0x12) when MSB is set
			if(crc & 0x80)
				crc = (crc << 1) ^ (0x09 << 1);   // 0x12
			else
				crc <<= 1;
		}
	}

	// Return 7-bit CRC aligned to bits [6:0]
	return crc >> 1;
}

/**
 * @details Acquires the SPI bus lock, keeps CS HIGH, applies `mInitSpec` (200 kHz),
 *          transmits 20 bytes of `0xFF` (160 clock cycles), and unlocks the SPI bus.
 * @see SpiSdCard::connect
 * @todo none
 * @bug none
 */
error_t SpiSdCard::transmitDummyClock()
{
	mDev->lock();
	mCs.port->setOutput(mCs.pin, true);
	mDev->setSpecification(mInitSpec);
	
	// Clock out 20 bytes of 0xFF (160 clocks, exceeding the 74-clock minimum)
	for(uint32_t i = 0; i < 20; i++)
		mDev->transmit(0xFF);

	mDev->unlock();

	return error_t::ERROR_NONE;
}

/**
 * @details Locks the SPI bus mutex, configures either `mNormalSpec` or `mInitSpec` depending on
 *          `mConnectingFlag`, and asserts the active-LOW Chip Select pin.
 * @see SpiSdCard::deselect
 * @todo none
 * @bug none
 */
void SpiSdCard::select()
{
	mDev->lock();
	if(mConnectingFlag)
		mDev->setSpecification(mNormalSpec);
	else
		mDev->setSpecification(mInitSpec);

	// Assert CS LOW to select the SD card
	mCs.port->setOutput(mCs.pin, false);
}

/**
 * @details Drives the Chip Select pin HIGH, clocks out one dummy byte (`0xFF`) so the SD card
 *          releases MISO to high-impedance, and releases the SPI bus mutex.
 * @see SpiSdCard::select
 * @todo none
 * @bug none
 */
void SpiSdCard::deselect()
{
	// Deassert CS HIGH and provide 8 trailing dummy clocks for MISO release
	mCs.port->setOutput(mCs.pin, true);
	mDev->transmit(0xFF);
	mDev->unlock();
}

/**
 * @details Builds a 6-byte SD command packet (start bit + index, big-endian 32-bit arg,
 *          CRC7 + stop bit), sends it over SPI, polls up to 200 ms for the R1 response byte,
 *          reads any additional response bytes for R3/R7, updates `mIdleFlag`, and decodes R1 error flags.
 * @see SpiSdCard::calculateCrc7, SpiSdCard::select, SpiSdCard::deselect
 * @todo none
 * @bug none
 */
error_t SpiSdCard::transmit(cmd_t cmd, uint32_t arg, resp_t resp)
{
	uint8_t buf[6];
	error_t result;
	uint8_t respCount;
	Timeout timeout;

	// Determine total number of response bytes based on response format
	switch(resp)
	{
	case RESP_R1 :
		respCount = 1;
		break;
	
	case RESP_R5 :
	case RESP_R7 :
		respCount = 5;		
		break;
	}

	select();

	// Assemble 6-byte SD command frame: [01|cmd] [arg31..0] [crc7|1]
	buf[0] = 0x40 | (cmd & 0x3F);
	buf[1] = arg >> 24;
	buf[2] = arg >> 16;
	buf[3] = arg >> 8;
	buf[4] = arg;
	buf[5] = (calculateCrc7(buf, 5) << 1) | 0x01;

	result = mDev->transmit((void*)buf, sizeof(buf), 1000);
	
	// Poll MISO for the first non-0xFF response byte (R1) within 200 ms
	timeout.reset(200);
	while(true)
	{
		*buf = mDev->exchange(0xFF);

		if(*buf != 0xFF)
		{
			// Store R1 and read any trailing bytes for multi-byte responses (R3/R7)
			mResp[0] = *buf;
			for(uint8_t j = 1; j < respCount; j++)
			{
				mResp[j] = mDev->exchange(0xFF);
			}
			
			// Update cached Idle-State flag (R1 bit 0)
			mIdleFlag = (mResp[0] & 0x01) == 0x01;
	
			// Decode R1 error bits [6:1]
			if(mResp[0] & 0x7E)
			{
				if(mResp[0] & 0x40)
					result = error_t::PARAMETER_ERROR;
				else if(mResp[0] & 0x20)
					result = error_t::ADDRESS_ERROR;
				else if(mResp[0] & 0x10)
					result = error_t::ERASE_SEQUENCE_ERROR;
				else if(mResp[0] & 0x08)
					result = error_t::COMM_CRC_ERROR;
				else if(mResp[0] & 0x04)
					result = error_t::ILLEGAL_COMMAND;
				else if(mResp[0] & 0x02)
					result = error_t::ERASE_RESET;
			}
			else
				result = error_t::ERROR_NONE;

			goto error_handler;
		}
		else if(timeout.isTimeout())
		{
			result = error_t::CMD_TIMEOUT;
			goto error_handler;
		}
	}

error_handler :
	deselect();

	return result;
}

/**
 * @details Sends a 6-byte read command frame, waits up to 200 ms for a valid R1 response,
 *          pre-fills `des` with `0xFF` to keep MOSI HIGH during full-duplex reception, waits up to
 *          200 ms for the `0xFE` Data Start Token, receives `size` payload bytes via `mDev->exchange()`,
 *          consumes the trailing 2-byte CRC16, and deselects the card.
 * @see SpiSdCard::read, SpiSdCard::connect, SpiSdCard::calculateCrc7
 * @todo none
 * @bug none
 */
error_t SpiSdCard::receive(cmd_t cmd, uint32_t arg, void* des, uint16_t size)
{
	uint8_t buf[6];
	error_t result;
	Timeout timeout;

	select();

	// Assemble 6-byte SD command frame: [01|cmd] [arg31..0] [crc7|1]
	buf[0] = 0x40 | (cmd & 0x3F);
	buf[1] = arg >> 24;
	buf[2] = arg >> 16;
	buf[3] = arg >> 8;
	buf[4] = arg;
	buf[5] = (calculateCrc7(buf, 5) << 1) | 0x01;

	result = mDev->transmit((void*)buf, sizeof(buf), 1000);
	
	// Step 1: Poll MISO for R1 response within 200 ms
	timeout.reset(200);
	while(true)
	{
		*buf = mDev->exchange(0xFF);

		if(*buf != 0xFF)
		{
			mResp[0] = *buf;
			mIdleFlag = (mResp[0] & 0x01) == 0x01;
	
			// Abort immediately if any R1 error bit [6:1] is set
			if(mResp[0] & 0x7E)
			{
				if(mResp[0] & 0x40)
					result = error_t::PARAMETER_ERROR;
				else if(mResp[0] & 0x20)
					result = error_t::ADDRESS_ERROR;
				else if(mResp[0] & 0x10)
					result = error_t::ERASE_SEQUENCE_ERROR;
				else if(mResp[0] & 0x08)
					result = error_t::COMM_CRC_ERROR;
				else if(mResp[0] & 0x04)
					result = error_t::ILLEGAL_COMMAND;
				else if(mResp[0] & 0x02)
					result = error_t::ERASE_RESET;
				
				goto error_handler;
			}

			break;
		}
		else if(timeout.isTimeout())
		{
			result = error_t::CMD_TIMEOUT;
			goto error_handler;
		}
	}

	// Fill destination buffer with 0xFF so MOSI stays HIGH while clocking in payload data
	memset(des, 0xFF, size);
	
	// Step 2: Poll MISO for Data Start Token (0xFE) within 200 ms
	timeout.reset(200);
	while(true)
	{
		*buf = mDev->exchange(0xFF);

		if(*buf == 0xFE)
		{
			// Receive payload bytes in full-duplex mode
			result = mDev->exchange(des, size);
			goto error_handler;
		}
		else if(timeout.isTimeout())
		{
			result = error_t::DATA_TIMEOUT;
			goto error_handler;
		}
	}

error_handler :
	// Clock out 2 dummy bytes (0xFF) to consume the trailing 16-bit data CRC
	buf[0] = buf[1] = 0xFF;
	mDev->transmit(buf, 2);
	deselect();

	return result;
}

/**
 * @details Sends `CMD55_APP_CMD` (with argument 0) to notify the card that the next command
 *          is application-specific, then transmits the requested `acmd` with `arg` and `resp`.
 * @see SpiSdCard::transmit(cmd_t, uint32_t, resp_t)
 * @todo none
 * @bug none
 */
error_t SpiSdCard::transmit(acmd_t acmd, uint32_t arg, resp_t resp)
{
	error_t result;

	// Prefix every ACMD with CMD55 (APP_CMD)
	result = transmit(CMD55_APP_CMD, 0x00000000, RESP_R1);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

	// Send the actual application-specific command
	result = transmit((cmd_t)acmd, arg, resp);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

error_handler :
	return result;
}

