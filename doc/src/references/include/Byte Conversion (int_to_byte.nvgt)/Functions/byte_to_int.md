# byte_to_int
Converts a byte string back to a 32-bit integer.

`int byte_to_int(string the_bytes, uint8 endian = int_to_byte_little_endian);`

## Arguments:
* string the_bytes: the byte string to convert (1-4 bytes).
* uint8 endian = int_to_byte_little_endian: byte order used in the string.

## Returns:
int: the reconstructed integer, or 0 if the string is longer than 4 bytes.

## Remarks:
If the input string is shorter than 4 bytes, it is padded with null bytes according to the endianness.

## Example:

```NVGT
#include "int_to_byte.nvgt"

void main() {
	// Round-trip conversion
	int original = 123456;
	string bytes = int_to_byte(original);
	int restored = byte_to_int(bytes);
	
	println("Original: " + original);
	println("Restored: " + restored);
	
	// From raw bytes
	string raw = "\x01\x00\x00\x00"; // 1 in little-endian
	println("From raw: " + byte_to_int(raw)); // 1
}
```
