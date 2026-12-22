/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <drv/mcu.h>

#if defined(YSS__CORE_CM3_CM4_CM7_H_GENERIC)
	.thumb_func
	.syntax unified
	.func memset
	.type memset, %function
	.global memset
	.section .text, "ax"

/**
 * @details ARM Cortex-M3/M4/M7 Thumb-2 implementation of memset().
 *          Replicates the 8-bit fill byte across all four bytes of a 32-bit word, then checks
 *          destination alignment:
 *          - For 4-byte aligned destinations, fills in 256-byte chunks via 16 unrolled STMIA
 *            instructions (16 bytes each) with a PC-relative jump for sizes < 256 bytes,
 *            followed by 8/4/2/1-byte tail writes.
 *          - For unaligned destinations, fills in 128-byte chunks via 32 unrolled hardware-
 *            supported unaligned STR instructions (4 bytes each), followed by 2/1-byte tails.
 *
 *          Register map:
 *          - r0: Destination pointer (advanced as bytes are written)
 *          - r1: Fill byte (replicated into 32-bit pattern)
 *          - r2: Remaining byte count
 *          - r3: Temporary register for alignment checks and arithmetic
 *          - r4-r7: Replicated 32-bit fill pattern for STMIA bursts
 * @bug Unlike standard C memset(), r0 is not preserved and returns the advanced end-of-fill
 *      destination pointer instead of the original destination address.
 */
memset:
	push {r3-r7}             // Save working registers on the stack
	
	// Replicate the 8-bit fill value in r1 across all 4 bytes of r1
	bic r1, #0xffffff00      // Mask out upper 24 bits, keeping bits [7:0]
	lsl r3, r1, #8           // Shift fill byte into bits [15:8]
	orr r1, r3               // Combine into duplicated 16-bit halfword
	lsl r3, r1, #16          // Shift duplicated halfword into bits [31:16]
	orr r1, r3               // Combine into duplicated 32-bit word pattern

	// Check whether destination pointer (r0) is 4-byte aligned
	mov r3, r0
	ands r3, 0x3             // Test lower 2 address bits
	bne unalignedRepeat      // Branch to unaligned word-fill path if misaligned

	// Copy the 32-bit fill pattern into r4-r7 for 16-byte STMIA bursts
	mov r4, r1
	mov r5, r4
	mov r6, r4
	mov r7, r4

repeat:
	// Process large aligned block fills in 256-byte chunks
	movs r1, #256            // Block chunk size = 256 bytes
	subs r3, r2, r1          // Compare remaining size with 256
	bge greater              // Fill a full 256-byte chunk if size >= 256

	// Computed jump into the unrolled STMIA sequence for sizes < 256 bytes
	ands r3, r2, #0xf        // Save tail remainder modulo 16
	bic r2, #0xf             // Round size down to a 16-byte multiple
	subs r1, r1, r2          // Bytes to skip = 256 - (size & ~15)
	lsr r1, r1, #3           // Convert skipped bytes to Thumb instruction offset (2 bytes per 16-byte STMIA)
	adds r1, r1, #2          // Skip past 'subs r2, #256' at 'greater'
	movs r2, r3              // Restore tail remainder (< 16 bytes) into r2
	add pc, pc, r1           // Jump directly into the matching STMIA instruction

greater:
	subs r2, #256            // Deduct 256 bytes from remaining count
	// Unrolled block store: 16 STMIA instructions write 256 bytes (16 bytes per instruction)
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	stmia   R0!,{R4-R7}
	subs r3, r2, #16         // Check if more than 16 bytes still remain
	bhi repeat               // Repeat block fill if remaining > 16 bytes
	movs r2, r2              // Test for zero remaining bytes
	beq finish               // Exit if fill is complete

	// Fill 8-byte tail chunk if remaining >= 8
	subs r3, r2, #8
	blt sub4                 // Skip to 4-byte tail if < 8 bytes remain
	stmia   R0!,{R4-R5}      // Store 2 words (8 bytes)
	subs r2, #8              // Deduct 8 bytes from remaining count

sub4:
	// Fill 4-byte word if remaining >= 4
	subs r3, r2, #4
	blt sub2                 // Skip to 2-byte tail if < 4 bytes remain
	str r4, [r0], #4         // Store 1 word and advance destination by 4
	subs r2, #4              // Deduct 4 bytes from remaining count

sub2:
	// Fill 2-byte halfword if remaining >= 2
	subs r3, r2, #2
	blt sub1                 // Skip to 1-byte tail if < 2 bytes remain
	strh r4, [r0], #2        // Store 1 halfword and advance destination by 2
	subs r2, #2              // Deduct 2 bytes from remaining count

sub1:
	// Fill final 1-byte remainder if remaining == 1
	movs r2, r2
	beq finish               // Exit if 0 bytes remain
	strb r4, [r0], #1        // Store final byte and advance destination by 1

finish:
	pop {r3-r7}              // Restore saved working registers
	bx lr                    // Return to caller

unalignedRepeat:
	// Unaligned fill path using Cortex-M3/M4/M7 hardware unaligned STR instructions
	movs r4, #128            // Unaligned chunk size = 128 bytes
	subs r3, r2, r4          // Compare remaining size with 128
	bge greaterUnaligned     // Fill a full 128-byte chunk if size >= 128

	// Computed jump into the unrolled STR sequence for unaligned sizes < 128 bytes
	ands r3, r2, #0x3        // Save remaining tail bytes modulo 4
	bic r2, #0x3             // Round size down to a 4-byte multiple
	subs r4, r4, r2          // Instruction offset = 128 - (size & ~3) (4 bytes per STR instruction)
	movs r2, r3              // Restore tail remainder (< 4 bytes) into r2
	add pc, pc, r4           // Jump directly into the matching STR instruction

greaterUnaligned:
	subs r2, #128            // Deduct 128 bytes from remaining count
	// Unrolled unaligned word store: 32 STR instructions write 128 bytes (4 bytes each)
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	str r1, [r0], #4
	subs r3, r2, #4          // Check if more than 4 bytes still remain
	bhi unalignedRepeat      // Loop back if remaining > 4 bytes
	subs r3, r2, #2          // Check if at least 2 bytes remain
	blt unalignedSub1        // Skip to 1-byte tail if < 2 bytes remain
	strh r1, [r0], #2        // Store 1 halfword and advance destination by 2
	subs r2, #2              // Deduct 2 bytes from remaining count

unalignedSub1:
	// Fill final 1-byte remainder if remaining == 1
	movs r2, r2
	beq finish               // Exit if 0 bytes remain
	strb r1, [r0], #1        // Store final byte and advance destination by 1
	b finish                 // Return via shared epilogue

	.endfunc
#endif
