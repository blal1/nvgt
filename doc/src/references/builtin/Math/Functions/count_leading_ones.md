# count_leading_ones
Counts the number of consecutive one bits starting from the most significant bit.

```NVGT
int count_leading_ones(uint8 x);
int count_leading_ones(uint16 x);
int count_leading_ones(uint32 x);
int count_leading_ones(uint64 x);
```

## Arguments
* uint8/uint16/uint32/uint64 x: the unsigned integer value.

## Returns
int: the number of consecutive one bits starting from the most significant bit.

## Remarks
This function counts how many one bits appear before the first zero bit when looking at the binary representation from left to right (most significant to least significant).

For a value with all bits set (e.g., 255 for uint8), it returns the total number of bits in the type.

This is equivalent to `count_leading_zeroes(~x)`.

Properties:
* count_leading_ones(0) = 0
* count_leading_ones(255) for uint8 = 8 (binary: 11111111)
* count_leading_ones(240) for uint8 = 4 (binary: 11110000)

## Example
```NVGT
void main() {
	uint8 a = 0;   // 00000000 -> 0 leading ones
	uint8 b = 255; // 11111111 -> 8 leading ones
	uint8 c = 240; // 11110000 -> 4 leading ones
	uint8 d = 254; // 11111110 -> 7 leading ones
	alert("count_leading_ones", "clo(0) = " + count_leading_ones(a) +
		"\nclo(255) = " + count_leading_ones(b) +
		"\nclo(240) = " + count_leading_ones(c) +
		"\nclo(254) = " + count_leading_ones(d));
}
```
