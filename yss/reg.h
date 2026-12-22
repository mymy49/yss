/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

/**
 * @file reg.h
 * @brief Register bit and multi-field manipulation helper macros.
 * @author Yoon-Ki Hong
 * @warning These macros perform non-atomic read-modify-write operations on registers and
 *          evaluate macro arguments multiple times; avoid passing expressions with side effects.
 */

#ifndef REG__H_
#define REG__H_

/**
 * @brief Set or clear a single bit in a destination register or variable.
 * @param[in,out] des Destination register or variable to modify.
 * @param[in] bit Non-zero to set the bit; zero to clear the bit.
 * @param[in] shift Zero-based bit position to update.
 * @warning Expands to an unbraced `if`/`else` statement; wrap in braces when used inside nested conditionals.
 * @author Yoon-Ki Hong
 */
#define setBitData(des, bit, shift) \
	if (bit)                       \
		des |= 1 << shift;         \
	else                           \
		des &= ~(1 << shift)

/**
 * @brief Extract a single bit from a source register or variable.
 * @param[in] src Source value to read from.
 * @param[in] shift Zero-based bit position to extract.
 * @return Extracted bit value (`0` or `1`).
 * @author Yoon-Ki Hong
 */
#define getBitData(src, shift) ((src >> (shift)) & 0x1)

/**
 * @brief Update a masked bit-field in a destination register or variable.
 * @param[in,out] des Destination register or variable to modify.
 * @param[in] mask Pre-shifted bitmask covering the target field.
 * @param[in] data Unshifted field value to write.
 * @param[in] shift Starting bit position of the target field.
 * @author Yoon-Ki Hong
 */
#define setFieldData(des, mask, data, shift) des = (des & ~(mask)) | (((data) << (shift)) & (mask))

/**
 * @brief Extract a masked bit-field from a source register or variable.
 * @param[in] src Source value to read from.
 * @param[in] mask Pre-shifted bitmask covering the target field.
 * @param[in] shift Starting bit position of the target field.
 * @return Right-aligned extracted field value.
 * @author Yoon-Ki Hong
 */
#define getFieldData(src, mask, shift) ((src & mask) >> shift)

/**
 * @brief Atomically (single write) update two masked bit-fields in a destination register.
 * @param[in,out] des Destination register or variable to modify.
 * @param[in] mask1 Pre-shifted bitmask for the first field.
 * @param[in] data1 Unshifted value for the first field.
 * @param[in] shift1 Starting bit position of the first field.
 * @param[in] mask2 Pre-shifted bitmask for the second field.
 * @param[in] data2 Unshifted value for the second field.
 * @param[in] shift2 Starting bit position of the second field.
 * @author Yoon-Ki Hong
 */
#define setTwoFieldsData(des, mask1, data1, shift1, mask2, data2, shift2) des = (des & ~(mask1 | mask2)) | ((data1 << shift1 & mask1) | (data2 << shift2 & mask2))

/**
 * @brief Update three masked bit-fields in a destination register in a single write.
 * @param[in,out] des Destination register or variable to modify.
 * @param[in] mask1 Pre-shifted bitmask for the first field.
 * @param[in] data1 Unshifted value for the first field.
 * @param[in] shift1 Starting bit position of the first field.
 * @param[in] mask2 Pre-shifted bitmask for the second field.
 * @param[in] data2 Unshifted value for the second field.
 * @param[in] shift2 Starting bit position of the second field.
 * @param[in] mask3 Pre-shifted bitmask for the third field.
 * @param[in] data3 Unshifted value for the third field.
 * @param[in] shift3 Starting bit position of the third field.
 * @author Yoon-Ki Hong
 */
#define setThreeFieldsData(des, mask1, data1, shift1, mask2, data2, shift2, mask3, data3, shift3) des = (des & ~((mask1)|(mask2)|(mask3))) | (((data1) << (shift1) | (data2) << (shift2) | (data3) << (shift3)) & ((mask1)|(mask2)|(mask3)))

/**
 * @brief Update four masked bit-fields in a destination register in a single write.
 * @param[in,out] des Destination register or variable to modify.
 * @param[in] mask1 Pre-shifted bitmask for the first field.
 * @param[in] data1 Unshifted value for the first field.
 * @param[in] shift1 Starting bit position of the first field.
 * @param[in] mask2 Pre-shifted bitmask for the second field.
 * @param[in] data2 Unshifted value for the second field.
 * @param[in] shift2 Starting bit position of the second field.
 * @param[in] mask3 Pre-shifted bitmask for the third field.
 * @param[in] data3 Unshifted value for the third field.
 * @param[in] shift3 Starting bit position of the third field.
 * @param[in] mask4 Pre-shifted bitmask for the fourth field.
 * @param[in] data4 Unshifted value for the fourth field.
 * @param[in] shift4 Starting bit position of the fourth field.
 * @author Yoon-Ki Hong
 */
#define setFourFieldsData(des, mask1, data1, shift1, mask2, data2, shift2, mask3, data3, shift3, mask4, data4, shift4) des = (des & ~((mask1)|(mask2)|(mask3)|(mask4))) | (((data1) << (shift1) | (data2) << (shift2) | (data3) << (shift3) | (data4) << (shift4)) & ((mask1)|(mask2)|(mask3)|(mask4)))

#endif