/*
 * Copyright (c) 2025 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/Uart.h>
#include <util/Timeout.h>
#include <yss/scheduler.h>

/**
 * @file drv_Uart.cpp
 * @details Implementation of generic `Uart` base driver methods: RX ring buffer management
 *          (both interrupt-driven and circular RX-DMA paths), blocking receive wait, and
 *          ISR handler registration.
 */

/**
 * @details Forwards `drvSetup` to `Drv` and clears `mRcvBuf` and all `mIsrHandler` callback
 *          pointers to `nullptr`.
 * @see Uart::setIsrHandler()
 * @bug `mRcvBufSize`, `mTail`, `mHead`, and `mMode` are not initialized by this constructor.
 */
Uart::Uart(const Drv::setup_t drvSetup) : Drv(drvSetup)
{
	// Initialize default buffer and handler state.
	mRcvBuf = nullptr;
	mIsrHandler.dataRx = nullptr;
	mIsrHandler.frameError = nullptr;
	mIsrHandler.parityError = nullptr;
}

/**
 * @details In interrupt mode, writes `data` into `mRcvBuf[mHead++]` and wraps `mHead` back to
 *          0 when it reaches `mRcvBufSize`. In `YSS__UART_RX_DMA` mode this function is a no-op
 *          because DMA populates the ring buffer directly.
 * @see Uart::getRxByte(), Uart::getRxCount()
 * @bug Does not guard against `mRcvBuf == nullptr` or `mRcvBufSize <= 0`, and silently
 *      overwrites unread data if the producer (`mHead`) overtakes the consumer (`mTail`).
 */
void Uart::push(int8_t data)
{
#if defined(YSS__UART_RX_DMA)
	// DMA mode: hardware automatically writes to the ring buffer. Nothing to push.
#else
	// Interrupt mode: manually push byte to the ring buffer and advance head pointer.
	mRcvBuf[mHead++] = data;
	if (mHead >= mRcvBufSize)
		mHead = 0;
#endif
}

/**
 * @details Disables global IRQs briefly to reset the RX ring buffer consumer/producer indices
 *          atomically (aligning `mTail` to the current DMA transfer count in DMA mode, or
 *          zeroing both `mTail` and `mHead` in interrupt mode).
 * @see Uart::getRxCount()
 */
void Uart::clear(void)
{
	// Disable interrupts to ensure atomic tail/head reset.
	__disable_irq();
#if defined(YSS__UART_RX_DMA)
	// DMA mode: align tail with current transfer count from DMA controller.
	mTail = mRxDma->getCurrentTransferBufferCount();
#else
	// Interrupt mode: reset indices.
	mTail = mHead = 0;
#endif
	// Re-enable global interrupts after index reset.
	__enable_irq();
}

/**
 * @details Pops one byte from the RX ring buffer and returns it as a non-negative `int16_t`
 *          (`0x00`..`0xFF`), or returns `-1` if no unread bytes are present.
 * @see Uart::push(), Uart::waitUntilReceive()
 * @bug In `YSS__UART_RX_DMA` mode, `mRcvBuf[mRcvBufSize - mTail--]` is not cast to `uint8_t`,
 *      so bytes `0x80`..`0xFF` sign-extend to negative `int16_t` values (with `0xFF` colliding
 *      with the `-1` empty sentinel). Also `mRxDma` is not declared in `Uart.h`.
 */
int16_t Uart::getRxByte(void)
{
#if defined(YSS__UART_RX_DMA)
	int32_t thisCount = mRxDma->getCurrentTransferBufferCount();
	int16_t buf = -1;

	// DMA mode: check if current transfer count has moved past tail.
	if(mTail != thisCount)
	{
		buf = mRcvBuf[mRcvBufSize - mTail--];
		if(mTail <= 0)
			mTail = mRcvBufSize;
	}

	return buf;
#else
	int16_t buf = -1;

	// Interrupt mode: check if head differs from tail.
	if (mHead != mTail)
	{
		// Cast to uint8_t so 0x80..0xFF do not sign-extend to negative values.
		buf = (uint8_t)mRcvBuf[mTail++];
		if (mTail >= mRcvBufSize)
			mTail = 0;
	}

	return buf;
#endif
}

/**
 * @details Starts a `Timeout` timer for `timeout` ms and loops, checking `getRxCount() > 0`
 *          and calling `thread::yield()` until data arrives or the timeout expires.
 * @see Uart::getRxCount(), Timeout
 */
bool Uart::waitUntilReceive(uint32_t timeout)
{
	Timeout tout(timeout);

	// Poll/yield loop until data is received or timeout is reached.
	while(true)
	{
		if(getRxCount() > 0)
			return true;
		else if(tout.isTimeout())
			return false;

		thread::yield();
	}
}

/**
 * @details Computes the number of contiguous unread bytes available starting at the current
 *          tail position without wrapping past the end of `mRcvBuf`.
 * @see Uart::getRxBuffer(), Uart::releaseRxBuffer()
 */
uint32_t Uart::getRxCount(void)
{
#if defined(YSS__UART_RX_DMA)
	int32_t thisCount = mRxDma->getCurrentTransferBufferCount();
	
	// DMA mode: calculate difference between tail and current DMA index.
	if(mTail == thisCount)	
		return 0;
	else if(mTail >= thisCount)
		return mTail - thisCount;
	else 
		return mTail;
#else
	uint32_t head = mHead, tail = mTail;

	// Interrupt mode: calculate contiguous unread bytes up to head or buffer end.
	if(tail <= head)	
		return head - tail;
	else 
		return mRcvBufSize - tail;
#endif
}

/**
 * @details Returns `&mRcvBuf[mTail]`, pointing to the oldest unread byte in interrupt mode.
 * @see Uart::getRxCount(), Uart::releaseRxBuffer()
 * @bug In `YSS__UART_RX_DMA` mode, `mTail` represents a countdown remaining count (`mRcvBufSize`
 *      down to `1`), so `&mRcvBuf[mTail]` points to the wrong offset (and out-of-bounds when
 *      `mTail == mRcvBufSize`) instead of `&mRcvBuf[mRcvBufSize - mTail]`.
 */
int8_t* Uart::getRxBuffer(void)
{
	// Return the address pointing to the current read pointer (tail).
	return &mRcvBuf[mTail];
}

/**
 * @details Advances the consumer index by `count` bytes (clamped to the contiguous readable
 *          segment in interrupt mode, wrapping `mTail` to 0 at `mRcvBufSize`).
 * @see Uart::getRxCount(), Uart::getRxBuffer()
 * @bug In `YSS__UART_RX_DMA` mode, decrementing `mTail -= count` when `count > mTail` resets
 *      `mTail` directly to `mRcvBufSize` without wrapping the excess count.
 */
void Uart::releaseRxBuffer(uint32_t count)
{
	uint32_t buf;

#if defined(YSS__UART_RX_DMA)
	// DMA mode: decrement tail offset and wrap at zero.
	mTail -= count;
	if(mTail <= 0)
		mTail = mRcvBufSize;
#else
	// Interrupt mode: clamp count to contiguous readable bytes before advancing tail.
	if(mTail < mHead)
	{
		buf = mHead - mTail;
		if(count > buf)
			count = buf;
	}
	else if(mTail > mHead)
	{
		buf = mRcvBufSize - mTail;
		if(count > buf)
			count = buf;
	}
	else
		count = 0;

	// Advance tail pointer and wrap back to index 0 at the end of the ring buffer.
	mTail += count;
	if(mTail >= mRcvBufSize)
		mTail = 0;
#endif
}

/**
 * @details Copies the supplied `handler_t` callback structure into `mIsrHandler`.
 * @see Uart::handler_t
 */
void Uart::setIsrHandler(handler_t handler)
{
	// Register the interrupt service routine callbacks.
	mIsrHandler = handler;
}