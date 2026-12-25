/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Sdmmc.h>
#include <string.h>

/**
 * @file drv_Sdmmc.cpp
 * @details Implementation of the generic `Sdmmc` SD/MMC protocol state machine,
 *          hot-plug card detection trigger, CSD v2.0 capacity parser, and single-block
 *          read/write transaction flow.
 */


#define SD_IDLE 0
#define SD_READY 1
#define SD_IDENT 2
#define SD_STBY 3
#define SD_TRANS 4
#define SD_DATA 5
#define SD_RCA 6
#define SD_PRG 7
#define SD_DIS 8

#define HCS		0x40000000
#define BUSY	0x80000000

/**
 * @details Debounced trigger callback invoked when the card-detect GPIO pin changes state.
 *          Waits 500 ms for mechanical contact settling, then calls `connect()` if a card is
 *          newly inserted or `disconnect()` if a previously connected card was removed.
 * @see Sdmmc::setDetectPin()
 */
static void trigger_detect(void *obj)
{
	Sdmmc *sdmmc = (Sdmmc*)obj;
	
	// Debounce detection changes before changing connection state.
	thread::delay(500);

	// Connect newly inserted cards or disconnect removed cards.
	if(sdmmc->isDetected() && !sdmmc->isConnected())
		sdmmc->connect();
	else if(!sdmmc->isDetected() && sdmmc->isConnected())
		sdmmc->disconnect();
}

/**
 * @details Initializes connection flags, default 3.3 V interface voltage, RCA, block address
 *          limit, detect pin descriptor, and allocates a 512-byte stack scheduler trigger for
 *          hot-plug card detection.
 * @see Sdmmc::setDetectPin()
 * @bug `mReadBlockLen`, `mHcsFlag`, and `mDetectPolarity` are not initialized by this constructor.
 */
Sdmmc::Sdmmc(const Drv::setup_t &drvConfig) : Drv(drvConfig)
{
	// Initialize connection state and default 3.3 V operating parameters.
	mConnectedFlag = false;
	mVcc = 3.3;
	mRca = 0x00000000;
	mLastResponseCmd = 0;
	mMaxBlockAddr = 0;
	mDetectPin = {0, 0};

	// Register the debounced card-detect trigger handler.
	mTriggerId = trigger::add(trigger_detect, this, 512);
}

/**
 * @details Returns the internal connection flag set upon successful `connect()` completion.
 * @see Sdmmc::connect(), Sdmmc::disconnect()
 */
bool Sdmmc::isConnected(void)
{
	// Return whether the SD card state machine has successfully connected.
	return mConnectedFlag;
}

/**
 * @details Samples the configured card-detect GPIO pin and compares its logic level with
 *          `mDetectPolarity`. Returns `false` when no detect pin port is configured.
 * @see Sdmmc::setDetectPin()
 */
bool Sdmmc::isDetected(void)
{
	// Detect the card by reading the configured GPIO detect pin.
	if(mDetectPin.port)
		return mDetectPin.port->getInputData(mDetectPin.pin) == mDetectPolarity;
	else
		return false;
}

/**
 * @details Stores the detect pin descriptor and active polarity, attaches a both-edge GPIO
 *          interrupt trigger on supported targets (`__M4xx_FAMILY`), and immediately schedules
 *          the connect trigger if a card is already seated in the slot.
 * @see Sdmmc::isDetected()
 */
void Sdmmc::setDetectPin(pin_t pin, bool detectPolarity)
{
	// Save the card-detect GPIO pin and active polarity.
	mDetectPin = pin;
	mDetectPolarity = detectPolarity;

#if 0
	exti.add(*pin.port, pin.pin, (Exti::mode_t)(Exti::FALLING | Exti::RISING), mTriggerId);
#elif defined(__M4xx_FAMILY)
	// Attach a dual-edge GPIO interrupt to wake the debounce trigger on insertion or removal.
	mDetectPin.port->setGpioInterrupt(mDetectPin.pin, Gpio::EDGE_BOTH, mTriggerId);
#endif
	
	// If a card is already present at initialization, trigger the connect handler.
	if(isDetected())
		trigger::run(mTriggerId);
}


#define POWER_2_7__2_8 (1 << 15)
#define POWER_2_8__2_9 (1 << 16)
#define POWER_2_9__3_0 (1 << 17)
#define POWER_3_0__3_1 (1 << 18)
#define POWER_3_1__3_2 (1 << 19)
#define POWER_3_2__3_3 (1 << 20)
#define POWER_3_3__3_4 (1 << 21)
#define POWER_3_4__3_5 (1 << 22)
#define POWER_3_5__3_6 (1 << 23)

/**
 * @details Maps a floating-point supply voltage `vcc` (2.7 V–3.6 V) to the corresponding
 *          single-bit SD OCR voltage window mask.
 * @see Sdmmc::connect()
 * @bug Every range test checks `low <= vcc && high <= vcc` instead of `low <= vcc && vcc <= high`.
 *      Consequently, any `vcc >= 2.8f` (including the default `3.3f`) always matches the first
 *      branch (`POWER_2_7__2_8`), and values in `[2.7f, 2.8f)` return `0`.
 */
inline uint32_t getOcr(float vcc)
{
	uint32_t ocr = 0;

	// Select the OCR voltage window bit matching the configured supply voltage.
	if ((float)2.7 <= vcc && (float)2.8 <= vcc)
		ocr = POWER_2_7__2_8;
	else if ((float)2.8 <= vcc && (float)2.9 <= vcc)
		ocr = POWER_2_8__2_9;
	else if ((float)2.9 <= vcc && (float)3.0 <= vcc)
		ocr = POWER_2_9__3_0;
	else if ((float)3.0 <= vcc && (float)3.1 <= vcc)
		ocr = POWER_3_0__3_1;
	else if ((float)3.1 <= vcc && (float)3.2 <= vcc)
		ocr = POWER_3_1__3_2;
	else if ((float)3.2 <= vcc && (float)3.3 <= vcc)
		ocr = POWER_3_2__3_3;
	else if ((float)3.3 <= vcc && (float)3.4 <= vcc)
		ocr = POWER_3_3__3_4;
	else if ((float)3.4 <= vcc && (float)3.5 <= vcc)
		ocr = POWER_3_4__3_5;
	else if ((float)3.5 <= vcc && (float)3.6 <= vcc)
		ocr = POWER_3_5__3_6;

	return ocr;
}

/**
 * @details Extracts the 22-bit `C_SIZE` field (`CSD[69:48]`) from a big-endian 16-byte
 *          CSD Structure Version 2.0 response buffer.
 * @see extractMaxBlockLength()
 */
inline int32_t extractCSizeVersion2(void *src)
{
	uint8_t *buf = (uint8_t *)src;
	// Combine bits [69:48] across bytes 7 (low 6 bits), 8, and 9.
	return (uint32_t)buf[9] | (uint32_t)buf[8] << 8 | (uint32_t)(buf[7] & 0x3F) << 16;
}

/**
 * @details Parses the CSD structure version (`buf[0] >> 6`) and computes the total number
 *          of 512-byte sectors (`(C_SIZE + 1) * 1024`) for CSD Version 2.0 (SDHC/SDXC) cards.
 * @see extractCSizeVersion2()
 * @todo Implement CSD Version 1.0 (SDSC) capacity calculation.
 */
inline int32_t extractMaxBlockLength(void *src)
{
	uint8_t *buf = (uint8_t *)src;

	// Dispatch capacity calculation based on CSD_STRUCTURE field (bits [127:126]).
	switch(*buf >> 6)
	{
	case 0 : // version 1.0
	
		return 0;
	case 1 : // version 2.0
		// Each C_SIZE unit represents 512 KiB = 1024 blocks of 512 bytes.
		return (extractCSizeVersion2(buf) + 1) * 1024;
	default :
		return 0;
	}
}

/**
 * @details Parses the CSD structure version (`buf[0] >> 6`) and returns the fixed 512-byte
 *          block length for CSD Version 2.0 cards (or 0 for unsupported CSD versions).
 * @todo Implement CSD Version 1.0 block length extraction.
 */
inline int32_t extractReadBlockLength(void *src)
{
	uint8_t *buf = (uint8_t *)src;

	// Dispatch block length lookup based on CSD_STRUCTURE field.
	switch(*buf >> 6)
	{
	case 0 : // version 1.0
		return 0;

	case 1 : // version 2.0
		return 512;

	default :
		return 0;
	}
}

/**
 * @details Runs the full SD v2.0+ initialization sequence:
 *          1. Powers on the slot in 1-bit mode at 300 kHz and sends 74+ power-on clocks.
 *          2. Issues CMD0 (GO_IDLE_STATE) and CMD8 (`0x000001AA`, R7) to verify SD v2.0 voltage support.
 *          3. Polls ACMD41 (with OCR voltage window and HCS bit) until the OCR busy bit clears,
 *             and records `mHcsFlag` from the returned CCS/HCS bit.
 *          4. Issues CMD2 (ALL_SEND_CID), CMD3 (assigns `mRca`), verifies `SD_STBY` via CMD13,
 *             reads CID (CMD10) and CSD (CMD9), and extracts total block count and block length.
 *          5. Selects the card via CMD7, configures the hardware block size, raises SD clock to
 *             25 MHz, and sets `mConnectedFlag = true`.
 *          On failure, disables SDIO clock and power and resets connection state.
 * @see Sdmmc::disconnect(), Sdmmc::sendAcmd(), getOcr()
 * @bug Several validation failure jumps to `error_handler` (CMD8 echo mismatch, unsupported OCR
 *      voltage window, and `sts.currentState != SD_STBY`) occur while `result` is still
 *      `error_t::ERROR_NONE`, causing `connect()` to return `ERROR_NONE` even though initialization
 *      failed. In addition, the ACMD41 busy-wait loop has no timeout and `sendPowerOn74Clock()`'s
 *      return value is ignored.
 */
error_t Sdmmc::connect(void)
{
	if(mConnectedFlag)
		return error_t::ALREADY_OPENED;

	uint32_t ocr;
	cardStatus_t sts;
	error_t result;
	uint8_t cbuf[16];

	// Power on the card and initialize the SD bus at a low frequency.
	enablePower(true);
	setBusWidth(BUS_WIDTH_1BIT);
	setClockFrequency(300000);
	setSdioClockEn(true);

	mRca = 0x00000000;

	thread::delay(100);

	// Supply >= 74 initialization clock cycles with CMD/DAT high.
	result = sendPowerOn74Clock();

	thread::delay(100);

	// CMD0 (SD card reset)
	result = sendCmd(CMD0_GO_IDLE_STATE, 0, RESPONSE_NO_R);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

	thread::delay(100);

	// CMD8 (Check SD version 2.0 support and voltage range)
	result = sendCmd(CMD8_SEND_IF_COND, 0x000001AA, RESPONSE_R7);
	if (result != error_t::ERROR_NONE)
		goto error_handler;
	if (getShortResponse() != 0x000001AA)
		goto error_handler;

	// Create the OCR value for the configured Vcc range.
	ocr = getOcr(mVcc);

	// ACMD41: query supported voltage and initialize the card.
	result = sendAcmd(ACMD41_SD_APP_OP_COND, ocr | HCS, RESPONSE_R3);
	if (result != error_t::ERROR_NONE)
	{
		// If this fails, the card is likely not an SD card.
		goto error_handler;
	}

	// Verify the card supports the current Vcc range.
	if ((getShortResponse() & ocr) == 0)
		goto error_handler;

	// Wait for the card to complete its power-up initialization.
	do
	{
		result = sendAcmd(ACMD41_SD_APP_OP_COND, ocr | HCS, RESPONSE_R3);
		if (result != error_t::ERROR_NONE)
			goto error_handler;
	} while ((getShortResponse() & BUSY) == 0);

	// Record whether the card supports high capacity addressing.
	if (getShortResponse() & HCS)
		mHcsFlag = true;
	else
		mHcsFlag = false;

	// CMD2: request the card identification register (CID).
	result = sendCmd(CMD2_ALL_SEND_CID, 0, RESPONSE_R2);
	if (result != error_t::ERROR_NONE)
		goto error_handler;

	// CMD3: request the relative card address (RCA) for future commands.
	result = sendCmd(CMD3_SET_RELATIVE_ADDR, 0, RESPONSE_R6);
	if (result != error_t::ERROR_NONE)
		goto error_handler;
	mRca = getShortResponse() & 0xffff0000;

	// Confirm the card transitioned into Stand-by state after RCA publication.
	sts = getCardStatus();
	if(sts.currentState != SD_STBY)
		goto error_handler;

	// Read the CID register for card identification.
	result = sendCmd(CMD10_SEND_CID, mRca, RESPONSE_R2);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

	getLongResponse(cbuf);

	// Read the CSD register to determine block size and capacity.
	result = sendCmd(CMD9_SEND_CSD, mRca, RESPONSE_R2);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

	getLongResponse(cbuf);

	// Parse capacity and block size from the returned 128-bit CSD payload.
	mMaxBlockAddr = extractMaxBlockLength(cbuf);
	mReadBlockLen = extractReadBlockLength(cbuf);

	// Select the card (CMD7) to enter the Transfer state.
	result = select(true);
	if(result != error_t::ERROR_NONE)
		goto error_handler;

	// Configure host controller data block size.
	setDataBlockSize(mReadBlockLen);

	// Switch to the normal operation frequency after initialization.
	setClockFrequency(25000000);

	mConnectedFlag = true;

	return error_t::ERROR_NONE;

error_handler :
	// Tear down clock, cached card state, and slot power on initialization failure.
	setSdioClockEn(false);
	mRca = 0;
	mMaxBlockAddr = 0;
	mConnectedFlag = false;
	enablePower(false);

	return result;
}

/**
 * @details Disables the SDIO clock, clears cached RCA and block count, marks the card
 *          disconnected, and powers off the slot. Returns `error_t::ALREADY_CLOSED` if
 *          already disconnected.
 * @see Sdmmc::connect()
 */
error_t Sdmmc::disconnect(void)
{
	if(!mConnectedFlag)
		return error_t::ALREADY_CLOSED;

	// Stop clock, clear card state, and power down the interface.
	setSdioClockEn(false);
	mRca = 0;
	mMaxBlockAddr = 0;
	mConnectedFlag = false;
	enablePower(false);

	return error_t::ERROR_NONE;
}

/**
 * @details Updates the configured supply voltage `mVcc` used by `getOcr()` during `connect()`.
 * @see Sdmmc::connect()
 */
void Sdmmc::setVcc(float vcc)
{
	mVcc = vcc;
}

/**
 * @details Sends CMD55 (`CMD55_APP_CMD`) with `mRca`, verifies the `appCmd` and `readyForData`
 *          bits in the R1 card status response, and then transmits the requested `acmd_t`.
 * @see Sdmmc::sendCmd()
 */
error_t Sdmmc::sendAcmd(acmd_t cmd, uint32_t arg, response_t responseType)
{
	error_t result;

	cardStatus_t status;

	// CMD55: prefix the next command to be interpreted as an ACMD.
	result = sendCmd(CMD55_APP_CMD, mRca, RESPONSE_R1);
	if (result != error_t::ERROR_NONE) 
		return result;

	// Confirm the card acknowledged APP_CMD and is ready for the next command.
	*(uint32_t*)(&status) = getShortResponse();
	if (status.appCmd == 0 || status.readyForData == 0)
		return error_t::NOT_READY;

	// Send the actual application-specific command.
	result = sendCmd((cmd_t)cmd, arg, responseType);

	return result;
}

/**
 * @details Returns the total number of logical blocks parsed from the CSD register (`mMaxBlockAddr`).
 * @see Sdmmc::connect(), Sdmmc::getBlockSize()
 */
uint32_t Sdmmc::getNumOfBlock(void)
{
	return mMaxBlockAddr;
}

/**
 * @details Sends CMD7 (`CMD7_SELECT_DESELECT_CARD`) with `mRca` when `en` is true, or with
 *          RCA `0` when `en` is false.
 * @see Sdmmc::connect()
 */
error_t Sdmmc::select(bool en)
{
	error_t result;
	// Select card with its assigned RCA, or deselect all cards with RCA 0.
	if(en)
		result = sendCmd(CMD7_SELECT_DESELECT_CARD, mRca, RESPONSE_R1b);
	else
		result = sendCmd(CMD7_SELECT_DESELECT_CARD, 0, RESPONSE_R1b);

	return result;
}

/**
 * @details Issues CMD13 (`CMD13_SEND_STATUS`) for `mRca` and unpacks the 32-bit R1 short
 *          response into `cardStatus_t`. Returns `0xFFFFFFFF` if CMD13 fails.
 * @see Sdmmc::connect()
 */
Sdmmc::cardStatus_t Sdmmc::getCardStatus(void)
{
	cardStatus_t sts;
	uint32_t *buf = (uint32_t*)&sts;

	// Query the card status register and return it as a structured value.
	if (sendCmd(CMD13_SEND_STATUS, mRca, RESPONSE_R1) == error_t::ERROR_NONE)
		*buf = getShortResponse();
	else
		*buf = 0xFFFFFFFF;

	return sts;
}

/**
 * @details Returns the cached sector length in bytes (`mReadBlockLen`) parsed from the CSD register.
 * @see Sdmmc::connect(), Sdmmc::getNumOfBlock()
 */
uint32_t Sdmmc::getBlockSize(void)
{
	return mReadBlockLen;
}

/**
 * @details Waits for post-write (>= 15 ms) and post-read (>= 500 us) settling intervals,
 *          arms hardware/DMA reception for 512 bytes, converts `block` to a byte address for
 *          non-HCS (SDSC) cards, issues CMD17 (`CMD17_READ_SINGLE_BLOCK`), and waits for DMA
 *          completion. Aborts read preparation via `stopReadyRead()` if CMD17 fails.
 * @see Sdmmc::write(), Sdmmc::readyRead(), Sdmmc::waitUntilReadComplete()
 * @bug Hardcodes the transfer length to `512` instead of `mReadBlockLen` and does not validate
 *      `block` against `mMaxBlockAddr`.
 */
error_t Sdmmc::read(uint32_t block, void *des)
{
	if(!mConnectedFlag)
		return error_t::NOT_CONNECTED;

	error_t result;

	// Avoid overlapping read and write timings by waiting for previous operations to settle.
	while(mLastWriteTime.getMsec() <= 15 || mLastReadTime.getUsec() <= 500)
		thread::yield();

	// Arm host receiver and scale block index to byte offset for standard-capacity cards.
	readyRead(des, 512);
	if(!mHcsFlag)
		block *= mReadBlockLen;
	result = sendCmd(CMD17_READ_SINGLE_BLOCK, block, RESPONSE_R1);
	if(result != error_t::ERROR_NONE)
	{
		stopReadyRead();
		goto error_handle;
	}
	// Block until the hardware transfer completes and timestamp the read.
	result = waitUntilReadComplete();
	mLastReadTime.reset();
	return result;

error_handle:
	return result;
}

/**
 * @details Waits for post-write (>= 15 ms) and post-read (>= 500 us) settling intervals,
 *          arms hardware/DMA transmission for 512 bytes, converts `block` to a byte address for
 *          non-HCS (SDSC) cards, issues CMD24 (`CMD24_WRITE_BLOCK`), waits for write completion,
 *          and resets `mLastWriteTime`.
 * @see Sdmmc::read(), Sdmmc::readyWrite(), Sdmmc::waitUntilWriteComplete()
 * @bug Hardcodes the transfer length to `512` instead of `mReadBlockLen`, does not validate
 *      `block` against `mMaxBlockAddr`, and does not disarm `readyWrite()` if CMD24 fails.
 */
error_t Sdmmc::write(uint32_t block, void *src)
{
	if(!mConnectedFlag)
		return error_t::NOT_CONNECTED;

	error_t result;
	// Wait until the previous write/read operation has matured enough to avoid timing conflicts.
	while(mLastWriteTime.getMsec() <= 15 || mLastReadTime.getUsec() <= 500)
		thread::yield();

	// Arm host transmitter and scale block index to byte offset for standard-capacity cards.
	readyWrite(src, 512);
	if(!mHcsFlag)
		block *= mReadBlockLen;
	result = sendCmd(CMD24_WRITE_BLOCK, block, RESPONSE_R1);
	if(result != error_t::ERROR_NONE)
		goto error_handle;

	// Block until the write transfer completes and timestamp the write.
	result = waitUntilWriteComplete();
	mLastWriteTime.reset();

	return result;

error_handle:
	mLastWriteTime.reset();
	return result;
}
