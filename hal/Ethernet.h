/*
 * Copyright (c) 2026 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file Ethernet.h
 * @brief Hardware Abstraction Layer (HAL) base class for Ethernet MAC/DMA controllers.
 * @author Yoon-Ki Hong
 */

#ifndef	YSS_HAL_ETHERNET__H_
#define	YSS_HAL_ETHERNET__H_

#include <yss/Mutex.h>
#include <yss/error.h>

/**
 * @class Ethernet
 * @brief Abstract HAL base class for Ethernet MAC controllers using ring-mode DMA descriptors.
 * @author Yoon-Ki Hong
 * @note
 * Manages common Ethernet MAC/PHY configuration state (`mPhysicalLayerAddr`, descriptor ring
 * counts) and allocates cache-line-aligned RX/TX DMA descriptor rings and packet buffers via
 * `malloc()`. Concrete MCU Ethernet drivers derive from this class and implement
 * `initialize()` and `updateConfig()`.
 */
class Ethernet
{
public :
	/**
	 * @struct config_t
	 * @brief Initialization configuration parameters for an Ethernet controller.
	 * @author Yoon-Ki Hong
	 */
	struct config_t
	{
	    uint8_t macAddress[6];      ///< Unique 6-byte hardware MAC address of the board.
		uint16_t rxDescriptorCount; ///< Number of RX DMA descriptors in the receive ring.
		uint16_t txDescriptorCount; ///< Number of TX DMA descriptors in the transmit ring.

	    // 1. PHY options (reserved for future expansion)
	    //bool autoNegotiation;       // Enable PHY auto-negotiation
	    //// 2. MAC / packet options
	    //bool enableChecksumOffload; // Enable hardware checksum offload
	    //// 3. Memory / DMA options
	    //void *rxDescriptorTable;    // RX descriptor table base address (alignment required)
	    //void *txDescriptorTable;    // TX descriptor table base address (alignment required)
	    //uint16_t rxDescriptorCount; // Number of RX descriptors
	    //uint16_t txDescriptorCount; // Number of TX descriptors
	};

	/**
	 * @brief Construct an Ethernet HAL instance with default unallocated descriptor state.
	 * @author Yoon-Ki Hong
	 */
	Ethernet();

	/**
	 * @brief Initialize the Ethernet MAC, DMA rings, and associated PHY interface.
	 * @param[in] config Ethernet configuration containing MAC address and descriptor counts.
	 * @return `error_t::ERROR_NONE` on success, otherwise an error code.
	 * @author Yoon-Ki Hong
	 */
	virtual error_t initialize(config_t config) = 0;

	/**
	 * @brief Configure the MDIO/SMI physical layer (PHY) transceiver address.
	 * @param[in] pa 5-bit PHY address (`0` to `31`).
	 * @return `error_t::ERROR_NONE` on success, or `error_t::OUT_OF_RANGE` if @p pa >= 32.
	 * @author Yoon-Ki Hong
	 */
	error_t setPhysicalLayerAddress(uint8_t pa);

protected :
	/**
	 * @struct DmaDesc
	 * @brief 4-word Ethernet DMA descriptor (DES0..DES3) aligned to an 8-byte boundary.
	 * @author Yoon-Ki Hong
	 */
	struct DmaDesc
	{
	    volatile uint32_t status;      ///< DES0: Status and control flags (OWN, Frame Length, TER, etc.).
	    volatile uint32_t control;     ///< DES1: Buffer size and ring control flags (RBS1, RER, TCH, etc.).
	    volatile uint32_t buffer1Addr; ///< DES2: Primary packet data buffer address.
	    volatile uint32_t buffer2Addr; ///< DES3: Secondary buffer address or next descriptor address in chain mode.
	} __attribute__((aligned(8)));     // 8-byte or cache-line alignment required.
	
	DmaDesc *mTxDesc;                  ///< Base pointer to the TX DMA descriptor ring.
	DmaDesc *mRxDesc;                  ///< Base pointer to the RX DMA descriptor ring.
	uint8_t *mMallocBuffer;            ///< Raw heap allocation backing descriptors and packet buffers.
	uint16_t mRxDescCount;             ///< Number of descriptors in the RX ring.
	uint16_t mTxDescCount;             ///< Number of descriptors in the TX ring.
	uint8_t mPhysicalLayerAddr;        ///< Active 5-bit PHY MDIO address (0..31).

	static const uint16_t mMaxBufferSize = 1536; ///< Per-descriptor packet buffer size in bytes (cache-line multiple).

	/**
	 * @brief Apply updated Ethernet configuration parameters to the underlying hardware registers.
	 * @author Yoon-Ki Hong
	 */
	virtual void updateConfig() = 0;

	/**
	 * @brief Allocate and initialize aligned RX/TX DMA descriptor rings and packet buffers.
	 * @return `error_t::ERROR_NONE` on success, `error_t::WRONG_CONFIG` if descriptor counts are zero,
	 *         or `error_t::MALLOC_FAILED` if heap allocation fails.
	 * @pre `mRxDescCount` and `mTxDescCount` must be configured to non-zero values before calling.
	 * @author Yoon-Ki Hong
	 */
	error_t malloc();
};

#endif

