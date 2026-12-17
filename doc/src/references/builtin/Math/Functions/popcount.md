# popcount
Counts the number of set bits (ones) in an unsigned integer.

```NVGT
int popcount(uint8 x);
int popcount(uint16 x);
int popcount(uint32 x);
int popcount(uint64 x);
```

## Arguments
* uint8/uint16/uint32/uint64 x: the unsigned integer value.

## Returns
int: the number of bits that are set to 1 in the value.

## Remarks
Population count (also known as Hamming weight or sideways sum) counts the total number of one bits in the binary representation of a value.

This operation is useful for:
* Counting flags set in a bitmask
* Calculating Hamming distances between values
* Implementing error detection codes
* Various algorithmic applications

Properties:
* popcount(0) = 0
* popcount(255) = 8 (all bits set for uint8)
* popcount(x) + popcount(~x) = number of bits in the type
* popcount(x & y) <= min(popcount(x), popcount(y))

## Example
```NVGT
void main() {
	uint8 a = 0;    // 00000000 -> 0 bits set
	uint8 b = 255;  // 11111111 -> 8 bits set
	uint8 c = 170;  // 10101010 -> 4 bits set
	uint8 d = 7;    // 00000111 -> 3 bits set
	alert("popcount", "popcount(0) = " + popcount(a) +
		"\npopcount(255) = " + popcount(b) +
		"\npopcount(170) = " + popcount(c) +
		"\npopcount(7) = " + popcount(d));
	// Count flags in a bitmask
	uint32 flags = 0b10110100;
	alert("Flags set", "Number of flags: " + popcount(flags)); // 4
}
```
