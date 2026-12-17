# count_trailing_ones
Counts the number of consecutive one bits starting from the least significant bit.

```NVGT
int count_trailing_ones(uint8 x);
int count_trailing_ones(uint16 x);
int count_trailing_ones(uint32 x);
int count_trailing_ones(uint64 x);
```

## Arguments
* uint8/uint16/uint32/uint64 x: the unsigned integer value.

## Returns
int: the number of consecutive one bits starting from the least significant bit.

## Remarks
This function counts how many one bits appear before the first zero bit when looking at the binary representation from right to left (least significant to most significant).

For a value with all bits set (e.g., 255 for uint8), it returns the total number of bits in the type.

This is equivalent to `count_trailing_zeroes(~x)`.

Properties:
* count_trailing_ones(0) = 0
* count_trailing_ones(255) for uint8 = 8 (binary: 11111111)
* count_trailing_ones(7) = 3 (binary: 00000111)
* count_trailing_ones(15) = 4 (binary: 00001111)

## Example
```NVGT
void main() {
	uint8 a = 0;  // 00000000 -> 0 trailing ones
	uint8 b = 7;  // 00000111 -> 3 trailing ones
	uint8 c = 15; // 00001111 -> 4 trailing ones
	uint8 d = 14; // 00001110 -> 0 trailing ones
	alert("count_trailing_ones", "cto(0) = " + count_trailing_ones(a) +
		"\ncto(7) = " + count_trailing_ones(b) +
		"\ncto(15) = " + count_trailing_ones(c) +
		"\ncto(14) = " + count_trailing_ones(d));
}
```
