# Byte Conversion
This include provides functions for converting between 32-bit integers and their binary byte representations. It supports both little-endian and big-endian byte orders and optional compression.

This is useful for working with binary file formats, network protocols, or any situation where you need direct byte-level control of integer data.

`#include "int_to_byte.nvgt"`

## Example

```NVGT
#include "int_to_byte.nvgt"

void main() {
	// Convert integer to bytes (little-endian is default)
	int value = 0x12345678;
	string bytes = int_to_byte(value);
	
	println("Original: " + value);
	println("Byte length: " + bytes.length());
	
	// Convert back to integer
	int restored = byte_to_int(bytes);
	println("Restored: " + restored);
	
	// Big-endian example
	string big_endian = int_to_byte(value, int_to_byte_big_endian);
	int restored_be = byte_to_int(big_endian, int_to_byte_big_endian);
	println("Big-endian restored: " + restored_be);
}
```

## Remarks
Little-endian format stores the least significant byte first (standard on x86/x64 processors). Big-endian stores the most significant byte first (common in network protocols).

The compression parameter in `int_to_byte` allows storing smaller integers with fewer bytes by removing leading zero bytes.
