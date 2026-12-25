# int_to_byte
Converts a 32-bit integer to a byte string.

`string int_to_byte(int the_int, uint8 endian = int_to_byte_little_endian, int compress = 4);`

## Arguments:
* int the_int: the integer to convert.
* uint8 endian = int_to_byte_little_endian: byte order (little or big endian).
* int compress = 4: minimum output length (1-4); smaller values remove leading zero bytes.

## Returns:
string: a string containing the byte representation (up to 4 bytes).

## Remarks:
When `compress` is less than 4, leading zero bytes are removed to save space. The resulting string is padded to at least `compress` bytes. With 0, the integer 0 gives an empty string.

Negative numbers always take 4 bytes, because their highest bytes are not zero.

If you use a smaller value than 4, store the length of the string as well, as nothing in it tells where it ends. To write several numbers to a file or to a packet, a datastream with its write_int and read_int functions is usually simpler.

## Example:

```NVGT
#include "int_to_byte.nvgt"

void main() {
	// Full 4-byte conversion
	string full = int_to_byte(255);
	println("Full length: " + full.length()); // 4
	
	// Compressed (minimum 1 byte)
	string compressed = int_to_byte(255, int_to_byte_little_endian, 1);
	println("Compressed length: " + compressed.length()); // 1
	
	// Big-endian
	string big = int_to_byte(0x1234, int_to_byte_big_endian);
	println("Big-endian length: " + big.length()); // 4
}
```
