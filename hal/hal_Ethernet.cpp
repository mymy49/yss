// Implementation of common Ethernet HAL descriptor-ring management utilities.

#include <hal/Ethernet.h>

/**
 * @details Zero-initializes the PHY address, descriptor ring pointers, raw buffer pointer,
 *          and RX/TX descriptor counts.
 */
Ethernet::Ethernet()
{
    mPhysicalLayerAddr = 0;
	mMallocBuffer = nullptr;
	mRxDesc = nullptr;
	mTxDesc = nullptr;
	mRxDescCount = 0;
	mTxDescCount = 0;
}

/**
 * @details Validates that @p pa fits within the 5-bit IEEE 802.3 MDIO PHY address range (0..31),
 *          stores it in `mPhysicalLayerAddr`, and invokes `updateConfig()` so the derived driver
 *          propagates the change to hardware.
 * @see Ethernet::updateConfig()
 */
error_t Ethernet::setPhysicalLayerAddress(uint8_t pa)
{
	// IEEE 802.3 MDIO supports 5-bit PHY addresses (0..31).
	if(pa < 32)
	{
		mPhysicalLayerAddr = pa;
		updateConfig();

		return error_t::ERROR_NONE;
	}
	else
		return error_t::OUT_OF_RANGE;
}

/**
 * @details Allocates a single contiguous heap block large enough to hold the RX descriptor ring,
 *          TX descriptor ring, packet buffers (`mMaxBufferSize` bytes per descriptor), and 128 bytes
 *          of alignment padding (64-byte cache-line boundaries for both descriptor tables and packet
 *          buffers). Initializes RX descriptors owned by DMA (`OWN = 1`) with `RER` on the last
 *          entry, and TX descriptors owned by CPU (`OWN = 0`) with `TER` on the last entry.
 * @see Ethernet::DmaDesc, Ethernet::initialize()
 */
error_t Ethernet::malloc()
{
	// Require at least one RX and one TX descriptor before allocating rings.
	if (mRxDescCount == 0 || mTxDescCount == 0)
		return error_t::WRONG_CONFIG;

	// Free any previously allocated descriptor/buffer pool to avoid leaks on re-initialization.
	if (mMallocBuffer)
	{
		delete[] mMallocBuffer;
		mMallocBuffer = nullptr;
	}

	// Compute total memory needed for descriptors, packet buffers, and two 64-byte alignment pads.
	uint32_t descTotalSize = sizeof(DmaDesc) * (mRxDescCount + mTxDescCount);
	uint32_t bufferTotalSize = mMaxBufferSize * (mRxDescCount + mTxDescCount);
	uint32_t totalAllocSize = descTotalSize + bufferTotalSize + 128;

	mMallocBuffer = new uint8_t[totalAllocSize];
	if (mMallocBuffer == nullptr)
		return error_t::MALLOC_FAILED;
	
	// Align base address up to a 64-byte boundary for the RX and TX descriptor rings.
	uintptr_t addr = (uintptr_t)mMallocBuffer;
	addr = (addr + 0x3F) & ~((uintptr_t)0x3F);

	// Place RX descriptor ring at the aligned start address.
	mRxDesc = (DmaDesc*)addr;
	addr += sizeof(DmaDesc) * mRxDescCount;

	// Place TX descriptor ring immediately after the RX ring.
	mTxDesc = (DmaDesc*)addr;
	addr += sizeof(DmaDesc) * mTxDescCount;

	// Align packet buffer start up to a 64-byte boundary and link each RX descriptor to its buffer.
	addr = (addr + 63) & ~((uintptr_t)63);
	for(uint32_t i = 0; i < mRxDescCount; i++)
	{
		mRxDesc[i].status = (1U << 31);         // OWN = 1 (owned by DMA for incoming frames).
		mRxDesc[i].control = mMaxBufferSize;    // RBS1: receive buffer 1 size in bytes.
		mRxDesc[i].buffer1Addr = addr;
		mRxDesc[i].buffer2Addr = 0;
		addr += mMaxBufferSize;
	}
	// Mark the final RX descriptor with RER (Receive End of Ring, bit 15) to wrap to index 0.
	mRxDesc[mRxDescCount - 1].control |= (1U << 15);

	// Initialize TX descriptors as CPU-owned and link each to its dedicated packet buffer.
	for (uint32_t i = 0; i < mTxDescCount; i++)
	{
		mTxDesc[i].status = 0;                  // OWN = 0 (owned by CPU until frame is queued).
		mTxDesc[i].control = 0;
		mTxDesc[i].buffer1Addr = addr;
		mTxDesc[i].buffer2Addr = 0;
		addr += mMaxBufferSize;
	}
	// Mark the final TX descriptor with TER (Transmit End of Ring, bit 21) to wrap to index 0.
	mTxDesc[mTxDescCount - 1].status |= (1U << 21);

	return error_t::ERROR_NONE;
}

