/*	
 * Copyright 2001-2021 Georges Menie (www.menie.org)
 * All rights reserved.
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the University of California, Berkeley nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE REGENTS AND CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef _CRC16_H_
#define _CRC16_H_

#include <stdint.h>

/**
 * @file crc16.h
 * @brief CRC-16/CCITT checksum calculation utilities.
 * @author Yoon-Ki Hong
 * @note Wraps the table-driven CRC-16/CCITT implementation (polynomial 0x1021) for
 *       buffer and streaming byte-by-byte calculations in the YSS framework.
 */

/**
 * @brief Computes the CRC-16/CCITT checksum over a memory buffer starting from initial CRC 0x0000.
 * @param[in] buf Pointer to the input data buffer.
 * @param[in] len Number of bytes to process.
 * @return Computed 16-bit CRC-16/CCITT value.
 * @pre @p buf must point to at least @p len readable bytes when @p len > 0.
 * @author Yoon-Ki Hong
 */
uint16_t crc16_ccitt(const void *buf, int32_t  len);

/**
 * @brief Updates an existing CRC-16/CCITT checksum over a memory buffer.
 * @param[in] buf Pointer to the input data buffer.
 * @param[in] len Number of bytes to process.
 * @param[in] crc Initial or running 16-bit CRC value.
 * @return Updated 16-bit CRC-16/CCITT value.
 * @pre @p buf must point to at least @p len readable bytes when @p len > 0.
 * @note Useful for computing a checksum incrementally across multiple buffer segments or with
 *       a non-zero seed (such as 0xFFFF).
 * @author Yoon-Ki Hong
 */
uint16_t crc16_ccitt(const void *buf, int32_t  len, uint16_t crc);

/**
 * @brief Updates an existing CRC-16/CCITT checksum with a single byte.
 * @param[in] data Single input byte to fold into the CRC.
 * @param[in] crc Current 16-bit CRC value.
 * @return Updated 16-bit CRC-16/CCITT value.
 * @note Intended for streaming or ISR-driven byte-at-a-time CRC calculation.
 * @author Yoon-Ki Hong
 */
uint16_t crc16_ccitt(int8_t data, uint16_t crc);

#endif /* _CRC16_H_ */