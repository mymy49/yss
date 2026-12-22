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
	.func memsetw
	.type memsetw, %function
	.global memsetw
	.section .text, "ax"

/**
 * @details ARM Cortex-M3/M4/M7 Thumb-2 implementation of memsetw().
 *          Assumes the destination pointer is already 4-byte aligned and fills memory in
 *          512-byte chunks via 32 unrolled STMIA instructions (16 bytes each), using a
 *          PC-relative computed jump for sizes below 512 bytes, followed by 8-byte and 4-byte
 *          tail stores.
 *
 *          Register map:
 *          - r0: Destination pointer (advanced as memory is written)
 *          - r1: 32-bit fill word
 *          - r2: Byte count to fill (must be a multiple of 4)
 *          - r3: Scratch register for remaining-count checks
 *          - r4-r7: Replicated 32-bit fill pattern for STMIA bursts
 * @see std_ext/string.h
 */
memsetw:
	push {r3-r7}             // Save working registers on the stack
	
	// Replicate the 32-bit fill word across r4-r7 for 16-byte STMIA bursts
	mov r4, r1
	mov r5, r1
	mov r6, r1
	mov r7, r1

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
	bic r2, #0x3             // Enforce 4-byte granularity on remainder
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
	// Fill final 4-byte word if remaining == 4
	movs r2, r2
	beq finish               // Exit if 0 bytes remain
	str r4, [r0], #4         // Store final word and advance destination by 4

finish:
	pop {r3-r7}              // Restore saved working registers
	bx lr                    // Return to caller

#endif