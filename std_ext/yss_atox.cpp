/*
 * Copyright (c) 2015 Yoon-Ki Hong
 *
 * This file is subject to the terms and conditions of the MIT License.
 * See the file "LICENSE" in the main directory of this archive for more details.
 */

#include <std_ext/stdlib.h>
#include <string.h>

extern "C"
{
	/**
	 * @details Translates a single ASCII character into its numeric value:
	 *          '0'-'9' map to 0-9, uppercase 'A'-'Z' map to 10-35, and lowercase 'a' maps to 10.
	 *          Returns -1 for any unrecognized character.
	 * @bug The lowercase branch checks `'a' <= ch && ch <= 'a'`, so lowercase 'b'-'f' are
	 *      rejected instead of being mapped to 11-15. Additionally, uppercase 'G'-'Z' are
	 *      accepted and return values 16-35 rather than failing hexadecimal validation.
	 * @see atox()
	 */
	int8_t translateAsciiToDecimal(char ch)
	{
		if('A' <= ch && ch <= 'Z')
		{
			// Translate uppercase 'A'-'Z' to 10-35.
			ch -= 'A' - 10;
			return ch;
		}
		else if('a' <= ch && ch <= 'a')
		{
			// Translate lowercase 'a' to 10.
			ch -= 'a' - 10;
			return ch;
		}
		else if('0' <= ch && ch <= '9')
		{
			// Translate ASCII digits '0'-'9' to 0-9.
			ch -= '0';
			return ch;
		}
		else
			// Return -1 for any unsupported character.
			return -1;
	}

	/**
	 * @details Computes the length of @p src with strlen() and unrolls hexadecimal digit
	 *          conversion from most-significant nibble to least-significant nibble using a
	 *          fallthrough switch over lengths 1 through 8. Each character is decoded via
	 *          translateAsciiToDecimal() and weighted by its corresponding power of 16.
	 *          Returns 0 immediately if the string is empty, longer than 8 characters, or
	 *          contains an invalid character.
	 * @see translateAsciiToDecimal()
	 */
	uint32_t atox(const char *src)
	{
		uint32_t hex = 0;
		uint8_t len = strlen(src);
		int8_t dec;

		// Convert string from MSB to LSB based on length (maximum 8 hex characters).
		// Switch fallthrough accumulates each nibble from the highest place value down to bit 0.
		switch(len)
		{
		case 8 :
			// Decode nibble 7 (bits 31..28).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0; // Abort if an invalid character is encountered.
			hex += 0x10000000 * dec;
			[[fallthrough]];
		case 7 :
			// Decode nibble 6 (bits 27..24).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0;
			hex += 0x01000000 * dec;
			[[fallthrough]];
		case 6 :
			// Decode nibble 5 (bits 23..20).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0;
			hex += 0x00100000 * dec;
			[[fallthrough]];
		case 5 :
			// Decode nibble 4 (bits 19..16).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0;
			hex += 0x00010000 * dec;
			[[fallthrough]];
		case 4 :
			// Decode nibble 3 (bits 15..12).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0;
			hex += 0x00001000 * dec;
			[[fallthrough]];
		case 3 :
			// Decode nibble 2 (bits 11..8).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0;
			hex += 0x00000100 * dec;
			[[fallthrough]];
		case 2 :
			// Decode nibble 1 (bits 7..4).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0;
			hex += 0x00000010 * dec;
			[[fallthrough]];
		case 1 :
			// Decode nibble 0 (bits 3..0).
			dec = translateAsciiToDecimal(*src++);
			if(dec < 0)
				return 0;
			hex += 0x00000001 * dec;
			break;
		default :
			// String is empty or longer than 8 characters; return 0.
			return 0;
		}

		return hex;
	}
}

