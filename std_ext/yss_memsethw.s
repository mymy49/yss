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
	.func memsethw
	.type memsethw, %function
	.global memsethw
	.section .text, "ax"

/**
 * @details ARM Cortex-M3/M4/M7 Thumb-2 implementation of memsethw().
 *          Duplicates the lower 16 bits of r1 into both halves of a 32-bit word, writes a
 *          leading halfword if the destination is only 2-byte aligned, then fills 512-byte
 *          chunks via 32 unrolled STMIA instructions (16 bytes each) with a PC-relative jump
 *          for smaller counts, followed by 8/4/2-byte tail stores.
 *
 *          Register map:
 *          - r0: Destination pointer (advanced as memory is written)
 *          - r1: Halfword fill value in bits [15:0]
 *          - r2: Byte count to fill (must be a multiple of 2)
 *          - r3: Scratch register for duplication and remaining-count checks
 *          - r4-r7: Duplicated 32-bit pattern for STMIA bursts
 * @bug When the destination pointer is 2-byte aligned (not 4-byte aligned), the leading
 *      halfword store advances r0 by 2 without decrementing r2 by 2, writing 2 extra bytes.
 * @see std_ext/string.h
 */
memsethw:
	push {r4-r7}             // Save callee-saved registers r4-r7
	ands r2, r2              // Test byte count for zero
	beq finish               // Exit immediately if count is 0
	
	// Duplicate the 16-bit fill value in r1 across both halves of r4
	mov r4, #0xffff
	lsl r4, #16              // Build 0xFFFF0000 mask
	bic r1, r4               // Clear upper 16 bits of r1
	lsl r3, r1, #16          // Shift lower 16 bits into upper 16 bits
	orr r4, r1, r3           // Combine into duplicated 32-bit pattern in r4
	
	// Replicate pattern across r5-r7 for 16-byte STMIA bursts
	mov r5, r4
	mov r6, r4
	mov r7, r4

	// Check whether destination pointer (r0) is 4-byte aligned
	ands r1, r0, #3          // Test bits [1:0] of r0
	beq repeat               // Skip alignment prologue if already 4-byte aligned
	
	// Destination is 2-byte aligned; write 1 leading halfword to reach 4-byte alignment
	strh r4, [R0]
	adds r0, #2

repeat:
	// Process large block fills in 512-byte chunks
	movs r1, #512            // Block chunk size = 512 bytes
	subs r3, r2, r1          // Compare remaining size with 512
	bge greater              // Fill a full 512-byte chunk if size >= 512

	// Computed jump into the unrolled STMIA sequence for sizes < 512 bytes
	ands r3, r2, #0xf        // Save remaining tail bytes modulo 16
	bic r2, #0xf             // Round size down to a 16-byte multiple
	subs r1, r1, r2          // Bytes to skip = 512 - (size & ~15)
	lsr r1, r1, #3           // Convert skipped bytes to Thumb instruction offset (2 bytes per 16-byte STMIA)
	adds r1, r1, #2          // Skip past 'subs r2, #512' at 'greater'
	movs r2, r3              // Restore tail remainder (< 16 bytes) into r2
	bic r2, #1               // Enforce 2-byte granularity on remainder
	add pc, pc, r1           // Jump directly into the matching STMIA instruction

greater:
	subs r2, #512            // Deduct 512 bytes from remaining count
	// Unrolled block store: 32 STMIA instructions write 512 bytes (16 bytes per instruction)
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
	// Fill final 2-byte halfword if remaining == 2
	movs r2, r2
	beq finish               // Exit if 0 bytes remain
	strh r4, [r0], #2        // Store final halfword and advance destination by 2

finish:
	pop {r4-r7}              // Restore saved registers
	bx lr                    // Return to caller

#elif defined(YSS__CORE_CM0_H_GENERIC) || defined(YSS__CORE_CM23_H_GENERIC)
	.thumb_func
	.syntax unified
	.func memsethw
	.type memsethw, %function
	.global memsethw
	.section .text, "ax"

/**
 * @details ARM Cortex-M0 / Cortex-M23 Thumb-1 implementation of memsethw().
 *          Duplicates the lower 16 bits of r1 into a 32-bit word in r4, masks r2 to an even
 *          byte count, aligns r0 to a 4-byte boundary via an initial STRH if needed, and fills
 *          memory in 128-byte unrolled STR/ADDS bursts (32 words per iteration) using a
 *          PC-relative computed jump for sizes below 128 bytes.
 *
 *          Register map:
 *          - r0: Destination pointer (advanced as memory is written)
 *          - r1: Halfword fill value / jump offset scratch
 *          - r2: Remaining byte count
 *          - r3: Scratch register
 *          - r4: Duplicated 32-bit fill pattern
 *          - r5: Bitmask scratch register
 * @see std_ext/string.h
 */
memsethw:
	push {r4-r5}             // Save callee-saved registers r4-r5
	ands r2, r2              // Test byte count for zero
	beq finish               // Exit immediately if count is 0
	
	// Duplicate the 16-bit fill value in r1 across both halves of r4
	ldr r4, =0xFFFF0000      // Load upper-halfword clear mask
	bics r1, r4              // Clear upper 16 bits of r1
	lsls r3, r1, #16         // Shift lower 16 bits into upper 16 bits
	mov r4, r1
	orrs r4, r3              // Combine into duplicated 32-bit pattern in r4
	
	// Enforce 2-byte granularity on the byte count (clear bit 0 of r2)
	movs r5, #1
	bics r2, r5

	// Check whether destination pointer (r0) is 4-byte aligned
	movs r5, #3
	ands r5, r0, r5          // Test bits [1:0] of r0
	beq repeat               // Skip alignment prologue if already 4-byte aligned
	
	// Destination is 2-byte aligned; write 1 leading halfword and advance to 4-byte alignment
	strh r4, [R0]
	adds r0, #2
	subs r2, #2              // Deduct the 2 bytes written from remaining count

repeat:
	// Process block fills in 128-byte chunks
	ldr r1, =128             // Block chunk size = 128 bytes
	subs r3, r2, r1          // Compare remaining size with 128
	bge greater              // Fill a full 128-byte chunk if size >= 128

	// Computed jump into the unrolled STR/ADDS sequence for sizes < 128 bytes
	movs r5, #0x03
	ands r3, r3, r5          // Extract remaining tail bytes modulo 4
	bics r2, r5              // Round size down to a 4-byte multiple
	subs r1, r1, r2          // Instruction offset = 128 - (size & ~3) (4 bytes per STR+ADDS pair)
	movs r2, r3              // Restore tail remainder (< 4 bytes) into r2
	add pc, pc, r1           // Jump directly into the matching STR+ADDS pair

greater:
	subs r2, #128            // Deduct 128 bytes from remaining count
	// Unrolled block store: 32 STR+ADDS pairs write 128 bytes (4 bytes per pair)
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	str	r4, [R0]
	adds r0, #4
	movs r5, #4
	subs r3, r2, r5          // Check if at least 4 bytes still remain
	bge repeat               // Repeat block fill if remaining >= 4
	movs r2, r2              // Test for zero remaining bytes
	beq finish               // Exit if 0 bytes remain
	
	// Write final 2-byte halfword when remaining count is 2
	strh r4, [r0]

finish:
	pop {r4-r5}              // Restore saved registers
	bx lr                    // Return to caller
#endif
