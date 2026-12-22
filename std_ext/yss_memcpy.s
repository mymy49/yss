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
	.func memcpy
	.type memcpy, %function
	.global memcpy
	.section .text, "ax"

/**
 * @details ARM Cortex-M3/M4/M7 Thumb-2 implementation of memcpy().
 *          Checks 4-byte alignment of both source and destination pointers:
 *          - When both pointers are 4-byte aligned, copies 256-byte chunks via 16 unrolled
 *            LDMIA/STMIA pairs (16 bytes per pair), using a PC-relative jump into the unrolled
 *            block for sizes below 256 bytes, followed by 8/4/2/1-byte tail handling.
 *          - When either pointer is unaligned, copies 128-byte chunks via 32 unrolled hardware-
 *            supported unaligned LDR/STR pairs (4 bytes per pair) and finishes trailing bytes.
 *
 *          Register map:
 *          - r0: Destination pointer (advanced as bytes are written)
 *          - r1: Source pointer (advanced as bytes are read)
 *          - r2: Remaining byte count
 *          - r3-r6: Scratch / transfer registers
 * @bug Unlike standard C memcpy(), r0 is not preserved and returns the advanced end-of-copy
 *      destination pointer instead of the original destination address.
 */
memcpy:
	push {r3-r6}             // Save working registers on the stack
	// Check 4-byte alignment of both destination (r0) and source (r1)
	orr r3, r0, r1           // Combine lower address bits of both pointers
	ands r3, 0x3             // Test bits [1:0] for non-zero misalignment
	bne unalignedHanler      // Branch to unaligned word copy path if either pointer is unaligned

repeat:
	// Process large aligned block copies in 256-byte chunks
	movs r4, #256            // Block chunk size = 256 bytes
	subs r3, r2, r4          // Compare remaining size with 256
	bge greater              // Copy a full 256-byte chunk if size >= 256
	
	// Computed jump into the unrolled LDMIA/STMIA sequence for sizes < 256 bytes
	ands r3, r2, #0xf        // Save remaining tail bytes modulo 16
	bic r2, #0xf             // Round size down to a 16-byte multiple
	subs r4, r4, r2          // Bytes to skip = 256 - (size & ~15)
	lsrs r4, r4, #2          // Convert skipped bytes to Thumb instruction byte offset (4 bytes per 16-byte pair)
	adds r4, r4, #2          // Skip past the 'subs r2, #256' instruction at 'greater'
	movs r2, r3              // Restore tail remainder (< 16 bytes) into r2
	add pc, pc, r4           // Jump directly to the matching LDMIA/STMIA pair

greater:
	subs r2, #256            // Deduct 256 bytes from remaining count
	// Unrolled block copy: 16 pairs of LDMIA/STMIA transfer 256 bytes (16 bytes per pair)
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	ldmia   R1!,{R3-R6}
	stmia   R0!,{R3-R6}
	movs r4, #16
	subs r3, r2, r4          // Check if at least 16 bytes still remain
	bge repeat               // Loop back for another aligned block if remaining >= 16
	movs r2, r2              // Update flags to test for zero remaining bytes
	beq finish               // Exit immediately if no bytes remain

	// Copy 8-byte tail chunk if remaining >= 8
	subs r3, r2, #8
	blt sub4                 // Skip to 4-byte tail if < 8 bytes remain
	ldmia   R1!,{R3-R4}      // Load 2 words (8 bytes) from source
	stmia   R0!,{R3-R4}      // Store 2 words (8 bytes) to destination
	subs r2, #8              // Deduct 8 bytes from remaining count

sub4:
	// Copy 4-byte word if remaining >= 4
	subs r3, r2, #4
	blt sub2                 // Skip to 2-byte tail if < 4 bytes remain
	ldr r3, [r1], #4         // Load 1 word and advance source by 4
	str r3, [r0], #4         // Store 1 word and advance destination by 4
	subs r2, #4              // Deduct 4 bytes from remaining count

sub2:
	// Copy 2-byte halfword if remaining >= 2
	subs r3, r2, #2
	blt sub1                 // Skip to 1-byte tail if < 2 bytes remain
	ldrh r3, [r1], #2        // Load 1 halfword and advance source by 2
	strh r3, [r0], #2        // Store 1 halfword and advance destination by 2
	subs r2, #2              // Deduct 2 bytes from remaining count

sub1:
	// Copy final 1-byte remainder if remaining == 1
	movs r2, r2
	beq finish               // Exit if 0 bytes remain
	ldrb r3, [r1], #1        // Load final byte from source
	strb r3, [r0], #1        // Store final byte to destination

finish:
	pop {r3-r6}              // Restore saved working registers
	bx lr                    // Return to caller

unalignedHanler:
	// Unaligned copy path relying on Cortex-M3/M4/M7 hardware unaligned LDR/STR support
	movs r4, #128            // Unaligned chunk size = 128 bytes
	subs r3, r2, r4          // Compare remaining size with 128
	bge greaterUnaligned     // Copy a full 128-byte chunk if size >= 128

	// Computed jump into the unrolled LDR/STR sequence for unaligned sizes < 128 bytes
	ands r3, r2, #0x3        // Save remaining tail bytes modulo 4
	bic r2, #0x3             // Round size down to a 4-byte multiple
	subs r4, r4, r2          // Bytes to skip = 128 - (size & ~3)
	lsls r4, r4, #1          // Convert skipped bytes to instruction byte offset (8 bytes per 4-byte LDR/STR pair)
	movs r2, r3              // Restore tail remainder (< 4 bytes) into r2
	add pc, pc, r4           // Jump directly into the matching LDR/STR pair

greaterUnaligned:
	subs r2, #128            // Deduct 128 bytes from remaining count
	// Unrolled unaligned word copies: 32 LDR/STR pairs transfer 128 bytes (4 bytes per pair)
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	ldr r3, [r1], #4
	str r3, [r0], #4
	movs r4, #4
	subs r3, r2, r4          // Check if more than 4 bytes still remain
	bhi unalignedHanler      // Loop back for another unaligned block if remaining > 4
	b sub4                   // Handle remaining 0..4 bytes via shared tail path

	.endfunc
#endif
