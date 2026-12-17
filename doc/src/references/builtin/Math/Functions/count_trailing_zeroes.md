# count_trailing_zeroes
Counts the number of consecutive zero bits starting from the least significant bit.

```NVGT
int count_trailing_zeroes(uint8 x);
int count_trailing_zeroes(uint16 x);
int count_trailing_zeroes(uint32 x);
int count_trailing_zeroes(uint64 x);
```

## Arguments
* uint8/uint16/uint32/uint64 x: the unsigned integer value.

## Returns
int: the number of consecutive zero bits starting from the least significant bit.

## Remarks
This function counts how many zero bits appear before the first one bit when looking at the binary representation from right to left (least significant to most significant).

For a value of zero, it returns the total number of bits in the type (8, 16, 32, or 64).

Common uses include:
* Finding the position of the lowest set bit
* Determining if a number is a power of 2 (count equals log2 for powers of 2)
* Extracting the rightmost set bit

Properties:
* count_trailing_zeroes(0) = number of bits in the type
* count_trailing_zeroes(1) = 0 (binary: ...0001)
* count_trailing_zeroes(8) = 3 (binary: ...1000)
* count_trailing_zeroes(12) = 2 (binary: ...1100)

## Example
```NVGT
void main() {
	uint8 a = 1;  // 00000001 -> 0 trailing zeroes
	uint8 b = 8;  // 00001000 -> 3 trailing zeroes
	uint8 c = 12; // 00001100 -> 2 trailing zeroes
	alert("count_trailing_zeroes", "ctz(1) = " + count_trailing_zeroes(a) +
		"\nctz(8) = " + count_trailing_zeroes(b) +
		"\nctz(12) = " + count_trailing_zeroes(c));
}
```
